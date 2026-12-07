#include <SFML/Graphics.hpp>
#include <print>
#include <algorithm>
#include <limits>
#include <random>

#include "abilities/AbilityRegistry.hpp"
#include "ai/BehaviorRegistry.hpp"
#include "components/Health.hpp"
#include "components/Inventory.hpp"
#include "components/ItemTypeRef.hpp"
#include "components/MonsterTag.hpp"
#include "components/MonsterTypeRef.hpp"
#include "components/Name.hpp"
#include "components/PlayerTag.hpp"
#include "components/Position.hpp"
#include "components/Renderable.hpp"
#include "core/GameLoop.hpp"
#include "data/ItemTypeRegistry.hpp"
#include "data/MonsterTypeRegistry.hpp"
#include "ecs/World.hpp"
#include "events/EventQueue.hpp"
#include "input/InputHandler.hpp"
#include "save/GameSnapshot.hpp"
#include "save/SaveSystem.hpp"
#include "states/EnemyTurnState.hpp"
#include "states/GameOverState.hpp"
#include "states/PlayerTurnState.hpp"
#include "systems/DeathSystem.hpp"
#include "systems/FOVSystem.hpp"
#include "systems/HudSystem.hpp"
#include "systems/MessageLog.hpp"
#include "systems/MessageLogSystem.hpp"
#include "systems/RenderSystem.hpp"
#include "world/BSPDungeonBuilder.hpp"
#include "world/DungeonDirector.hpp"
#include "world/Map.hpp"

static void spawnMonsters(World& world, const Dungeon& dungeon,
                          const MonsterTypeRegistry& typeRegistry,
                          std::mt19937& rng)
{
    if (dungeon.rooms.size() < 2) return;

    std::uniform_int_distribution<std::size_t> roomDist(1, dungeon.rooms.size() - 1);
    std::uniform_int_distribution<int> countDist(1, 2);

    auto spawnAt = [&](const Room& room, const std::string& typeId)
    {
        const MonsterType* type = typeRegistry.find(typeId);
        if (!type) return;

        int x, y;
        if (!room.randomPoint(rng, x, y)) return;

        const EntityId id = world.create();
        world.add<MonsterTag>(id);
        world.add<Name>(id, type->name);
        world.add<Position>(id, Position{x, y});
        world.add<Renderable>(id, Renderable{type->color, type->sizeRatio});
        world.add<Health>(id, Health{type->hp, type->hp});
        world.add<MonsterTypeRef>(id, MonsterTypeRef{type});
    };

    for (int i = 0; i < countDist(rng); ++i)
        spawnAt(dungeon.rooms[roomDist(rng)], "goblin");
    for (int i = 0; i < countDist(rng); ++i)
        spawnAt(dungeon.rooms[roomDist(rng)], "rat");
    spawnAt(dungeon.rooms[roomDist(rng)], "orc");
}

static void spawnItems(World& world, const Dungeon& dungeon,
                       const ItemTypeRegistry& typeRegistry,
                       std::mt19937& rng)
{
    if (dungeon.rooms.size() < 2) return;

    std::uniform_int_distribution<std::size_t> roomDist(1, dungeon.rooms.size() - 1);

    auto spawnAt = [&](const Room& room, const std::string& typeId)
    {
        const ItemType* type = typeRegistry.find(typeId);
        if (!type) return;

        int x, y;
        if (!room.randomPoint(rng, x, y)) return;

        const EntityId id = world.create();
        world.add<Name>(id, type->name);
        world.add<Position>(id, Position{x, y});
        world.add<Renderable>(id, Renderable{type->color, type->sizeRatio});
        world.add<ItemTypeRef>(id, ItemTypeRef{type});
    };

    spawnAt(dungeon.rooms[roomDist(rng)], "healing_potion");
    spawnAt(dungeon.rooms[roomDist(rng)], "healing_potion");
    spawnAt(dungeon.rooms[roomDist(rng)], "sword");
    spawnAt(dungeon.rooms[roomDist(rng)], "teleport_scroll");
}

