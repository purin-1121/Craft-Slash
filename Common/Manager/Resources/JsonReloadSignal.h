#pragma once
#include <algorithm>
#include <functional>
#include <memory>
#include <vector>

// Owning a subscription keeps it alive; destruction automatically disconnects it.
class JsonReloadSubscription
{
public:
    JsonReloadSubscription() = default;
    explicit JsonReloadSubscription(std::shared_ptr<std::function<void()>> callback)
        : m_callback(std::move(callback)) {}
    JsonReloadSubscription(const JsonReloadSubscription&) = delete;
    JsonReloadSubscription& operator=(const JsonReloadSubscription&) = delete;
    JsonReloadSubscription(JsonReloadSubscription&&) noexcept = default;
    JsonReloadSubscription& operator=(JsonReloadSubscription&&) noexcept = default;
private:
    std::shared_ptr<std::function<void()>> m_callback;
};

class JsonReloadSignal
{
public:
    JsonReloadSubscription Subscribe(std::function<void()> callback)
    {
        auto slot = std::make_shared<std::function<void()>>(std::move(callback));
        std::erase_if(m_callbacks, [](const auto& entry) { return entry.expired(); });
        m_callbacks.push_back(slot);
        return JsonReloadSubscription(std::move(slot));
    }
    void Publish()
    {
        // Subscribers may subscribe/disconnect other objects inside a callback.
        const auto snapshot = m_callbacks;
        for (const auto& entry : snapshot)
            if (auto callback = entry.lock())
                (*callback)();
        std::erase_if(m_callbacks, [](const auto& entry) { return entry.expired(); });
    }
private:
    std::vector<std::weak_ptr<std::function<void()>>> m_callbacks;
};