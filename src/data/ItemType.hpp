#pragma once

#include <SFML/Graphics/Color.hpp>
#include <string>

// ---------------------------------------------------------------------------
// ItemType — «тип предмета» как данные (Type Object).
//
// Аналогично MonsterType: один экземпляр на тип (зелье, меч, свиток),
// все конкретные предметы в мире ссылаются на него по id.
//
// abilityId — строка, по которой AbilityRegistry находит Ability.
// Почему строка, а не enum: новый предмет = новая запись в JSON + новый
// класс Ability, без правки enum и перекомпиляции UseItemCommand.
// ---------------------------------------------------------------------------
struct ItemType
{
    std::string id;          // "healing_potion", "sword", "teleport_scroll"
    std::string name;        // "Зелье лечения"
    std::string abilityId;   // "heal", "damage", "teleport"

    int power = 0;           // сила эффекта (лечение на 10, урон 5, ...)

    sf::Color color     = sf::Color::White;
    float     sizeRatio = 0.5f;   // предметы мельче монстров
};
