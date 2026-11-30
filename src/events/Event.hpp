#pragma once

#include "ecs/Entity.hpp"

#include <string>
#include <variant>

// ---------------------------------------------------------------------------
// События — факты, которые произошли в мире.
//
// Почему std::variant, а не иерархия классов:
//   - события — это данные (struct с полями), а не поведение. Наследование
//     с виртуальным dispatch добавило бы boilerplate без пользы;
//   - std::visit даёт exhaustive-обработку: добавил новый тип события —
//     компилятор заставит обработать его во всех подписчиках (если те
//     используют std::visit без default);
//   - variant копируется/перемещается дёшево, хранится в vector — локальность.
//
// Почему не голый enum + union:
//   - variant типобезопасен, не надо помнить «какой сейчас активен»;
//   - std::visit проверяет полноту.
// ---------------------------------------------------------------------------

// Кто-то получил урон (и, возможно, умер — это отдельное событие).
struct DamageEvent
{
    EntityId target;
    EntityId source;       // кто нанёс (может быть «мёртвый» EntityId{})
    int      amount;
    int      remainingHp;  // HP после удара — для лога
    int      maxHp;
    std::string targetName;
};

// Сущность умерла. DeathSystem по нему делает destroy.
struct DeathEvent
{
    EntityId victim;
    std::string victimName;
};

// Игрок (или кто-то) что-то подобрал.
struct PickupEvent
{
    EntityId who;
    std::string itemName;
};

// Просто сообщение в лог. Для случаев, когда событие — только текст.
struct MessageEvent
{
    std::string text;
};

// Все события мира.
using Event = std::variant<DamageEvent, DeathEvent, PickupEvent, MessageEvent>;
