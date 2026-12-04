#pragma once

#include "components/Health.hpp"
#include "components/Inventory.hpp"
#include "components/ItemTypeRef.hpp"
#include "components/MonsterTag.hpp"
#include "components/Position.hpp"
#include "abilities/AbilityRegistry.hpp"
#include "ecs/World.hpp"
#include "events/EventQueue.hpp"
#include "systems/CollisionSystem.hpp"
#include "systems/CombatSystem.hpp"
#include "systems/MovementSystem.hpp"
#include "world/Map.hpp"

#include <optional>
#include <string>

struct GameContext
{
    World*                 world     = nullptr;
    Map*                   map       = nullptr;
    EventQueue*            events    = nullptr;
    const AbilityRegistry* abilities = nullptr;   // ← новый
    EntityId               player;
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

        // Есть монстр? Атакуем.
        if (auto target = monsterAt(*ctx.world, tx, ty); target)
        {
            dealDamage(*ctx.world, *ctx.events, *target, ctx.player, 3);
            return true;
        }

        // Пусто/стена — tryMove сам разберётся.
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

// ---- Подбор предмета под игроком ----
class PickupCommand final : public Command
{
public:
    bool execute(GameContext& ctx) override
    {
        if (!ctx.world || !ctx.events) return false;
        if (!ctx.world->isAlive(ctx.player)) return false;

        auto* pos = ctx.world->get<Position>(ctx.player);
        if (!pos) return false;

        // Ищем предмет в клетке игрока.
        auto item = itemAt(*ctx.world, pos->x, pos->y);
        if (!item) return false;

        // Убираем Position у предмета (он больше не на карте),
        // добавляем его EntityId в инвентарь игрока.
        ctx.world->remove<Position>(*item);

        auto* inv = ctx.world->get<Inventory>(ctx.player);
        if (!inv)
            inv = &ctx.world->add<Inventory>(ctx.player, Inventory{});

        if (inv->items.size() >= Inventory::kMaxSlots)
        {
            // Инвентарь полон — вернём Position обратно.
            ctx.world->add<Position>(*item, *pos);
            ctx.events->push(MessageEvent{"Инвентарь полон"});
            return false;
        }

        inv->items.push_back(*item);

        std::string name = "предмет";
        if (auto* ref = ctx.world->get<ItemTypeRef>(*item))
            if (ref->type) name = ref->type->name;

        ctx.events->push(PickupEvent{ctx.player, name});
        return true;
    }
};

// ---- Использовать предмет из инвентаря (по индексу) ----
class UseItemCommand final : public Command
{
public:
    explicit UseItemCommand(int slot) noexcept : slot_(slot) {}

    bool execute(GameContext& ctx) override
    {
        if (!ctx.world || !ctx.map || !ctx.events || !ctx.abilities) return false;
        if (!ctx.world->isAlive(ctx.player)) return false;

        auto* inv = ctx.world->get<Inventory>(ctx.player);
        if (!inv) return false;
        if (slot_ < 0 || static_cast<std::size_t>(slot_) >= inv->items.size())
            return false;

        const EntityId itemId = inv->items[static_cast<std::size_t>(slot_)];
        if (!ctx.world->isAlive(itemId)) return false;

        auto* ref = ctx.world->get<ItemTypeRef>(itemId);
        if (!ref || !ref->type) return false;

        const Ability* ability = ctx.abilities->find(ref->type->abilityId);
        if (!ability) return false;

        // Цель: для damage — монстр в 4 соседних клетках (первый найденный).
        // Для heal/teleport — сам игрок.
        EntityId target = ctx.player;
        if (ref->type->abilityId == "damage")
        {
            auto* pos = ctx.world->get<Position>(ctx.player);
            if (pos)
            {
                const int dirs[4][2] = {{0,-1},{0,1},{-1,0},{1,0}};
                for (const auto& d : dirs)
                {
                    if (auto m = monsterAt(*ctx.world, pos->x + d[0], pos->y + d[1]))
                    {
                        target = *m;
                        break;
                    }
                }
            }
        }

        ability->use(*ctx.world, *ctx.map, *ctx.events,
                     ctx.player, target, *ref->type);

        // Предмет потрачен — удаляем из инвентаря и из World.
        inv->items.erase(inv->items.begin() + slot_);
        ctx.world->destroy(itemId);

        return true;
    }

private:
    int slot_;
};
