#pragma once

#include "core/Config.h"
#include "raylib.h"

namespace elymon {

// Smooth-follow Camera2D. Zoom scales with window height so the same amount of
// world is visible at any resolution.
class CameraController {
public:
    void Init(const CameraConfig& config, Vector2 target);
    void Update(float dt, Vector2 focus, Rectangle worldBounds, int screenWidth, int screenHeight);
    void SnapTo(Vector2 focus, Rectangle worldBounds, int screenWidth, int screenHeight);

    const Camera2D& Camera() const { return camera_; }
    Vector2 ScreenToWorld(Vector2 screen) const;
    Rectangle VisibleWorldRect(float margin = 0.0f) const;

private:
    void ApplyScreen(int screenWidth, int screenHeight);
    Vector2 ClampTarget(Vector2 target, Rectangle worldBounds) const;

    CameraConfig config_;
    Camera2D camera_{};
    int screenWidth_ = 1;
    int screenHeight_ = 1;
};

}  // namespace elymon
