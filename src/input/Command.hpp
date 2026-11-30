#pragma once

#include "components/Health.hpp"
#include "components/MonsterTag.hpp"
#include "components/Position.hpp"
#include "ecs/World.hpp"
#include "events/EventQueue.hpp"
#include "systems/CollisionSystem.hpp"
#include "systems/CombatSystem.hpp"
#include "systems/MovementSystem.hpp"
#include "world/Map.hpp"

#include <optional>

struct GameContext
{
    World*       world  = nullptr;
    Map*         map    = nullptr;
    EventQueue*  events = nullptr;   // ← вместо MessageLog*
    EntityId     player;
};

class Command
{
public:
    virtual ~Command() = default;
    virtual bool execute(GameContext& ctx) = 0;
};

// ---- Движение с auto-attack ----
class MoveCommand final : public Command
{
public:
    explicit MoveCommand(int dx, int dy) noexcept : dx_(dx), dy_(dy) {}

    bool execute(GameContext& ctx) override
    {
        if (!ctx.world || !ctx.map || !ctx.events) return false;
        if (!ctx.world->isAlive(ctx.player)) return false;

        auto* ppos = ctx.world->get<Position>(ctx.player);
        if (!ppos) return false;

        const int tx = ppos->x + dx_;
        const int ty = ppos->y + dy_;

        if (auto target = monsterAt(*ctx.world, tx, ty); target)
        {
            dealDamage(*ctx.world, *ctx.events, *target, ctx.player, 3);
            return true;
        }

        return tryMove(*ctx.world, *ctx.map, ctx.player, dx_, dy_);
    }

private:
    int dx_;
    int dy_;
};

// ---- Прямая атака (стрелки) ----
class AttackCommand final : public Command
{
public:
    explicit AttackCommand(int dx, int dy) noexcept : dx_(dx), dy_(dy) {}

    bool execute(GameContext& ctx) override
    {
        if (!ctx.world || !ctx.map || !ctx.events) return false;
        if (!ctx.world->isAlive(ctx.player)) return false;

        auto* ppos = ctx.world->get<Position>(ctx.player);
        if (!ppos) return false;

        const int tx = ppos->x + dx_;
        const int ty = ppos->y + dy_;

        auto target = monsterAt(*ctx.world, tx, ty);
        if (!target) return false;

        dealDamage(*ctx.world, *ctx.events, *target, ctx.player, 3);
        return true;
    }

private:
    int dx_;
    int dy_;
};

// ---- Ожидание ----
class WaitCommand final : public Command
{
public:
    bool execute(GameContext& ctx) override
    {
        if (ctx.events)
            ctx.events->push(MessageEvent{"Вы ждёте..."});
        return true;
    }
};
