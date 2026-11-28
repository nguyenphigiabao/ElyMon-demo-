// VFX v2 drawing (Phase 3.5H-D): textured particles, ground decals and shockwaves.
// Particles come from one atlas texture, so each layer is drawn in at most two batches
// (alpha, then additive) plus the ring geometry of shockwaves.
#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "render/WorldRenderer.h"
#include "core/GameSession.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"

namespace elymon {

using namespace elymon::math;

namespace {

Color Lerp3(Color a, Color b, Color c, float t) {
    return t < 0.5f ? gfx::Mix(a, b, t * 2.0f) : gfx::Mix(b, c, (t - 0.5f) * 2.0f);
}

float PopIn(float t) {  // easeOutBack: overshoots a little, then settles
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    const float x = t - 1.0f;
    return 1.0f + c3 * x * x * x + c1 * x * x;
}

float Lerp3(float a, float b, float c, float t) {
    return t < 0.5f ? a + (b - a) * t * 2.0f : b + (c - b) * (t - 0.5f) * 2.0f;
}

void BeginBlend(VfxBlend blend) {
    if (blend == VfxBlend::Additive) BeginBlendMode(BLEND_ADDITIVE);
}

void EndBlend(VfxBlend blend) {
    if (blend == VfxBlend::Additive) EndBlendMode();
}

}  // namespace

void WorldRenderer::DrawVfx(const EffectsSystem& effects, VfxLayer layer) {
    if (!vfxAtlas_.Ready()) return;
    const Texture2D& tex = vfxAtlas_.Texture();

    for (VfxBlend blend : {VfxBlend::Alpha, VfxBlend::Additive}) {
        BeginBlend(blend);

        // Ground decals (scorch, frost, puddles...): fade in, hold, fade out over the last 35%.
        if (layer == VfxLayer::Ground) {
            for (const VfxDecal& d : effects.Decals()) {
                if (d.blend != blend) continue;
                const float age = d.maxLife - d.life;
                const float in = d.fadeIn > 0.0f ? std::min(1.0f, age / d.fadeIn) : 1.0f;
                const float out = std::min(1.0f, d.life / std::max(0.01f, d.maxLife * 0.35f));
                const Color c = gfx::WithAlpha(d.color, d.alpha * in * out * static_cast<float>(d.color.a) / 255.0f);
                const Rectangle src = vfxAtlas_.Source(d.sprite);
                const float w = d.size * 2.0f * vfxAtlas_.Aspect(d.sprite);
                const float h = d.size * 2.0f;
                DrawTexturePro(tex, src, {d.position.x, d.position.y, w, h}, {w * 0.5f, h * 0.5f}, d.rotation * kRadToDeg, c);
            }
        }

        // Shockwaves: ring that grows fast then slows (easeOutCubic) and thins out.
        for (const VfxShockwave& w : effects.Shockwaves()) {
            if (w.layer != layer || w.blend != blend) continue;
            const float k = 1.0f - w.life / std::max(0.001f, w.maxLife);  // 0 -> 1
            const float e = 1.0f - (1.0f - k) * (1.0f - k) * (1.0f - k);
            const float r = w.radiusStart + (w.radiusEnd - w.radiusStart) * e;
            const float th = std::max(1.5f, w.thickness * (1.0f - k));
            const float a = w.alpha * (1.0f - k * k);
            DrawRing(w.position, std::max(0.0f, r - th), r, 0.0f, 360.0f, 72, gfx::WithAlpha(w.color, a));
            // Soft inner fringe.
            DrawRing(w.position, std::max(0.0f, r - th * 2.6f), std::max(0.0f, r - th), 0.0f, 360.0f, 72,
                     gfx::WithAlpha(w.color, a * 0.25f));
        }

        // Particles.
        for (const Particle& p : effects.Particles()) {
            if (!p.alive || p.sprite == VfxSprite::None || p.layer != layer || p.blend != blend) continue;
            const float t = 1.0f - p.life / std::max(0.001f, p.maxLife);  // 0 birth -> 1 death
            Color c = Lerp3(p.color, p.color1, p.color2, t);
            const float alpha = std::clamp(Lerp3(p.alpha0, p.alpha1, p.alpha2, t), 0.0f, 1.0f);
            c.a = static_cast<unsigned char>(static_cast<float>(c.a) * alpha);
            if (c.a == 0) continue;
            float size = p.size * (1.0f + (p.sizeEnd - 1.0f) * t);
            if (p.popIn > 0.0f && t < p.popIn) size *= std::max(0.0f, PopIn(t / p.popIn));
            if (size <= 0.05f) continue;
            // Flipbook / variant: consecutive sprites starting at p.sprite.
            int frame = p.frame0;
            if (p.frames > 1 && p.frameRate > 0.0f) {
                frame = (p.frame0 + static_cast<int>((p.maxLife - p.life) * p.frameRate)) % p.frames;
            }
            const VfxSprite sprite = static_cast<VfxSprite>(static_cast<int>(p.sprite) + frame);
            const Rectangle src = vfxAtlas_.Source(sprite);
            float h = size * 2.0f;
            float w = h * vfxAtlas_.Aspect(sprite);
            float rotation = p.angle;
            if (p.alignToVelocity || p.stretch > 0.0f) {
                const float speed = Length(p.velocity);
                if (speed > 1.0f) rotation = std::atan2(p.velocity.y, p.velocity.x);
                w *= 1.0f + p.stretch * speed;
            }
            DrawTexturePro(tex, src, {p.position.x, p.position.y, w, h}, {w * 0.5f, h * 0.5f}, rotation * kRadToDeg, c);
        }

        EndBlend(blend);
    }
}
// =============================================================================================
// Fire (Red Fox, D3)
// =============================================================================================
void WorldRenderer::DrawVfxSprite(VfxSprite sprite, Vector2 position, float height, float rotationDeg, Color tint,
                                  Vector2 origin) {
    if (!vfxAtlas_.Ready()) return;
    const Rectangle src = vfxAtlas_.Source(sprite);
    const float w = height * vfxAtlas_.Aspect(sprite);
    DrawTexturePro(vfxAtlas_.Texture(), src, {position.x, position.y, w, height}, {w * origin.x, height * origin.y},
                   rotationDeg, tint);
}

void WorldRenderer::DrawFireProjectile(const Projectile& p, float time) {
    const bool big = p.look == ProjectileLook::Fireball;
    const float r = p.radius;
    const float angle = std::atan2(p.velocity.y, p.velocity.x);
    const float back = angle + kPi;
    const float flicker = 1.0f + 0.08f * std::sin(time * 31.0f + p.position.x * 0.05f);

    // 1. Comet tail (additive glow along the recent path) + 2. warm glow underneath.
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < p.trailCount; ++i) {
        const float t = static_cast<float>(i + 1) / static_cast<float>(p.trail.size());
        const Color c = gfx::Mix(Color{255, 170, 70, 255}, Color{220, 60, 30, 255}, t);
        DrawVfxSprite(VfxSprite::SoftGlow, p.trail[static_cast<std::size_t>(i)], r * (big ? 2.6f : 2.0f) * (1.0f - 0.75f * t),
                      0.0f, gfx::WithAlpha(c, (big ? 0.5f : 0.4f) * (1.0f - t)));
    }
    DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * 3.4f * flicker, 0.0f, gfx::WithAlpha(Color{255, 140, 50, 255}, 0.6f));
    EndBlendMode();

    // 3. Flame tongues licking backwards (flipbook, out of phase), outer then inner.
    const int tongues = big ? 6 : 4;
    for (int layer = 0; layer < 2; ++layer) {
        const float scale = layer == 0 ? 1.0f : 0.62f;
        for (int i = 0; i < tongues; ++i) {
            const float k = tongues > 1 ? static_cast<float>(i) / static_cast<float>(tongues - 1) - 0.5f : 0.0f;
            const float sway = 0.12f * std::sin(time * 9.0f + static_cast<float>(i) * 1.7f);
            const float rot = back + k * (big ? 1.25f : 1.0f) + sway;
            const float len = r * (big ? 2.4f : 2.1f) * scale * (0.8f + 0.25f * std::sin(time * 13.0f + static_cast<float>(i) * 2.3f));
            const int frame = (static_cast<int>(time * 16.0f) + i + layer) % 3;
            const VfxSprite s = static_cast<VfxSprite>(static_cast<int>(VfxSprite::Flame1) + frame);
            DrawVfxSprite(s, p.position, len * 0.5f, rot * kRadToDeg, WHITE, {0.08f, 0.5f});
        }
    }

    // 4. Hot core: flat cartoon tones, offset towards the front, small white highlight.
    const Vector2 f = FromAngle(angle);
    const Vector2 core = Add(p.position, Scale(f, r * 0.15f));
    DrawCircleV(p.position, r * 0.92f * flicker, Color{232, 80, 30, 255});
    DrawCircleV(core, r * 0.74f, Color{255, 150, 50, 255});
    DrawCircleV(Add(core, Scale(f, r * 0.1f)), r * 0.5f, Color{255, 214, 90, 255});
    DrawCircleV(Add(core, Scale(f, r * 0.2f)), r * 0.28f, Color{255, 246, 208, 255});
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, core, r * 1.4f, 0.0f, gfx::WithAlpha(Color{255, 230, 160, 255}, 0.55f));
    EndBlendMode();
}

