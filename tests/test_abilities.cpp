#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#include "abilities/DamageAbility.hpp"
#include "abilities/HealAbility.hpp"
#include "components/Health.hpp"
#include "components/Name.hpp"
#include "components/Position.hpp"
#include "data/ItemType.hpp"
#include "ecs/World.hpp"
#include "events/EventQueue.hpp"
#include "world/Map.hpp"

namespace
{
    EntityId makeEntity(World& w, int x, int y, int hp = 10)
    {
        auto id = w.create();
        w.add<Position>(id, Position{x, y});
        w.add<Health>(id, Health{hp, hp});
        w.add<Name>(id, "Тест");
        return id;
    }
}

TEST_CASE("HealAbility: лечит и пушит событие")
{
    World w;
    Map m(10, 10);
    m.fill(TileType::Floor);

    auto e = makeEntity(w, 5, 5, 10);
    w.get<Health>(e)->current = 3;

    ItemType type;
    type.id = "potion"; type.abilityId = "heal"; type.power = 5;

    EventQueue events;
    HealAbility ability;
    ability.use(w, m, events, e, e, type);

    CHECK(w.get<Health>(e)->current == 8);   // 3 + 5
    CHECK(events.size() == 1);               // MessageEvent
}

TEST_CASE("HealAbility: клампит до max")
{
    World w;
    Map m(10, 10);
    m.fill(TileType::Floor);

    auto e = makeEntity(w, 5, 5, 10);
    w.get<Health>(e)->current = 8;

    ItemType type;
    type.abilityId = "heal"; type.power = 5;

    EventQueue events;
    HealAbility ability;
    ability.use(w, m, events, e, e, type);

    CHECK(w.get<Health>(e)->current == 10);   // не 13
}

TEST_CASE("DamageAbility: наносит урон и пушит DamageEvent")
{
    World w;
    Map m(10, 10);
    m.fill(TileType::Floor);

    auto user   = makeEntity(w, 4, 5, 10);
    auto target = makeEntity(w, 5, 5, 10);

    ItemType type;
    type.abilityId = "damage"; type.power = 5;

    EventQueue events;
    DamageAbility ability;
    ability.use(w, m, events, user, target, type);

    CHECK(w.get<Health>(target)->current == 5);
    CHECK(events.size() == 1);   // DamageEvent
}

TEST_CASE("DamageAbility: смертельный урон пушит DeathEvent")
{
    World w;
    Map m(10, 10);
    m.fill(TileType::Floor);

    auto user   = makeEntity(w, 4, 5, 10);
    auto target = makeEntity(w, 5, 5, 3);

    ItemType type;
    type.abilityId = "damage"; type.power = 10;

    EventQueue events;
    DamageAbility ability;
    ability.use(w, m, events, user, target, type);

    CHECK(w.get<Health>(target)->current <= 0);
    CHECK(events.size() == 2);   // DamageEvent + DeathEvent
}
