#pragma once

#include "input/Command.hpp"

#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>

#include <functional>
#include <memory>
#include <unordered_map>

class InputHandler
{
public:
    InputHandler()
    {
        // Движение
        bindings_[sf::Keyboard::Key::W] = [] { return std::make_unique<MoveCommand>( 0, -1); };
        bindings_[sf::Keyboard::Key::S] = [] { return std::make_unique<MoveCommand>( 0, +1); };
        bindings_[sf::Keyboard::Key::A] = [] { return std::make_unique<MoveCommand>(-1,  0); };
        bindings_[sf::Keyboard::Key::D] = [] { return std::make_unique<MoveCommand>(+1,  0); };

        // Атака в направлении
        bindings_[sf::Keyboard::Key::Up]    = [] { return std::make_unique<AttackCommand>( 0, -1); };
        bindings_[sf::Keyboard::Key::Down]  = [] { return std::make_unique<AttackCommand>( 0, +1); };
        bindings_[sf::Keyboard::Key::Left]  = [] { return std::make_unique<AttackCommand>(-1,  0); };
        bindings_[sf::Keyboard::Key::Right] = [] { return std::make_unique<AttackCommand>(+1,  0); };

        // Ожидание
        bindings_[sf::Keyboard::Key::Space] = [] { return std::make_unique<WaitCommand>(); };

        // Подбор
        bindings_[sf::Keyboard::Key::G] = [] { return std::make_unique<PickupCommand>(); };

        // Использование предметов из инвентаря (слоты 1, 2, 3 → индексы 0, 1, 2)
        bindings_[sf::Keyboard::Key::Num1] = [] { return std::make_unique<UseItemCommand>(0); };
        bindings_[sf::Keyboard::Key::Num2] = [] { return std::make_unique<UseItemCommand>(1); };
        bindings_[sf::Keyboard::Key::Num3] = [] { return std::make_unique<UseItemCommand>(2); };
    }

    // Создать команду по клавише. Возвращает nullptr, если клавиша не смаплена.
    [[nodiscard]] std::unique_ptr<Command> makeCommand(const sf::Event& event) const
    {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>())
        {
            auto it = bindings_.find(key->code);
            if (it != bindings_.end())
                return it->second();
        }
        return nullptr;
    }

private:
    using CommandFactory = std::function<std::unique_ptr<Command>()>;
    std::unordered_map<sf::Keyboard::Key, CommandFactory> bindings_;
};