int main()
{
    constexpr int kTileSize  = 32;
    constexpr int kMapWidth  = 60;
    constexpr int kMapHeight = 40;
    constexpr int kFovRadius = 8;

    sf::RenderWindow window(
        sf::VideoMode({1280u, 720u}),
        "rpg_roguelike",
        sf::Style::Titlebar | sf::Style::Close
    );
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.openFromFile("assets/fonts/main.ttf"))
    {
        std::println(stderr, "Не удалось загрузить шрифт: assets/fonts/main.ttf");
        return 1;
    }

    MonsterTypeRegistry typeRegistry("assets/data/monsters.json");
    ItemTypeRegistry    itemTypeRegistry("assets/data/items.json");
    BehaviorRegistry    behaviorRegistry;
    AbilityRegistry     abilityRegistry;

    std::uint32_t seed = static_cast<std::uint32_t>(std::random_device{}());
    std::println("Seed: {}", seed);

    DungeonDirector director;
    director.registerBuilder("bsp", std::make_unique<BSPDungeonBuilder>());

    auto dungeonOpt = director.build("bsp", seed, kMapWidth, kMapHeight);
    if (!dungeonOpt)
    {
        std::println(stderr, "Не удалось сгенерировать подземелье");
        return 1;
    }
    Dungeon dungeon = std::move(*dungeonOpt);

    std::println("Комнат: {}", dungeon.rooms.size());
    std::println("Спавн игрока: ({}, {})",
                 dungeon.playerSpawnX, dungeon.playerSpawnY);

    std::mt19937 rng(seed + 1);

    World world;

    EntityId player = world.create();   // не const — пересоздаётся при load
    world.add<PlayerTag>(player);
    world.add<Name>(player, "Вы");
    world.add<Position>(player, Position{dungeon.playerSpawnX, dungeon.playerSpawnY});
    world.add<Renderable>(player, Renderable{sf::Color::Green});
    world.add<Health>(player, Health{30, 30});

    spawnMonsters(world, dungeon, typeRegistry, rng);
    spawnItems(world, dungeon, itemTypeRegistry, rng);

    EventQueue events;
    MessageLog log;
    MessageLogSystem logSystem{log};
    DeathSystem      deathSystem{world};
    events.subscribe([&logSystem](const Event& e) { logSystem.handle(e); });
    events.subscribe([&deathSystem](const Event& e) { deathSystem.handle(e); });

    GameOverState   gameOver;
    EnemyTurnState  enemyTurn{behaviorRegistry};
    PlayerTurnState playerTurn{ &enemyTurn };
    enemyTurn.setNext(&playerTurn);

    GameState* current = &playerTurn;

    GameContext ctx{ &world, &dungeon.map, &events, &abilityRegistry, player };
    InputHandler input;
    RenderSystem renderer(kTileSize);
    HudSystem hud(font);
    GameLoop loop;

    log.push("Добро пожаловать в подземелье!");

    static int lastPlayerX = std::numeric_limits<int>::min();
    static int lastPlayerY = std::numeric_limits<int>::min();

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>()) { window.close(); continue; }

            if (const auto* key = event->getIf<sf::Event::KeyPressed>();
                key && key->code == sf::Keyboard::Key::Escape)
            {
                window.close(); continue;
            }

            // ---- Системные клавиши (не тратят ход) ----
            if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                if (key->code == sf::Keyboard::Key::F5)
                {
                    GameMemento m = capture(world, player, dungeon.map, seed);
                    if (SaveSystem::save("save.json", m))
                        log.push("Игра сохранена");
                    else
                        log.push("Ошибка сохранения");
                    continue;
                }
                if (key->code == sf::Keyboard::Key::F9)
                {
                    if (auto m = SaveSystem::load("save.json"))
                    {
                        auto dOpt = director.build("bsp", m->seed,
                                                   kMapWidth, kMapHeight);
                        if (dOpt)
                        {
                            dungeon = std::move(*dOpt);
                            seed = m->seed;
                            player = restore(world, dungeon.map, *m,
                                             typeRegistry, itemTypeRegistry);
                            ctx.player = player;
                            lastPlayerX = std::numeric_limits<int>::min();
                            lastPlayerY = std::numeric_limits<int>::min();
                            log.push("Игра загружена");
                        }
                        else
                            log.push("Ошибка загрузки: генерация");
                    }
                    else
                        log.push("Ошибка загрузки");
                    continue;
                }
            }

            auto cmd = input.makeCommand(*event);
            if (!cmd) continue;

            current->handleCommand(*cmd, ctx);
        }

        const int steps = loop.advance();
        for (int i = 0; i < steps; ++i) { }

        if (GameState* next = current->update(ctx); next != nullptr && next != current)
            current = next;

        events.dispatch();

        if (auto* hp = world.get<Health>(player); hp && hp->isDead())
        {
            if (current != &gameOver)
            {
                log.push("Вы погибли...");
                current = &gameOver;
            }
        }

        if (auto* ppos = world.get<Position>(player))
        {
            if (ppos->x != lastPlayerX || ppos->y != lastPlayerY)
            {
                FOVSystem::compute(dungeon.map, ppos->x, ppos->y, kFovRadius);
                lastPlayerX = ppos->x;
                lastPlayerY = ppos->y;
            }
        }

        float camX = 0.f, camY = 0.f;
        if (auto* ppos = world.get<Position>(player))
        {
            camX = static_cast<float>(ppos->x * kTileSize)
                 - static_cast<float>(window.getSize().x) / 2.f;
            camY = static_cast<float>(ppos->y * kTileSize)
                 - static_cast<float>(window.getSize().y) / 2.f;
        }
        const float maxCamX = static_cast<float>(kMapWidth  * kTileSize)
                            - static_cast<float>(window.getSize().x);
        const float maxCamY = static_cast<float>(kMapHeight * kTileSize)
                            - static_cast<float>(window.getSize().y);
        camX = std::clamp(camX, 0.f, std::max(0.f, maxCamX));
        camY = std::clamp(camY, 0.f, std::max(0.f, maxCamY));

        window.clear(sf::Color(10, 10, 15));
        renderer.drawMap(window, dungeon.map, camX, camY);
        renderer.drawEntities(window, world, dungeon.map, camX, camY);
        hud.draw(window, world, player, log);
        window.display();
    }

    std::println("Пока!");
    return 0;
}
