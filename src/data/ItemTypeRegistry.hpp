#pragma once

#include "data/ItemType.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <stdexcept>
#include <string>
#include <unordered_map>

// ---------------------------------------------------------------------------
// ItemTypeRegistry — реестр типов предметов из JSON.
//
// Формат (assets/data/items.json):
// {
//   "items": [
//     { "id": "healing_potion", "name": "Зелье лечения", "ability": "heal",
//       "power": 10, "color": [200, 60, 200], "size": 0.5 },
//     ...
//   ]
// }
// ---------------------------------------------------------------------------
class ItemTypeRegistry
{
public:
    explicit ItemTypeRegistry(const std::string& jsonPath)
    {
        std::ifstream file(jsonPath);
        if (!file.is_open())
            throw std::runtime_error("Не удалось открыть " + jsonPath);

        nlohmann::json j;
        file >> j;

        for (const auto& entry : j.at("items"))
        {
            ItemType t;
            t.id        = entry.at("id").get<std::string>();
            t.name      = entry.at("name").get<std::string>();
            t.abilityId = entry.at("ability").get<std::string>();
            t.power     = entry.value("power", 0);

            if (entry.contains("color"))
            {
                const auto& c = entry.at("color");
                t.color = sf::Color(
                    c.at(0).get<std::uint8_t>(),
                    c.at(1).get<std::uint8_t>(),
                    c.at(2).get<std::uint8_t>());
            }
            t.sizeRatio = entry.value("size", 0.5f);

            types_[t.id] = std::move(t);
        }
    }

    [[nodiscard]] const ItemType* find(const std::string& id) const
    {
        auto it = types_.find(id);
        return it == types_.end() ? nullptr : &it->second;
    }

    [[nodiscard]] const ItemType& at(const std::string& id) const
    {
        auto* t = find(id);
        if (!t) throw std::out_of_range("ItemType not found: " + id);
        return *t;
    }

private:
    std::unordered_map<std::string, ItemType> types_;
};
