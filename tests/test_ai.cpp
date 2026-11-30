#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#include "ai/AggressiveBehavior.hpp"
#include "ai/FleeBehavior.hpp"
#include "systems/DeathSystem.hpp"
#include "components/Health.hpp"
#include "components/MonsterTag.hpp"
#include "components/Position.hpp"
#include "data/MonsterType.hpp"
#include "ecs/World.hpp"
#include "events/EventQueue.hpp"
#include "world/Map.hpp"

namespace
{
    EntityId makeMonster(World& w, int x, int y)
    {
        auto id = w.create();
        w.add<MonsterTag>(id);
        w.add<Position>(id, Position{x, y});
        w.add<Health>(id, Health{5, 5});
        return id;
    }

    EntityId makePlayer(World& w, int x, int y)
    {
        auto id = w.create();
        w.add<Position>(id, Position{x, y});
        w.add<Health>(id, Health{30, 30});
        return id;
    }
}

TEST_CASE("Aggressive: идёт к игроку")
{
    World w;
    Map m(20, 20);
    m.fill(TileType::Floor);

    auto monster = makeMonster(w, 5, 5);
    auto player  = makePlayer(w, 10, 5);

    MonsterType type;
    type.behaviorId = "aggressive";
    type.damage = 1; type.visionRange = 10;

    EventQueue events;
    AggressiveBehavior behavior;
    behavior.takeTurn(w, m, monster, player, type, events);

    auto* pos = w.get<Position>(monster);
    CHECK(pos->x == 6);
    CHECK(pos->y == 5);
    CHECK(events.empty());   // движение — без событий
}

TEST_CASE("Aggressive: атакует в упор и пушит DamageEvent")
{
    World w;
    Map m(20, 20);
    m.fill(TileType::Floor);

    auto monster = makeMonster(w, 5, 5);
    auto player  = makePlayer(w, 6, 5);

    MonsterType type;
    type.behaviorId = "aggressive";
    type.damage = 2; type.visionRange = 10;

    EventQueue events;
    AggressiveBehavior behavior;
    behavior.takeTurn(w, m, monster, player, type, events);

    auto* hp = w.get<Health>(player);
    CHECK(hp->current == 28);
    CHECK(events.size() == 1);   // DamageEvent
}

TEST_CASE("Aggressive: не видит за пределами visionRange")
{
    World w;
    Map m(30, 30);
    m.fill(TileType::Floor);

    auto monster = makeMonster(w, 0, 0);
    auto player  = makePlayer(w, 20, 20);

    MonsterType type;
    type.behaviorId = "aggressive";
    type.visionRange = 5;

    EventQueue events;
    AggressiveBehavior behavior;
    behavior.takeTurn(w, m, monster, player, type, events);

    auto* pos = w.get<Position>(monster);
    CHECK(pos->x == 0);
    CHECK(pos->y == 0);
    CHECK(events.empty());
}

TEST_CASE("Flee: убегает от игрока")
{
    World w;
    Map m(20, 20);
    m.fill(TileType::Floor);

    auto monster = makeMonster(w, 5, 5);
    auto player  = makePlayer(w, 7, 5);

    MonsterType type;
    type.behaviorId = "flee";
    type.visionRange = 5;

    EventQueue events;
    FleeBehavior behavior;
    behavior.takeTurn(w, m, monster, player, type, events);

    auto* pos = w.get<Position>(monster);
    CHECK(pos->x == 4);
    CHECK(pos->y == 5);
    CHECK(events.empty());
}

TEST_CASE("DeathSystem: удаляет мёртвого монстра")
{
    World w;
    auto e = w.create();
    w.add<MonsterTag>(e);

    EventQueue events;
    DeathSystem death(w);
    events.subscribe([&death](const Event& ev) { death.handle(ev); });

    events.push(DeathEvent{e, "Гоблин"});
    events.dispatch();

    CHECK_FALSE(w.isAlive(e));
}
