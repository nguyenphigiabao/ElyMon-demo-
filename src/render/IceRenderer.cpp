#include "render/WorldRenderer.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"
#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include <algorithm>
#include <cmath>

namespace elymon {
using namespace math;

namespace {
void DrawRimCrystal(Vector2 center, float radius, float angle, float growth, float alpha, int index) {
    const Vector2 axis = FromAngle(angle);
    const Vector2 side{-axis.y, axis.x};
    const float root = radius * (0.61f + 0.025f * (index % 3));
    // The pointed tip, rather than the padded SVG bounds, meets the real radius.
    const float reach = root + (radius - 1.0f - root) * growth;
    const float width = radius * (index % 2 == 0 ? 0.085f : 0.065f) * growth;
    const Vector2 base = Add(center, Scale(axis, root));
    const Vector2 tip = Add(center, Scale(axis, reach));
    const Vector2 left = Add(base, Scale(side, -width));
    const Vector2 right = Add(base, Scale(side, width));
    const Vector2 knee = Add(Add(center, Scale(axis, root + (reach - root) * 0.61f)), Scale(side, width * 0.65f));
    const Vector2 ridge = Add(Add(center, Scale(axis, root + (reach - root) * 0.38f)), Scale(side, -width * 0.22f));
    gfx::FillTriangle(left, tip, ridge, gfx::WithAlpha(Color{212, 255, 255, 255}, alpha));
    gfx::FillTriangle(tip, knee, ridge, gfx::WithAlpha(Color{124, 218, 230, 255}, alpha));
    gfx::FillTriangle(knee, right, ridge, gfx::WithAlpha(Color{45, 129, 156, 255}, alpha));
    gfx::FillTriangle(right, left, ridge, gfx::WithAlpha(Color{70, 175, 201, 255}, alpha));
    const Color ink = gfx::WithAlpha(Color{23, 72, 95, 255}, alpha);
    const Vector2 outline[]{left, tip, knee, right, left};
    for (int i = 0; i < 4; ++i) DrawLineEx(outline[i], outline[i + 1], 1.7f, ink);
    DrawLineEx(ridge, tip, 1.2f, gfx::WithAlpha(Color{241, 255, 255, 255}, alpha * 0.9f));
}
}

void WorldRenderer::DrawIceProjectile(const Projectile& p, float time) {
    time = p.age;
    const bool shard = p.look == ProjectileLook::Shard;
    const float angle = std::atan2(p.velocity.y, p.velocity.x) * kRadToDeg;
    // Crisp fading feather echoes, not the fireball's glowing comet tail.
    for (int i = p.trailCount - 1; i >= 2; i -= 3) {
        const float t = static_cast<float>(i) / static_cast<float>(p.trail.size());
        DrawVfxSprite(shard ? VfxSprite::IceWind : VfxSprite::IceFeather,
                      p.trail[static_cast<std::size_t>(i)], p.radius * (1.0f - t * 0.5f), angle,
                      gfx::WithAlpha(WHITE, 0.27f * (1.0f - t)));
    }
    DrawVfxSprite(shard ? VfxSprite::IceShard : VfxSprite::IceFeather, p.position,
                  p.radius * (shard ? 2.0f : 1.8f), angle, WHITE);
    if (shard) {
        const Vector2 tip = Add(p.position, Scale(FromAngle(angle * kDegToRad), p.radius));
        DrawVfxSprite(VfxSprite::Star4, tip, 9.0f + 2.0f * std::sin(time * 22.0f), 0.0f,
                      gfx::WithAlpha(Color{225, 255, 255, 255}, 0.85f));
    }
}

void WorldRenderer::DrawIceZone(const GroundZone& z, float fade, float time) {
    time = z.age;
    const bool bloom = z.visual == 3;
    const float grow = std::min(1.0f, z.age / (bloom ? 0.12f : 0.3f));
    // The edge always shows the actual hit radius. Crystal geometry stays inside it.
    DrawCircleV(z.position, z.radius, gfx::WithAlpha(Color{39, 130, 161, 255}, 0.16f * fade));
    DrawVfxSprite(VfxSprite::IceFrost, z.position, z.radius * 2.0f * grow, 0.0f,
                  gfx::WithAlpha(WHITE, 0.85f * fade));
    DrawRing(z.position, z.radius - 2.0f, z.radius, 0.0f, 360.0f, 96,
             gfx::WithAlpha(Color{188, 246, 255, 255}, 0.65f * fade));

    if (bloom) {
        // Radial flower: eight outer blades, six inner blades; delayed growth per
        // petal and an asymmetric ridge give the sharp broken-crystal reference.
        const float melt = std::clamp((z.mistDelay - z.age) / 0.45f, 0.0f, 1.0f);
        // A third ring of narrow pillars fills the empty annulus, on every VFX quality.
        // Geometry is bounded by the unchanged gameplay circle; F never uses this ring.
        for (int i = 0; i < 24; ++i) {
            const float angle = kTau * static_cast<float>(i) / 24.0f + 0.12f;
            const float u = std::clamp((z.age - 0.025f * (i % 3)) / 0.17f, 0.0f, 1.0f);
            DrawRimCrystal(z.position, z.radius, angle, 1.0f - std::pow(1.0f - u, 3.0f), melt, i);
        }
        for (int layer = 0; layer < 2; ++layer) {
            const int count = layer == 0 ? 8 : 6;
            for (int i = 0; i < count; ++i) {
                const float a = kTau * static_cast<float>(i) / static_cast<float>(count) + (layer == 0 ? 0.12f : 0.48f);
                const float delay = static_cast<float>(i % 3) * 0.025f + static_cast<float>(layer) * 0.035f;
                const float u = std::clamp((z.age - delay) / 0.14f, 0.0f, 1.0f);
                const float pop = 1.0f - std::pow(1.0f - u, 3.0f);
                const float height = z.radius * (layer == 0 ? 0.74f : 0.55f) * pop * (0.92f + 0.08f * std::sin(static_cast<float>(i) * 4.3f));
                const Vector2 base = Add(z.position, Scale(FromAngle(a), z.radius * (layer == 0 ? 0.24f : 0.16f)));
                const auto sprite = static_cast<VfxSprite>(static_cast<int>(VfxSprite::IceCluster1) + i % 3);
                DrawVfxSprite(sprite, base, height, a * kRadToDeg + 90.0f, gfx::WithAlpha(WHITE, melt), {0.5f, 0.95f});
            }
        }
        DrawVfxSprite(VfxSprite::IceSnow, z.position, z.radius * 0.42f * grow, 12.0f,
                      gfx::WithAlpha(WHITE, melt * 0.9f));
        // Low mist after the crystal phase; per-zone animation follows simulation time.
        const float mist = (1.0f - melt) * fade;
        for (int i = 0; i < 5; ++i) {
            const float a = static_cast<float>(i) * 2.4f + z.age * 0.12f;
            const Vector2 p = Add(z.position, Scale(FromAngle(a), z.radius * 0.42f));
            DrawVfxSprite(VfxSprite::IceMist, p, z.radius * 0.40f, 0.0f, gfx::WithAlpha(WHITE, mist * 0.5f));
        }
    } else {
        // F is a low frozen field. Small crystals grow around the perimeter,
        // leaving its centre open; the last 0.35s brighten before the freeze pulse.
        const float ending = 1.0f - std::min(1.0f, z.remaining / 0.35f);
        for (int i = 0; i < 10; ++i) {
            const float a = static_cast<float>(i) * kTau / 10.0f;
            const Vector2 at = Add(z.position, Scale(FromAngle(a), z.radius * 0.78f));
            const float emergence = std::clamp(z.age * 3.0f - static_cast<float>(i % 3) * 0.15f, 0.0f, 1.0f);
            DrawVfxSprite(static_cast<VfxSprite>(static_cast<int>(VfxSprite::IceCluster1) + i % 3), at,
                          z.radius * (0.19f + 0.06f * ending) * emergence, a * kRadToDeg + 90.0f,
                          gfx::WithAlpha(WHITE, std::min(1.0f, z.remaining / 0.12f)));
        }
    }
    // Sparse snow highlights shared by the field and the aftermath, no noise blanket.
    for (int i = 0; i < 4; ++i) {
        const float phase = std::fmod(z.age * 0.65f + static_cast<float>(i) * 0.23f, 1.0f);
        const float a = static_cast<float>(i) * 2.4f;
        const Vector2 p = Add(z.position, {std::cos(a) * z.radius * 0.55f, std::sin(a) * z.radius * 0.55f - phase * 14.0f});
        DrawVfxSprite(VfxSprite::IceSnow, p, 8.0f, time * 8.0f, gfx::WithAlpha(WHITE, (1.0f - phase) * fade * 0.65f));
    }
}

void WorldRenderer::DrawIced(Vector2 p, float radius, float time, bool frozen, float remaining) {
    const float fade = std::min(1.0f, remaining / 0.18f);
    if (frozen) {
        DrawVfxSprite(VfxSprite::IceShell, p, radius * 2.5f, 0.0f, gfx::WithAlpha(WHITE, fade));
        for (int i = 0; i < 3; ++i) {
            const float a = 0.5f + static_cast<float>(i) * 2.1f;
            const Vector2 at = Add(p, Scale(FromAngle(a), radius * 0.8f));
            DrawVfxSprite(VfxSprite::IceCluster1, at, radius * 0.65f, a * kRadToDeg + 90.0f, gfx::WithAlpha(WHITE, fade));
        }
    } else {
        DrawVfxSprite(VfxSprite::IceFrost, p, radius * 2.3f, 0.0f, gfx::WithAlpha(WHITE, 0.6f * fade));
        DrawVfxSprite(VfxSprite::IceMist, {p.x, p.y + radius * 0.5f}, radius * 0.7f, 0.0f, gfx::WithAlpha(WHITE, 0.4f * fade));
    }
    DrawVfxSprite(VfxSprite::IceSnow, {p.x + radius * 0.7f, p.y - radius * 0.65f}, frozen ? 12.0f : 8.0f,
                  time * 12.0f, gfx::WithAlpha(WHITE, fade * 0.8f));
}
}  // namespace elymon