void WorldRenderer::DrawFireZone(const GroundZone& z, float fade, float time) {
    // Hot ground under the flames (flames themselves are particles, VfxLibrary).
    const float pulse = 0.9f + 0.1f * std::sin(time * 6.0f + z.position.x * 0.01f);
    BeginBlendMode(BLEND_ADDITIVE);
    if (z.visual == 2) {
        DrawVfxSprite(VfxSprite::SoftGlow, z.position, z.radius * 2.3f, 0.0f, gfx::WithAlpha(Color{255, 110, 40, 255}, 0.28f * fade * pulse));
        DrawRing(z.position, z.radius * 0.86f, z.radius, 0.0f, 360.0f, 96, gfx::WithAlpha(Color{255, 120, 40, 255}, 0.35f * fade * pulse));
    } else {
        DrawVfxSprite(VfxSprite::SoftGlow, z.position, z.radius * 2.6f, 0.0f, gfx::WithAlpha(Color{255, 120, 40, 255}, 0.3f * fade * pulse));
    }
    EndBlendMode();
}

void WorldRenderer::DrawBurning(Vector2 p, float radius, float time, bool inferno) {
    // Small flames dancing on the target (Burn), more and bigger for Inferno.
    const int n = inferno ? 5 : 3;
    if (inferno) {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawVfxSprite(VfxSprite::SoftGlow, p, radius * 3.0f, 0.0f, gfx::WithAlpha(Color{255, 100, 30, 255}, 0.45f));
        EndBlendMode();
    }
    for (int i = 0; i < n; ++i) {
        const float k = n > 1 ? static_cast<float>(i) / static_cast<float>(n - 1) - 0.5f : 0.0f;
        const float t = std::fmod(time * 1.3f + static_cast<float>(i) * 0.37f, 1.0f);
        const Vector2 at{p.x + k * radius * 1.2f, p.y + radius * 0.35f - t * radius * 0.5f};
        const float h = radius * (inferno ? 0.75f : 0.55f) * (1.0f - 0.45f * t) * (0.9f + 0.15f * std::sin(time * 17.0f + static_cast<float>(i)));
        const int frame = (static_cast<int>(time * 15.0f) + i) % 3;
        const VfxSprite s = static_cast<VfxSprite>(static_cast<int>(VfxSprite::Flame1) + frame);
        DrawVfxSprite(s, at, h, -90.0f + k * 20.0f, gfx::WithAlpha(WHITE, 1.0f - t * t), {0.08f, 0.5f});
    }
}

