#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#include "components/Health.hpp"
#include "components/Inventory.hpp"
#include "components/ItemTypeRef.hpp"
#include "components/MonsterTag.hpp"
#include "components/MonsterTypeRef.hpp"
#include "components/Name.hpp"
#include "components/PlayerTag.hpp"
#include "components/Position.hpp"
#include "components/Renderable.hpp"
#include "data/ItemTypeRegistry.hpp"
#include "data/MonsterTypeRegistry.hpp"
#include "ecs/World.hpp"
#include "save/GameSnapshot.hpp"
#include "save/SaveSystem.hpp"
#include "world/Map.hpp"

#include <cstdio>

namespace
{
    // Минимальный набор: без JSON-файлов реестров — собираем ItemType/MonsterType
    // вручную через реестры? Нет, реестры читают из файла. Для теста создадим
    // временные JSON.
    void writeTestJsons()
    {
        {
            std::ofstream f("test_monsters.json");
            f << R"({"monsters":[{"id":"goblin","name":"Гоблин","behavior":"aggressive","hp":5,"damage":2,"vision":8,"color":[180,60,60],"size":0.875}]})";
        }
        {
            std::ofstream f("test_items.json");
            f << R"({"items":[{"id":"potion","name":"Зелье","ability":"heal","power":10,"color":[200,60,200],"size":0.5}]})";
        }
    }
}

TEST_CASE("SaveSystem: save → load сохраняет поля")
{
    GameMemento m;
    m.seed = 42;
    m.playerX = 3; m.playerY = 4;
    m.playerHp = 15; m.playerMaxHp = 20;
    m.inventory.push_back(ItemSnapshot{"potion"});
    m.groundItems.push_back(GroundItemSnapshot{"sword", 7, 8});
    m.monsters.push_back(MonsterSnapshot{"goblin", 5, 5, 3});
    m.width = 10; m.height = 10;
    m.explored.assign(100, 0);
    m.explored[5 * 10 + 5] = 1;

    CHECK(SaveSystem::save("test_save.json", m));

    auto loaded = SaveSystem::load("test_save.json");
    REQUIRE(loaded.has_value());

    CHECK(loaded->seed == 42);
    CHECK(loaded->playerX == 3);
    CHECK(loaded->playerHp == 15);
    CHECK(loaded->inventory.size() == 1);
    CHECK(loaded->inventory[0].typeId == "potion");
    CHECK(loaded->groundItems.size() == 1);
    CHECK(loaded->monsters.size() == 1);
    CHECK(loaded->explored[55] == 1);
}

TEST_CASE("restore: пересоздаёт игрока и монстров")
{
    writeTestJsons();
    MonsterTypeRegistry mt("test_monsters.json");
    ItemTypeRegistry    it("test_items.json");

    Map map(10, 10);
    map.fill(TileType::Floor);

    World world;
    // Изначально пустой мир.

    GameMemento m;
    m.seed = 42;
    m.playerX = 3; m.playerY = 4;
    m.playerHp = 15; m.playerMaxHp = 20;
    m.monsters.push_back(MonsterSnapshot{"goblin", 5, 5, 3});
    m.width = 10; m.height = 10;
    m.explored.assign(100, 0);
    m.explored[5 * 10 + 5] = 1;

    EntityId player = restore(world, map, m, mt, it);

    REQUIRE(world.isAlive(player));
    CHECK(world.get<Position>(player)->x == 3);
    CHECK(world.get<Health>(player)->current == 15);
    CHECK(map.at(5, 5).explored);

    // Монстр
    int monsterCount = 0;
    for (auto [id, tag] : world.view<MonsterTag>()) ++monsterCount;
    CHECK(monsterCount == 1);
}

TEST_CASE("capture: снимок отражает мир")
{
    writeTestJsons();
    MonsterTypeRegistry mt("test_monsters.json");
    ItemTypeRegistry    it("test_items.json");

    Map map(10, 10);
    map.fill(TileType::Floor);

    World world;
    EntityId player = world.create();
    world.add<PlayerTag>(player);
    world.add<Position>(player, Position{2, 2});
    world.add<Health>(player, Health{20, 20});
    world.get<Health>(player)->current = 12;

    EntityId mon = world.create();
    world.add<MonsterTag>(mon);
    world.add<Position>(mon, Position{5, 5});
    world.add<Health>(mon, Health{5, 5});
    world.add<MonsterTypeRef>(mon, MonsterTypeRef{mt.find("goblin")});

    map.at(5, 5).explored = true;

    GameMemento m = capture(world, player, map, 42);

    CHECK(m.seed == 42);
    CHECK(m.playerX == 2);
    CHECK(m.playerHp == 12);
    CHECK(m.monsters.size() == 1);
    CHECK(m.monsters[0].typeId == "goblin");
    CHECK(m.monsters[0].hp == 5);
}
