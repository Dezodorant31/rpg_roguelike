#pragma once

#include "abilities/Ability.hpp"

// ---------------------------------------------------------------------------
// HealAbility — лечит цель на type.power.
//
// 5 строк: только вызов кирпичика. Вся логика (клампинг, событие) — в heal().
// ---------------------------------------------------------------------------
class HealAbility final : public Ability
{
public:
    void use(World& world, Map& /*map*/, EventQueue& events,
             EntityId user, EntityId target,
             const ItemType& type) const override
    {
        (void)user;
        heal(world, events, target, type.power);
    }

    [[nodiscard]] const char* name() const override { return "Heal"; }
};
