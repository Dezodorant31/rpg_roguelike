#pragma once

#include "events/EventQueue.hpp"
#include "ecs/World.hpp"

#include <variant>

// ---------------------------------------------------------------------------
// DeathSystem — подписчик на DeathEvent, удаляет сущность из World.
//
// Почему отдельная система, а не destroy в dealDamage:
//   - см. комментарий в dealDamage. Разделение «нанесли урон» и «убрать
//     труп» позволяет обрабатывать предсмертные эффекты (лут, взрыв);
//   - DeathSystem — единственное место, где происходит destroy по смерти.
//     Если завтра добавим «распад в прах» (ловушка), он пушит DeathEvent,
//     и DeathSystem его уберёт — не надо править ловушку.
//
// Почему std::visit, а не if (holds_alternative<DeathEvent>):
//   - единый стиль с MessageLogSystem;
//   - если добавятся другие события, которые тоже удаляют сущность
//     (например, TeleportEvent с «исчез навсегда»), — добавим ветку.
// ---------------------------------------------------------------------------
class DeathSystem
{
public:
    explicit DeathSystem(World& world) : world_(world) {}

    void handle(const Event& e)
    {
        std::visit([this](const auto& ev) { on(ev); }, e);
    }

private:
    void on(const DeathEvent& e)
    {
        if (world_.isAlive(e.victim))
            world_.destroy(e.victim);
    }

    // Остальные события — no-op.
    void on(const DamageEvent&)  {}
    void on(const PickupEvent&)  {}
    void on(const MessageEvent&) {}

    World& world_;
};
