#pragma once

#include "components/ItemTypeRef.hpp"     // ← ДОБАВИТЬ
#include "components/MonsterTag.hpp"
#include "components/Position.hpp"
#include "ecs/World.hpp"

// Занята ли клетка (x, y) какой-либо БЛОКИРУЮЩЕЙ сущностью?
// Предметы не блокируют — по ним можно ходить (и подбирать).
[[nodiscard]] inline bool isOccupied(World& world,
                                     int x, int y,
                                     EntityId ignore = EntityId{})
{
    for (auto [id, pos] : world.view<Position>())
    {
        if (id == ignore) continue;
        if (pos->x != x || pos->y != y) continue;
        // Предметы не блокируют проход.
        if (world.get<ItemTypeRef>(id)) continue;
        return true;
    }
    return false;
}


// Найти сущность в клетке (x, y). Возвращает «мёртвый» EntityId,
// если никого нет (generation == 0 и index == 0 — заведомо невалидный,
// потому что index 0 — это первая созданная сущность, у неё generation 0,
// но isAlive вернёт true. Поэтому используем «пустой» id и проверяем через
// isAlive).
//
// ВАЖНО: возвращать «мёртвый» ID — это нормально, isAlive() его отсеет.
// Но чтобы не путать, лучше возвращать std::optional<EntityId>.
[[nodiscard]] inline std::optional<EntityId> entityAt(World& world, int x, int y)
{
    for (auto [id, pos] : world.view<Position>())
    {
        if (pos->x == x && pos->y == y) return id;
    }
    return std::nullopt;
}

// Найти МОНСТРА в клетке (x, y).
[[nodiscard]] inline std::optional<EntityId> monsterAt(World& world, int x, int y)
{
    for (auto [id, pos] : world.view<Position>())
    {
        if (pos->x != x || pos->y != y) continue;
        if (world.get<MonsterTag>(id)) return id;
    }
    return std::nullopt;
}

[[nodiscard]] inline std::optional<EntityId> itemAt(World& world, int x, int y)
{
    for (auto [id, pos] : world.view<Position>())
    {
        if (pos->x != x || pos->y != y) continue;
        if (world.get<ItemTypeRef>(id)) return id;
    }
    return std::nullopt;
}
