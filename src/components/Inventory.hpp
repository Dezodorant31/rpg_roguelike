#pragma once

#include "ecs/Entity.hpp"

#include <vector>

// ---------------------------------------------------------------------------
// Inventory — что лежит у сущности.
//
// Хранит EntityId предметов (а не ItemType*), потому что предмет — это
// сущность в World: у него есть Position (пока лежит на карте), Renderable,
// ItemTypeRef. Когда подобрали — Position убирается, EntityId переезжает
// в Inventory. Когда используем — EntityId удаляется из Inventory и из World.
//
// Почему не std::vector<ItemType*>:
//   - предмет может иметь состояние (заряды, прочность) — тогда компоненты
//     на сущности предмета, а не в ItemType (который общий для всех зелий);
//   - EntityId позволяет «выбросить» предмет обратно на карту (добавить
//     Position, убрать из Inventory) без потери данных.
// ---------------------------------------------------------------------------
struct Inventory
{
    static constexpr std::size_t kMaxSlots = 10;
    std::vector<EntityId> items;
};
