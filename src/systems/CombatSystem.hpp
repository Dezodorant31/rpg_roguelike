#pragma once

#include "components/Health.hpp"
#include "components/Name.hpp"
#include "ecs/World.hpp"
#include "events/EventQueue.hpp"

#include <string>

// ---------------------------------------------------------------------------
// dealDamage — нанести урон и запушить события.
//
// Что изменилось:
//   - больше не возвращает строку (лог — забота MessageLogSystem);
//   - пушит DamageEvent (всегда) и DeathEvent (если умер);
//   - НЕ делает destroy — это забота DeathSystem.
//
// Почему не destroy здесь:
//   - destroy — это мутация World. Если делать её в момент нанесения урона,
//     вызывающий (Behavior, Command) может держать EntityId, который уже
//     невалиден. Разделение: «нанесли урон» → событие, «убрать труп» →
//     отдельная система. Это позволяет, например, «предсмертный удар»
//     (монстр умирает, но сначала бьёт) — сначала DamageEvent, потом
//     DeathEvent, порядок в очереди сохраняется.
// ---------------------------------------------------------------------------
inline void dealDamage(World& world, EventQueue& events,
                       EntityId target, EntityId source, int amount)
{
    auto* hp = world.get<Health>(target);
    if (!hp) return;

    hp->current -= amount;

    std::string name = "Сущность";
    if (auto* n = world.get<Name>(target))
        name = n->value;

    events.push(DamageEvent{
        .target      = target,
        .source      = source,
        .amount      = amount,
        .remainingHp = hp->current,
        .maxHp       = hp->max,
        .targetName  = name
    });

    if (hp->isDead())
    {
        events.push(DeathEvent{
            .victim     = target,
            .victimName = name
        });
    }
}
