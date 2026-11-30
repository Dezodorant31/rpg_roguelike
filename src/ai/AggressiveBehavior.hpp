#pragma once

#include "ai/Behavior.hpp"
#include "components/Health.hpp"
#include "components/Name.hpp"
#include "systems/CollisionSystem.hpp"
#include "systems/CombatSystem.hpp"
#include "systems/MovementSystem.hpp"

#include <cstdlib>

class AggressiveBehavior final : public Behavior
{
public:
    void takeTurn(World& world, Map& map,
                  EntityId self, EntityId player,
                  const MonsterType& type,
                  EventQueue& events) const override
    {
        if (!world.isAlive(self) || !world.isAlive(player)) return;

        auto* mpos = world.get<Position>(self);
        auto* ppos = world.get<Position>(player);
        if (!mpos || !ppos) return;

        const int dx = ppos->x - mpos->x;
        const int dy = ppos->y - mpos->y;
        const int adx = std::abs(dx);
        const int ady = std::abs(dy);

        if (adx + ady > type.visionRange) return;

        if (adx + ady == 1)
        {
            dealDamage(world, events, player, self, type.damage);
            return;
        }

        const int stepX = (dx > 0) - (dx < 0);
        const int stepY = (dy > 0) - (dy < 0);

        if (adx >= ady)
        {
            if (tryMove(world, map, self, stepX, 0)) return;
            tryMove(world, map, self, 0, stepY);
        }
        else
        {
            if (tryMove(world, map, self, 0, stepY)) return;
            tryMove(world, map, self, stepX, 0);
        }
    }

    [[nodiscard]] const char* name() const override { return "Aggressive"; }
};
