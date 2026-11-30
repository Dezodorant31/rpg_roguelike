#pragma once

#include "events/EventQueue.hpp"
#include "systems/MessageLog.hpp"

#include <string>
#include <variant>

// ---------------------------------------------------------------------------
// MessageLogSystem — подписчик на события, пишет их в MessageLog.
//
// Это Observer из списка паттернов: «зависимость один-ко-многим,
// при изменении объекта все зависимые оповещаются».
//
// Здесь EventQueue — «издатель», MessageLogSystem — «подписчик».
// Подписчик не знает, кто именно пушит события (команда, поведение,
// будущая ловушка) — он просто реагирует на факты.
//
// Почему std::visit, а не switch:
//   - exhaustive: добавил новый тип в Event — компилятор заставит
//     обработать (если нет default);
//   - типобезопасно: не надо помнить «какой индекс у DamageEvent».
// ---------------------------------------------------------------------------
class MessageLogSystem
{
public:
    explicit MessageLogSystem(MessageLog& log) : log_(log) {}

    void handle(const Event& e)
    {
        std::visit([this](const auto& ev) { on(ev); }, e);
    }

private:
    void on(const DamageEvent& e)
    {
        if (e.remainingHp <= 0)
            log_.push(e.targetName + " погибает!");
        else
            log_.push(e.targetName + " получает " + std::to_string(e.amount)
                    + " урона (" + std::to_string(e.remainingHp)
                    + "/" + std::to_string(e.maxHp) + ")");
    }

    void on(const DeathEvent& e)
    {
        // Смерть уже залогирована в DamageEvent (remainingHp <= 0).
        // Если DeathEvent пришёл без DamageEvent (например, «распался в прах»),
        // логируем здесь.
        // Чтобы не дублировать — проверяем: если предыдущее сообщение уже
        // про «погибает», пропускаем. Простое решение: DeathEvent не логирует,
        // если DamageEvent уже был. Но у нас DeathEvent пушится ТОЛЬКО после
        // DamageEvent (см. CombatSystem). Поэтому здесь — no-op.
        (void)e;
    }

    void on(const PickupEvent& e)
    {
        log_.push("Вы подобрали: " + e.itemName);
    }

    void on(const MessageEvent& e)
    {
        log_.push(e.text);
    }

    MessageLog& log_;
};
