#include "abilities/Ability.hpp"

#include "components/Health.hpp"
#include "components/Name.hpp"
#include "components/Position.hpp"
#include "systems/CollisionSystem.hpp"
#include "systems/CombatSystem.hpp"

#include <algorithm>
#include <string>

int Ability::heal(World& world, EventQueue& events,
                  EntityId target, int amount)
{
    auto* hp = world.get<Health>(target);
    if (!hp || amount <= 0) return 0;

    const int before = hp->current;
    hp->current = std::min(hp->max, hp->current + amount);
    const int healed = hp->current - before;

    if (healed > 0)
    {
        std::string name = "Сущность";
        if (auto* n = world.get<Name>(target)) name = n->value;
        events.push(MessageEvent{
            name + " восстанавливает " + std::to_string(healed) + " HP"
        });
    }
    return healed;
}

void Ability::damage(World& world, EventQueue& events,
                     EntityId target, EntityId source, int amount)
{
    dealDamage(world, events, target, source, amount);
}

bool Ability::teleport(World& world, Map& map, EventQueue& events,
                       EntityId target, int x, int y)
{
    if (!world.isAlive(target)) return false;
    if (!map.isWalkable(x, y)) return false;
    if (isOccupied(world, x, y, target)) return false;

    auto* pos = world.get<Position>(target);
    if (!pos) return false;

    pos->x = x;
    pos->y = y;

    std::string name = "Сущность";
    if (auto* n = world.get<Name>(target)) name = n->value;
    events.push(MessageEvent{name + " телепортируется"});
    return true;
}

void Ability::message(EventQueue& events, std::string text)
{
    events.push(MessageEvent{std::move(text)});
}
