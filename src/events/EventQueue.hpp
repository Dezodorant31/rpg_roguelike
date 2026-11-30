#pragma once

#include "events/Event.hpp"

#include <functional>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// EventQueue — буфер событий + рассылка подписчикам.
//
// Почему очередь, а не «сразу вызвать подписчиков»:
//   - за один ход может произойти 10 событий. Если рассылать сразу, каждый
//     подписчик дёргается 10 раз. Если накопить и разослать разом —
//     подписчик может обработать «пачку» эффективнее (например, лог
//     отрисует все строки за один кадр);
//   - порядок: события копятся в порядке возникновения, dispatch — в том же
//     порядке. Это важно для лога («сначала удар, потом смерть»).
//
// Почему подписчик — std::function, а не интерфейс Observer:
//   - лямбда короче класса с одним методом;
//   - захват контекста (например, ссылки на MessageLog) — тривиален.
//   Классический Observer (с виртуальным notify) тоже возможен — если
//   понадобится «отписка по указателю», сделаем. Пока function достаточно.
// ---------------------------------------------------------------------------
class EventQueue
{
public:
    using Handler = std::function<void(const Event&)>;

    void subscribe(Handler handler)
    {
        handlers_.push_back(std::move(handler));
    }

    void push(Event e)
    {
        pending_.push_back(std::move(e));
    }

    // Разослать все накопленные события. Очередь очищается.
    // Вызывать раз в кадр после обработки ввода.
    void dispatch()
    {
        // Копируем pending_ в локальный — чтобы подписчик, который сам
        // push'ит события (например, DeathSystem → «труп» → PickupEvent),
        // не сломал итерацию. Новые события попадут в pending_ и будут
        // разосланы в следующем dispatch.
        std::vector<Event> batch = std::move(pending_);
        pending_.clear();

        for (const auto& e : batch)
        {
            for (auto& h : handlers_)
                h(e);
        }
    }

    [[nodiscard]] bool empty() const noexcept { return pending_.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return pending_.size(); }

    void clear() { pending_.clear(); }

private:
    std::vector<Event>    pending_;
    std::vector<Handler>  handlers_;
};
