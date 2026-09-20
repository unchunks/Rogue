#pragma once

#include <functional>
#include <typeindex>
#include <unordered_map>
#include <vector>
#include <memory>

class EventBus
{
public:
    template <typename EventType>
    using Handler = std::function<void(const EventType&)>;

    template <typename EventType>
    void Subscribe(Handler<EventType> handler)
    {
        auto type = std::type_index(typeid(EventType));
        mHandlers[type].push_back([handler](const void* evt) {
            handler(*static_cast<const EventType*>(evt));
        });
    }

    template <typename EventType>
    void Publish(const EventType& event)
    {
        auto it = mHandlers.find(std::type_index(typeid(EventType)));
        if (it != mHandlers.end())
        {
            for (auto& handler : it->second)
            {
                handler(&event);
            }
        }
    }

    void Clear()
    {
        mHandlers.clear();
    }

private:
    using GenericHandler = std::function<void(const void*)>;
    std::unordered_map<std::type_index, std::vector<GenericHandler>> mHandlers;
};
