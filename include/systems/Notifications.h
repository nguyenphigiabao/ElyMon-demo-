#pragma once

#include <deque>
#include <string>

#include "raylib.h"

namespace elymon {

struct Notification {
    std::string text;
    Color color{255, 246, 226, 255};
    float age = 0.0f;
    float duration = 3.0f;
};

// Short on-screen messages ("Crafted Wooden Axe!", "Level Up!"). Logic only; the HUD draws them.
class NotificationFeed {
public:
    // Re-posting the newest message just refreshes it instead of stacking duplicates.
    void Push(const std::string& text, Color color, float duration = 3.0f);
    void Update(float dt);
    void Clear() { items_.clear(); }
    const std::deque<Notification>& Items() const { return items_; }

private:
    std::deque<Notification> items_;
    static constexpr std::size_t kMaxItems = 5;
};

}  // namespace elymon
