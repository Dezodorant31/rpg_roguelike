#pragma once

#include "components/Position.hpp"
#include "data/MonsterType.hpp"
#include "ecs/World.hpp"
#include "events/EventQueue.hpp"
#include "world/Map.hpp"

class Behavior
{
public:
    virtual ~Behavior() = default;

    virtual void takeTurn(World& world,
                          Map& map,
                          EntityId self,
                          EntityId player,
                          const MonsterType& type,
                          EventQueue& events) const = 0;

    [[nodiscard]] virtual const char* name() const = 0;
};
