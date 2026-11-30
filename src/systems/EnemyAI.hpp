#pragma once

#include "ai/Behavior.hpp"
#include "ai/BehaviorRegistry.hpp"
#include "components/MonsterTypeRef.hpp"
#include "components/Position.hpp"
#include "ecs/World.hpp"
#include "events/EventQueue.hpp"
#include "world/Map.hpp"

inline void enemyTakeTurn(World& world, Map& map,
                          EntityId monster, EntityId player,
                          const BehaviorRegistry& behaviors,
                          EventQueue& events)
{
    if (!world.isAlive(monster) || !world.isAlive(player)) return;

    auto* ref = world.get<MonsterTypeRef>(monster);
    if (!ref || !ref->type) return;

    const Behavior* behavior = behaviors.find(ref->type->behaviorId);
    if (!behavior) return;

    behavior->takeTurn(world, map, monster, player, *ref->type, events);
}
