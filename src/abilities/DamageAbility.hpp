#pragma once

#include "abilities/Ability.hpp"

// ---------------------------------------------------------------------------
// DamageAbility — наносит урон цели на type.power.
//
// target — это цель (монстр, в которого «бьём» мечом). source — user
// (кто наносит). Так DamageEvent знает, кто нанёс урон.
// ---------------------------------------------------------------------------
class DamageAbility final : public Ability
{
public:
    void use(World& world, Map& /*map*/, EventQueue& events,
             EntityId user, EntityId target,
             const ItemType& type) const override
    {
        damage(world, events, target, user, type.power);
    }

    [[nodiscard]] const char* name() const override { return "Damage"; }
};
