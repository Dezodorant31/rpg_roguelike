#pragma once

#include "ecs/World.hpp"
#include "events/EventQueue.hpp"
#include "world/Map.hpp"
#include "data/ItemType.hpp"

#include <string>

// ---------------------------------------------------------------------------
// Ability — Subclass Sandbox для способностей предметов.
//
// Идея: базовый класс даёт наследникам набор защищённых «кирпичиков»
// (heal, damage, teleport, pushEvent). Наследники (HealAbility,
// DamageAbility, TeleportAbility) собирают из них конкретное поведение,
// но НЕ имеют доступа к World/Map напрямую — только через эти кирпичики.
//
// Почему это лучше, чем «наследник делает что хочет»:
//   - инварианты в одном месте: heal() клампит до max, teleport() проверяет
//     границы карты и занятость клетки. Наследник не может «случайно»
//     вылечить выше max или телепортировать в стену;
//   - единый API: новый наследник пишет 5 строк, а не 50;
//   - тесты: кирпичики тестируются отдельно (heal клампит, teleport не в стену).
//
// Почему use() возвращает void, а не bool:
//   - способность либо применилась (события ушли), либо нет (не смогла —
//     например, heal на полном HP не пушит событие). Это решается внутри
//     кирпичика, а не сигнатурой. UseItemCommand всё равно не может
//     «отменить» ход — предмет уже потрачен.
// ---------------------------------------------------------------------------
class Ability
{
public:
    virtual ~Ability() = default;

    // Применить способность к цели. type — данные предмета (power и т.д.).
    virtual void use(World& world, Map& map, EventQueue& events,
                     EntityId user, EntityId target,
                     const ItemType& type) const = 0;

    [[nodiscard]] virtual const char* name() const = 0;

protected:
    // ---- Кирпичики (Subclass Sandbox) ----
    // Наследник вызывает их, но не лезет в World/Map/EventQueue напрямую.

    // Вылечить target на amount. Клампит до max. Пушит MessageEvent.
    // Возвращает фактическое лечение (может быть 0, если уже полный HP).
    static int heal(World& world, EventQueue& events,
                    EntityId target, int amount);

    // Нанести урон target. Пушит DamageEvent (+ DeathEvent если умер).
    static void damage(World& world, EventQueue& events,
                       EntityId target, EntityId source, int amount);

    // Телепортировать target в (x, y), если клетка проходима и не занята.
    // Возвращает true при успехе. Пушит MessageEvent.
    static bool teleport(World& world, Map& map, EventQueue& events,
                         EntityId target, int x, int y);

    // Просто запушить MessageEvent (для «Вы чувствуете себя лучше»).
    static void message(EventQueue& events, std::string text);
};
