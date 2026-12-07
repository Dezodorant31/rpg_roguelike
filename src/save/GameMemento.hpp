#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct MonsterSnapshot
{
    std::string typeId;
    std::int32_t x = 0;
    std::int32_t y = 0;
    int hp = 0;
};

struct ItemSnapshot
{
    std::string typeId;
};

struct GroundItemSnapshot
{
    std::string typeId;
    std::int32_t x = 0;
    std::int32_t y = 0;
};

struct GameMemento
{
    std::uint32_t seed = 0;

    std::int32_t playerX = 0;
    std::int32_t playerY = 0;
    int          playerHp = 30;
    int          playerMaxHp = 30;

    std::vector<ItemSnapshot>       inventory;
    std::vector<GroundItemSnapshot> groundItems;
    std::vector<MonsterSnapshot>    monsters;

    int width  = 0;
    int height = 0;
    std::vector<std::uint8_t> explored;
};
