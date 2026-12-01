#include "systems/Notifications.h"

#include <algorithm>

namespace elymon {

void NotificationFeed::Push(const std::string& text, Color color, float duration) {
    for (Notification& n : items_) {
        if (n.text == text) {
            n.age = std::min(n.age, 0.25f);  // keep it on screen, no duplicate
            n.duration = duration;
            n.color = color;
            return;
        }
    }
    items_.push_back(Notification{text, color, 0.0f, duration});
    while (items_.size() > kMaxItems) items_.pop_front();
}

void NotificationFeed::Update(float dt) {
    for (Notification& n : items_) n.age += dt;
    items_.erase(std::remove_if(items_.begin(), items_.end(), [](const Notification& n) { return n.age >= n.duration; }),
                 items_.end());
}

}  // namespace elymon
