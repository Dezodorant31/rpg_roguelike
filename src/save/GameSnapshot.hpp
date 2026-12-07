#pragma once

#include "save/GameMemento.hpp"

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
#include "world/Map.hpp"

// capture принимает World& (не const), потому что World::get<T>() и
// view<T>() не имеют const-версии. По контракту — не мутирует мир.
inline GameMemento capture(World& world, EntityId player,
                           const Map& map, std::uint32_t seed)
{
    GameMemento m;
    m.seed = seed;

    if (auto* hp = world.get<Health>(player))
    {
        m.playerHp    = hp->current;
        m.playerMaxHp = hp->max;
    }
    if (auto* pos = world.get<Position>(player))
    {
        m.playerX = pos->x;
        m.playerY = pos->y;
    }

    if (auto* inv = world.get<Inventory>(player))
    {
        for (EntityId itemId : inv->items)
        {
            if (auto* ref = world.get<ItemTypeRef>(itemId); ref && ref->type)
                m.inventory.push_back(ItemSnapshot{ref->type->id});
        }
    }

    for (auto [id, pos] : world.view<Position>())
    {
        if (id == player) continue;

        if (auto* mref = world.get<MonsterTypeRef>(id); mref && mref->type)
        {
            int hp = 0;
            if (auto* h = world.get<Health>(id)) hp = h->current;
            m.monsters.push_back(MonsterSnapshot{
                mref->type->id, pos->x, pos->y, hp
            });
            continue;
        }

        if (auto* iref = world.get<ItemTypeRef>(id); iref && iref->type)
        {
            m.groundItems.push_back(GroundItemSnapshot{
                iref->type->id, pos->x, pos->y
            });
        }
    }

    m.width  = map.width();
    m.height = map.height();
    m.explored.assign(static_cast<std::size_t>(m.width) *
                      static_cast<std::size_t>(m.height), 0);
    for (int y = 0; y < m.height; ++y)
        for (int x = 0; x < m.width; ++x)
            if (map.at(x, y).explored)
                m.explored[static_cast<std::size_t>(y) *
                           static_cast<std::size_t>(m.width) +
                           static_cast<std::size_t>(x)] = 1;

    return m;
}

inline EntityId restore(World& world, Map& map,
                        const GameMemento& m,
                        const MonsterTypeRegistry& monsterTypes,
                        const ItemTypeRegistry& itemTypes)
{
    world = World{};

    if (m.width == map.width() && m.height == map.height()
        && !m.explored.empty())
    {
        for (int y = 0; y < m.height; ++y)
            for (int x = 0; x < m.width; ++x)
                map.at(x, y).explored =
                    m.explored[static_cast<std::size_t>(y) *
                               static_cast<std::size_t>(m.width) +
                               static_cast<std::size_t>(x)] != 0;
    }

    const EntityId player = world.create();
    world.add<PlayerTag>(player);
    world.add<Name>(player, "Вы");
    world.add<Position>(player, Position{m.playerX, m.playerY});
    world.add<Renderable>(player, Renderable{sf::Color::Green});
    world.add<Health>(player, Health{m.playerMaxHp, m.playerMaxHp});
    world.get<Health>(player)->current = m.playerHp;

    Inventory inv;
    for (const auto& item : m.inventory)
    {
        const ItemType* type = itemTypes.find(item.typeId);
        if (!type) continue;

        const EntityId itemId = world.create();
        world.add<Name>(itemId, type->name);
        world.add<ItemTypeRef>(itemId, ItemTypeRef{type});
        inv.items.push_back(itemId);
    }
    if (!inv.items.empty())
        world.add<Inventory>(player, std::move(inv));

    for (const auto& g : m.groundItems)
    {
        const ItemType* type = itemTypes.find(g.typeId);
        if (!type) continue;

        const EntityId id = world.create();
        world.add<Name>(id, type->name);
        world.add<Position>(id, Position{g.x, g.y});
        world.add<Renderable>(id, Renderable{type->color, type->sizeRatio});
        world.add<ItemTypeRef>(id, ItemTypeRef{type});
    }

    for (const auto& mon : m.monsters)
    {
        const MonsterType* type = monsterTypes.find(mon.typeId);
        if (!type) continue;

        const EntityId id = world.create();
        world.add<MonsterTag>(id);
        world.add<Name>(id, type->name);
        world.add<Position>(id, Position{mon.x, mon.y});
        world.add<Renderable>(id, Renderable{type->color, type->sizeRatio});
        world.add<Health>(id, Health{type->hp, type->hp});
        world.get<Health>(id)->current = mon.hp;
        world.add<MonsterTypeRef>(id, MonsterTypeRef{type});
    }

    return player;
}
