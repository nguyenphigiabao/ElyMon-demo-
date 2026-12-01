#include "world/CameraController.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"

namespace elymon {

using namespace elymon::math;

void CameraController::Init(const CameraConfig& config, Vector2 target) {
    config_ = config;
    camera_ = Camera2D{};
    camera_.target = target;
    camera_.rotation = 0.0f;
    camera_.zoom = config_.baseZoom;
}

void CameraController::ApplyScreen(int screenWidth, int screenHeight) {
    screenWidth_ = std::max(1, screenWidth);
    screenHeight_ = std::max(1, screenHeight);
    camera_.offset = {static_cast<float>(screenWidth_) * 0.5f, static_cast<float>(screenHeight_) * 0.5f};
    camera_.zoom = config_.baseZoom * static_cast<float>(screenHeight_) / config_.referenceHeight;
}

Vector2 CameraController::ClampTarget(Vector2 target, Rectangle bounds) const {
    const float halfW = static_cast<float>(screenWidth_) * 0.5f / camera_.zoom;
    const float halfH = static_cast<float>(screenHeight_) * 0.5f / camera_.zoom;
    const float m = config_.boundsMargin;

    auto clampAxis = [](float value, float lo, float hi, float half) {
        if (hi - lo <= half * 2.0f) return (lo + hi) * 0.5f;  // view wider than the world
        return Clamp(value, lo + half, hi - half);
    };
    return {clampAxis(target.x, bounds.x - m, bounds.x + bounds.width + m, halfW),
            clampAxis(target.y, bounds.y - m, bounds.y + bounds.height + m, halfH)};
}

void CameraController::Update(float dt, Vector2 focus, Rectangle worldBounds, int screenWidth, int screenHeight) {
    ApplyScreen(screenWidth, screenHeight);
    const Vector2 desired = ClampTarget(focus, worldBounds);
    camera_.target = Lerp(camera_.target, desired, ExpSmoothing(config_.smoothing, dt));
}

void CameraController::SnapTo(Vector2 focus, Rectangle worldBounds, int screenWidth, int screenHeight) {
    ApplyScreen(screenWidth, screenHeight);
    camera_.target = ClampTarget(focus, worldBounds);
}

Vector2 CameraController::ScreenToWorld(Vector2 screen) const { return GetScreenToWorld2D(screen, camera_); }

void CameraController::UpdateShake(float dt) {
    shakeTime_ += dt;
    trauma_ = std::max(0.0f, trauma_ - dt * 1.6f);  // a full shake settles in ~0.6 s
}

Camera2D CameraController::RenderCamera() const {
    Camera2D c = camera_;
    if (!shakeEnabled_ || trauma_ <= 0.0f || shakeIntensity_ <= 0.0f) return c;
    // Smooth pseudo-noise (sum of incommensurate sines), not random per frame.
    auto noise = [this](float seed) {
        return 0.5f * std::sin(shakeTime_ * 31.0f + seed) + 0.3f * std::sin(shakeTime_ * 53.0f + seed * 2.3f) +
               0.2f * std::sin(shakeTime_ * 89.0f + seed * 4.1f);
    };
    const float k = trauma_ * trauma_ * shakeIntensity_;
    const float scale = static_cast<float>(screenHeight_) / 1080.0f;
    c.offset.x += noise(1.7f) * 12.0f * k * scale;
    c.offset.y += noise(5.3f) * 12.0f * k * scale;
    c.rotation += noise(9.1f) * 0.7f * k;
    return c;
}

Rectangle CameraController::VisibleWorldRect(float margin) const {
    const float halfW = static_cast<float>(screenWidth_) * 0.5f / camera_.zoom;
    const float halfH = static_cast<float>(screenHeight_) * 0.5f / camera_.zoom;
    return {camera_.target.x - halfW - margin, camera_.target.y - halfH - margin, (halfW + margin) * 2.0f,
            (halfH + margin) * 2.0f};
}

}  // namespace elymon
