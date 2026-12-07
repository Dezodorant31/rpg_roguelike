#pragma once

#include "save/GameMemento.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <optional>
#include <string>

class SaveSystem
{
public:
    static bool save(const std::string& path, const GameMemento& m)
    {
        nlohmann::json j;
        j["seed"]   = m.seed;
        j["player"] = {
            {"x", m.playerX}, {"y", m.playerY},
            {"hp", m.playerHp}, {"maxHp", m.playerMaxHp}
        };

        j["inventory"] = nlohmann::json::array();
        for (const auto& item : m.inventory)
            j["inventory"].push_back({{"type", item.typeId}});

        j["groundItems"] = nlohmann::json::array();
        for (const auto& g : m.groundItems)
            j["groundItems"].push_back({
                {"type", g.typeId}, {"x", g.x}, {"y", g.y}
            });

        j["monsters"] = nlohmann::json::array();
        for (const auto& mon : m.monsters)
            j["monsters"].push_back({
                {"type", mon.typeId}, {"x", mon.x}, {"y", mon.y}, {"hp", mon.hp}
            });

        j["map"] = {
            {"width", m.width}, {"height", m.height},
            {"explored", m.explored}
        };

        std::ofstream file(path);
        if (!file.is_open()) return false;
        file << j.dump(2);
        return file.good();
    }

    static std::optional<GameMemento> load(const std::string& path)
    {
        std::ifstream file(path);
        if (!file.is_open()) return std::nullopt;

        nlohmann::json j;
        try { file >> j; }
        catch (const nlohmann::json::exception&) { return std::nullopt; }

        GameMemento m;
        try
        {
            m.seed        = j.at("seed").get<std::uint32_t>();
            m.playerX     = j.at("player").at("x").get<std::int32_t>();
            m.playerY     = j.at("player").at("y").get<std::int32_t>();
            m.playerHp    = j.at("player").at("hp").get<int>();
            m.playerMaxHp = j.at("player").at("maxHp").get<int>();

            for (const auto& item : j.at("inventory"))
                m.inventory.push_back(ItemSnapshot{
                    item.at("type").get<std::string>()});

            for (const auto& g : j.at("groundItems"))
                m.groundItems.push_back(GroundItemSnapshot{
                    g.at("type").get<std::string>(),
                    g.at("x").get<std::int32_t>(),
                    g.at("y").get<std::int32_t>()});

            for (const auto& mon : j.at("monsters"))
                m.monsters.push_back(MonsterSnapshot{
                    mon.at("type").get<std::string>(),
                    mon.at("x").get<std::int32_t>(),
                    mon.at("y").get<std::int32_t>(),
                    mon.at("hp").get<int>()});

            m.width  = j.at("map").at("width").get<int>();
            m.height = j.at("map").at("height").get<int>();
            m.explored = j.at("map").at("explored").get<std::vector<std::uint8_t>>();
        }
        catch (const nlohmann::json::exception&) { return std::nullopt; }

        return m;
    }
};
