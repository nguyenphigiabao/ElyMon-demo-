#pragma once

#include <algorithm>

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
    Vector2 ScreenToWorld(Vector2 screen) const;  // never shaken: aiming and clicks stay exact
    Rectangle VisibleWorldRect(float margin = 0.0f) const;

    // Screen shake (Phase 3.5H-D): visual only. "Trauma" 0..1 adds up from explosions and
    // decays over time; the drawn offset is trauma^2 x max offset, with smooth noise.
    void AddTrauma(float amount) { trauma_ = std::min(1.0f, trauma_ + std::max(0.0f, amount)); }
    void SetShake(bool enabled, float intensity) { shakeEnabled_ = enabled; shakeIntensity_ = intensity; }
    void UpdateShake(float dt);
    Camera2D RenderCamera() const;  // Camera() + shake offset, for drawing only
    float Trauma() const { return trauma_; }

private:
    void ApplyScreen(int screenWidth, int screenHeight);
    Vector2 ClampTarget(Vector2 target, Rectangle worldBounds) const;

    CameraConfig config_;
    Camera2D camera_{};
    int screenWidth_ = 1;
    int screenHeight_ = 1;
    float trauma_ = 0.0f;
    float shakeTime_ = 0.0f;
    bool shakeEnabled_ = true;
    float shakeIntensity_ = 0.7f;
};

}  // namespace elymon
