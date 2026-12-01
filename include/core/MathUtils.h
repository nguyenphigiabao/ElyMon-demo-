#pragma once

#include <algorithm>
#include <cmath>

#include "raylib.h"

// Small, dependency-free vector helpers. Named functions (instead of operator
// overloads) avoid clashing with raymath's optional C++ operators.
namespace elymon::math {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTau = kPi * 2.0f;
constexpr float kRadToDeg = 180.0f / kPi;
constexpr float kDegToRad = kPi / 180.0f;

inline Vector2 Add(Vector2 a, Vector2 b) { return {a.x + b.x, a.y + b.y}; }
inline Vector2 Sub(Vector2 a, Vector2 b) { return {a.x - b.x, a.y - b.y}; }
inline Vector2 Scale(Vector2 v, float s) { return {v.x * s, v.y * s}; }
inline float Dot(Vector2 a, Vector2 b) { return a.x * b.x + a.y * b.y; }
inline float LengthSq(Vector2 v) { return v.x * v.x + v.y * v.y; }
inline float Length(Vector2 v) { return std::sqrt(LengthSq(v)); }
inline float DistanceSq(Vector2 a, Vector2 b) { return LengthSq(Sub(a, b)); }
inline float Distance(Vector2 a, Vector2 b) { return Length(Sub(a, b)); }

inline Vector2 Normalize(Vector2 v) {
    const float len = Length(v);
    if (len <= 1e-6f) return {0.0f, 0.0f};
    return {v.x / len, v.y / len};
}

inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }
inline Vector2 Lerp(Vector2 a, Vector2 b, float t) { return {Lerp(a.x, b.x, t), Lerp(a.y, b.y, t)}; }
inline float Clamp(float v, float lo, float hi) { return std::max(lo, std::min(v, hi)); }

inline Vector2 FromAngle(float radians) { return {std::cos(radians), std::sin(radians)}; }

inline Vector2 Rotate(Vector2 v, float radians) {
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}

// Frame-rate independent exponential smoothing factor.
inline float ExpSmoothing(float rate, float dt) { return 1.0f - std::exp(-rate * dt); }
// Shortest-way blend between two angles (radians).
inline float LerpAngle(float a, float b, float t) {
    float d = std::fmod(b - a + 3.14159265f, 6.28318531f);
    if (d < 0.0f) d += 6.28318531f;
    return a + (d - 3.14159265f) * t;
}

// Moves `current` towards `target` by at most `maxDelta`.
inline float Approach(float current, float target, float maxDelta) {
    if (current < target) return std::min(current + maxDelta, target);
    return std::max(current - maxDelta, target);
}

inline Rectangle Expand(Rectangle r, float margin) {
    return {r.x - margin, r.y - margin, r.width + margin * 2.0f, r.height + margin * 2.0f};
}

inline bool RectsOverlap(Rectangle a, Rectangle b) {
    return a.x < b.x + b.width && a.x + a.width > b.x && a.y < b.y + b.height && a.y + a.height > b.y;
}

}  // namespace elymon::math