void WorldRenderer::DrawChargeTelegraph(const GameSession& session, float time) {
    if (!session.HasPet()) return;
    const Pet& pet = session.ActivePet();
    if (!pet.Charging()) return;
    const SkillData* s = session.Skills().Skill(pet, static_cast<SkillSlot>(pet.chargeSlot));
    if (s == nullptr) return;
    const int r = std::max(0, pet.SkillRank(static_cast<SkillSlot>(pet.chargeSlot)) - 1);
    const float radius = s->Get("radius", r, 150.0f);
    const float progress = 1.0f - pet.chargeRemaining / std::max(0.01f, pet.chargeTotal);
    const Color fire{255, 120, 40, 255};
    // Area that will erupt: filling disc, solid edge, and a ring closing in on the pet.
    DrawCircleV(pet.position, radius, gfx::WithAlpha(fire, 0.08f + 0.14f * progress));
    DrawRing(pet.position, radius - 4.0f, radius, 0.0f, 360.0f, 96, gfx::WithAlpha(fire, 0.55f + 0.35f * progress));
    const float inner = radius * (1.0f - 0.8f * progress);
    DrawRing(pet.position, std::max(0.0f, inner - 3.0f), inner, 0.0f, 360.0f, 96,
             gfx::WithAlpha(Color{255, 220, 140, 255}, 0.7f * (0.6f + 0.4f * std::sin(time * 30.0f))));
}

}  // namespace elymon
