#pragma once

#include "abilities/DamageAbility.hpp"
#include "abilities/HealAbility.hpp"
#include "abilities/TeleportAbility.hpp"

#include <memory>
#include <string>
#include <unordered_map>

// ---------------------------------------------------------------------------
// AbilityRegistry — id → Ability*.
//
// Аналогично BehaviorRegistry. ItemType::abilityId резолвится через него.
// ---------------------------------------------------------------------------
class AbilityRegistry
{
public:
    AbilityRegistry()
    {
        registerAbility("heal",     std::make_unique<HealAbility>());
        registerAbility("damage",   std::make_unique<DamageAbility>());
        registerAbility("teleport", std::make_unique<TeleportAbility>());
    }

    void registerAbility(const std::string& id,
                         std::unique_ptr<Ability> ability)
    {
        abilities_[id] = std::move(ability);
    }

    [[nodiscard]] const Ability* find(const std::string& id) const
    {
        auto it = abilities_.find(id);
        return it == abilities_.end() ? nullptr : it->second.get();
    }

private:
    std::unordered_map<std::string, std::unique_ptr<Ability>> abilities_;
};
