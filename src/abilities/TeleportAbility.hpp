#pragma once

#include "abilities/Ability.hpp"
#include "components/Position.hpp"

#include <random>

// ---------------------------------------------------------------------------
// TeleportAbility — телепортирует пользователя в случайную проходимую клетку
// в радиусе type.power (если power = 0 — радиус 10 по умолчанию).
//
// Почему случайную, а не «в точку X»:
//   - UseItemCommand не знает, куда целиться (нет UI выбора точки);
//   - для свитка телепортации «куда-нибудь» — классика roguelike.
//   Если захочешь «телепорт в точку» — добавишь параметр в use() или
//   отдельный TargetCommand. Пока — так.
// ---------------------------------------------------------------------------
class TeleportAbility final : public Ability
{
public:
    void use(World& world, Map& map, EventQueue& events,
             EntityId user, EntityId /*target*/,
             const ItemType& type) const override
    {
        auto* pos = world.get<Position>(user);
        if (!pos) return;

        const int radius = (type.power > 0) ? type.power : 10;

        // Детерминированный «случайный» выбор на основе координат:
        // без RNG в сигнатуре Ability. Для свитка — достаточно.
        // (Настоящий RNG — если понадобится, добавим RNG& в use().)
        std::mt19937 rng(static_cast<std::uint32_t>(pos->x * 73856093)
                       ^ static_cast<std::uint32_t>(pos->y * 19349663));

        std::uniform_int_distribution<int> dist(-radius, radius);

        for (int attempt = 0; attempt < 20; ++attempt)
        {
            const int nx = pos->x + dist(rng);
            const int ny = pos->y + dist(rng);
            if (teleport(world, map, events, user, nx, ny))
                return;
        }

        message(events, "Телепортация не удалась");
    }

    [[nodiscard]] const char* name() const override { return "Teleport"; }
};
