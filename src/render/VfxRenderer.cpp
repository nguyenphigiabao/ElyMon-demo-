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
            if (p.sprite == VfxSprite::EarthPillar) {
                // Cracks appear first, followed by each row of anchored rising rocks.
                const float age = p.maxLife - p.life;
                const float delay = (p.popIn - 0.15f) * 1.5f;
                size *= std::max(0.0f, PopIn(std::clamp((age - delay) / 0.18f, 0.0f, 1.0f)));
            } else if (p.popIn > 0.0f && t < p.popIn) size *= std::max(0.0f, PopIn(t / p.popIn));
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
            if (sprite == VfxSprite::WaterWave) rotation += kPi * 0.5f;
            DrawTexturePro(tex, src, {p.position.x, p.position.y, w, h}, {w * 0.5f, h * (p.sprite == VfxSprite::EarthPillar ? 0.88f : 0.5f)}, rotation * kRadToDeg, c);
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
    const bool ultimate = p.look == ProjectileLook::InfernoOrb;
    const bool big = p.look == ProjectileLook::Fireball || ultimate;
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
    if (ultimate) {
        // A revolving corona around the compressed core distinguishes the R orb.
        for (int i = 0; i < 3; ++i) {
            const float a = p.age * 200.0f + static_cast<float>(i) * 120.0f;
            DrawRing(p.position, r * 1.13f, r * 1.23f, a, a + 70.0f, 12,
                     Color{255, 201, 83, 220});
        }
    }
}

void WorldRenderer::DrawFireZone(const GroundZone& z, float fade, float time) {
    // Hot ground under the flames (flames themselves are particles, VfxLibrary).
    const float pulse = 0.9f + 0.1f * std::sin(time * 6.0f + z.position.x * 0.01f);
    BeginBlendMode(BLEND_ADDITIVE);
    if (z.visual == 2 || z.visual == 4) {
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

// =============================================================================================
// Poison (Cobra, D4)
// =============================================================================================
namespace {
constexpr Color kLime{166, 224, 74, 255};
constexpr Color kLimeLight{200, 240, 112, 255};
constexpr Color kVioletC{122, 63, 192, 255};
constexpr Color kVioletDarkC{78, 36, 136, 255};
constexpr Color kMistTint{158, 112, 206, 255};
}  // namespace

void WorldRenderer::DrawVenomProjectile(const Projectile& p, float time) {
    if (!vfxAtlas_.Ready()) return;
    const Texture2D& tex = vfxAtlas_.Texture();
    const bool big = p.look == ProjectileLook::PoisonOrb;
    const float r = p.radius;
    const float angle = std::atan2(p.velocity.y, p.velocity.x);
    const float deg = angle * kRadToDeg;
    auto sprite = [&](VfxSprite s, Vector2 at, float w, float h, float rotDeg, Color tint, Vector2 origin) {
        DrawTexturePro(tex, vfxAtlas_.Source(s), {at.x, at.y, w, h}, {w * origin.x, h * origin.y}, rotDeg, tint);
    };

    // 1. Thin lime glow underneath (subtle).
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * (big ? 3.0f : 2.4f), 0.0f, gfx::WithAlpha(kLime, big ? 0.24f : 0.18f));
    EndBlendMode();

    // 2. Venom trail: shrinking globs along the recent path (a stream that thins out).
    const int count = big ? p.trailCount : std::min(p.trailCount, 6);
    for (int i = count - 1; i >= 0; --i) {
        const float t = static_cast<float>(i + 1) / static_cast<float>(big ? p.trail.size() : 6);
        const float h = r * (big ? 1.5f : 1.3f) * (1.0f - 0.75f * t);
        sprite(VfxSprite::VenomBlob, p.trail[static_cast<std::size_t>(i)], h * 2.0f, h, deg, gfx::WithAlpha(WHITE, 0.9f * (1.0f - t)),
               {0.6f, 0.5f});
    }

    // 3. The body: wobbling liquid (squash and stretch).
    const float wob = std::sin(time * (big ? 14.0f : 22.0f) + p.position.x * 0.03f);
    if (!big) {
        const float h = r * 2.2f;
        sprite(VfxSprite::VenomBlob, p.position, h * 2.0f * (1.0f + 0.12f * wob), h * (1.0f - 0.1f * wob), deg, WHITE, {0.66f, 0.5f});
        return;
    }
    // Poison Orb: a hanging drip behind, the sloshing orb, violet bubbles rising inside.
    const float drip = 0.8f + 0.25f * std::sin(time * 9.0f);
    sprite(VfxSprite::VenomBlob, Add(p.position, Scale(FromAngle(angle + kPi), r * 0.55f)), r * 2.4f * drip, r * 1.1f, deg + 180.0f, WHITE,
           {0.85f, 0.5f});
    const float size = r * 2.6f;
    sprite(VfxSprite::Bubble2, p.position, size * (1.0f + 0.07f * wob), size * (1.0f - 0.07f * wob), deg * 0.15f + 8.0f * wob, WHITE,
           {0.5f, 0.52f});
    for (int i = 0; i < 3; ++i) {
        const float t = std::fmod(time * 1.3f + static_cast<float>(i) * 0.37f, 1.0f);
        const Vector2 b{p.position.x + std::sin(static_cast<float>(i) * 2.1f + time * 3.0f) * r * 0.35f,
                        p.position.y + r * 0.45f - t * r * 0.8f};
        const float br = r * (0.12f + 0.08f * t);
        DrawCircleV(b, br + 1.2f, gfx::WithAlpha(kVioletDarkC, 1.0f - t));
        DrawCircleV(b, br, gfx::WithAlpha(Color{167, 116, 224, 255}, 1.0f - t));
    }
}

void WorldRenderer::DrawPoisonZone(const GroundZone& z, float fade, float time) {
    if (!vfxAtlas_.Ready()) return;
    const float grow = PopIn(std::min(1.0f, z.age / 0.3f));
    const float scale = grow * (0.85f + 0.15f * fade);
    // Faint venom light under the pool.
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, z.position, z.radius * 2.4f * scale, 0.0f, gfx::WithAlpha(kLime, 0.16f * fade));
    EndBlendMode();
    // The pool surface: puddle sprite whose body reaches the real radius, breathing like a liquid.
    const float h = z.radius * 2.0f / 0.9f * scale;
    const float w = h * (1.0f + 0.025f * std::sin(time * 2.1f + z.position.x));
    const float hh = h * (1.0f + 0.025f * std::sin(time * 2.6f + 1.0f + z.position.y));
    const float rot = std::fmod(z.position.x * 0.37f + z.position.y * 0.11f, 360.0f);
    DrawTexturePro(vfxAtlas_.Texture(), vfxAtlas_.Source(VfxSprite::Puddle), {z.position.x, z.position.y, w, hh},
                   {w * 0.5f, hh * 0.5f}, rot, gfx::WithAlpha(WHITE, 0.9f * std::min(1.0f, fade * 1.2f)));
    // Slow ripples rolling out to the edge.
    for (int i = 0; i < 2; ++i) {
        const float k = std::fmod(time * 0.6f + static_cast<float>(i) * 0.5f, 1.0f);
        const float rr = z.radius * (0.2f + 0.7f * k) * scale;
        DrawRing(z.position, std::max(0.0f, rr - 2.5f), rr, 0.0f, 360.0f, 64, gfx::WithAlpha(kLimeLight, 0.45f * (1.0f - k) * fade));
    }
}

void WorldRenderer::DrawPoisoned(Vector2 p, float radius, float time, int stacks) {
    // Toxic bubbles rising from the target (more with stacks), each swelling then popping.
    const int n = std::clamp(1 + stacks, 2, 4);
    if (stacks >= 3) {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawVfxSprite(VfxSprite::SoftGlow, {p.x, p.y + radius * 0.3f}, radius * 2.4f, 0.0f, gfx::WithAlpha(kLime, 0.22f));
        EndBlendMode();
    }
    for (int i = 0; i < n; ++i) {
        const float t = std::fmod(time * 0.9f + static_cast<float>(i) / static_cast<float>(n), 1.0f);
        const Vector2 at{p.x + std::sin(static_cast<float>(i) * 2.3f + 0.7f) * radius * 0.55f, p.y + radius * 0.25f - t * radius};
        const VfxSprite s = t < 0.55f ? VfxSprite::Bubble1 : (t < 0.85f ? VfxSprite::Bubble2 : VfxSprite::BubblePop);
        const float h = radius * (0.34f + 0.18f * t);
        DrawVfxSprite(s, at, h, 0.0f, gfx::WithAlpha(WHITE, t > 0.85f ? (1.0f - t) / 0.15f : 1.0f));
    }
    // A venom drip hanging under the target.
    const float drip = 0.7f + 0.3f * std::sin(time * 3.0f + p.x * 0.01f);
    DrawVfxSprite(VfxSprite::VenomBlob, {p.x + radius * 0.3f, p.y + radius * 0.7f}, radius * 0.3f * drip, 90.0f, WHITE, {0.3f, 0.5f});
}

void WorldRenderer::DrawCursed(Vector2 p, float radius, float time) {
    if (!vfxAtlas_.Ready()) return;
    // Violet mist wrapping around the cursed target.
    for (int i = 0; i < 3; ++i) {
        const float a = time * 1.6f + static_cast<float>(i) * 2.094f;
        const Vector2 at{p.x + std::cos(a) * radius * 0.9f, p.y + std::sin(a) * radius * 0.55f};
        DrawVfxSprite(VfxSprite::Mist, at, radius * 0.9f, a * kRadToDeg, gfx::WithAlpha(kMistTint, 0.35f));
    }
    // The cobra's slit eye watching over it, blinking now and then.
    const Vector2 eye{p.x, p.y - radius * 0.25f};  // on the body: the health bar sits above
    const float cycle = std::fmod(time + p.x * 0.003f, 2.4f);
    const float open = cycle < 0.16f ? std::fabs(cycle - 0.08f) / 0.08f : 1.0f;
    BeginBlendMode(BLEND_ADDITIVE);
    DrawVfxSprite(VfxSprite::SoftGlow, eye, radius * 1.4f, 0.0f, gfx::WithAlpha(kVioletC, 0.3f));
    EndBlendMode();
    const float h = radius * 0.5f * std::max(0.1f, open);
    const float w = radius;
    DrawTexturePro(vfxAtlas_.Texture(), vfxAtlas_.Source(VfxSprite::CurseEye), {eye.x, eye.y, w, h}, {w * 0.5f, h * 0.5f}, 0.0f,
                   gfx::WithAlpha(WHITE, 0.85f));
}

void WorldRenderer::DrawPetrified(Vector2 p, float radius, float time, float duration, float remaining) {
    if (!vfxAtlas_.Ready()) return;
    const float age = duration - remaining;
    const float in = std::min(1.0f, age / 0.22f);
    // The stone shakes harder and harder before it breaks (break burst = gameplay event).
    const float end = remaining < 0.35f ? 1.0f - remaining / 0.35f : 0.0f;
    const Vector2 at{p.x + std::sin(time * 70.0f) * 2.4f * end, p.y + std::cos(time * 53.0f) * 1.6f * end};
    // Crystals sprouting along the top of the stone (behind the shell), staggered pop-in.
    const float crystalAngles[4] = {-150.0f, -112.0f, -64.0f, -28.0f};
    for (int i = 0; i < 4; ++i) {
        const float ci = std::clamp((age - 0.1f - 0.06f * static_cast<float>(i)) / 0.16f, 0.0f, 1.0f);
        if (ci <= 0.0f) continue;
        const float a = crystalAngles[i] * kDegToRad;
        const Vector2 base{at.x + std::cos(a) * radius * 0.92f, at.y + std::sin(a) * radius * 0.92f};
        const float h = radius * (i % 2 == 0 ? 0.85f : 0.65f) * PopIn(ci);
        DrawVfxSprite(VfxSprite::Crystal, base, h, crystalAngles[i] + 90.0f, WHITE, {0.5f, 0.85f});
    }
    // Stone shell: grows over the target (easeOutBack), unrotated (top-left light like the rocks).
    const float scale = 0.55f + 0.45f * PopIn(in);
    const float size = radius * 2.5f * scale;
    DrawVfxSprite(VfxSprite::PetrifyShell, at, size, 0.0f, gfx::WithAlpha(WHITE, std::min(1.0f, in * 3.0f)));
    // Cracks glowing with venom in the last half second.
    const float crack = std::clamp(1.0f - remaining / 0.5f, 0.0f, 1.0f);
    if (crack > 0.0f) DrawVfxSprite(VfxSprite::PetrifyCracks, at, size, 0.0f, gfx::WithAlpha(WHITE, crack));
    // Short venom flash while the stone forms.
    if (in < 1.0f) {
        BeginBlendMode(BLEND_ADDITIVE);
        DrawVfxSprite(VfxSprite::SoftGlow, at, radius * 3.0f, 0.0f, gfx::WithAlpha(kLime, 0.5f * (1.0f - in)));
        EndBlendMode();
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
    if (s->id == "tidal_surge") {
        const Vector2 side{-pet.chargeDirection.y, pet.chargeDirection.x};
        const Vector2 end = Add(pet.position, Scale(pet.chargeDirection, s->Get("range", r)));
        for (float sign : {-1.0f, 1.0f})
            DrawLineEx(Add(pet.position, Scale(side, s->Get("projectileRadius", r, 120) * sign)), Add(end, Scale(side, s->Get("projectileRadius", r, 120) * sign)), 2, Color{153,245,255,120});
        DrawVfxSprite(VfxSprite::WaterSplash, pet.position, 40 + 65 * progress, 0, WHITE);
        return;
    }
    if (s->id == "earthen_rupture") {
        const float range = s->Get("range", r);
        const float angle = std::atan2(pet.chargeDirection.y, pet.chargeDirection.x) * kRadToDeg;
        DrawCircleSector(pet.position, range, angle - s->Get("angle", r) * .5f, angle + s->Get("angle", r) * .5f, 32, Color{174,118,65,35});
        DrawRing(pet.position, range - 2, range, angle - s->Get("angle", r) * .5f, angle + s->Get("angle", r) * .5f, 32, Color{239,196,129,160});
        for (int i = -2; i <= 2; ++i) {
            const Vector2 at = Add(pet.position, Scale(FromAngle((angle + i * 14) * kDegToRad), range * 0.55f));
            DrawVfxSprite(VfxSprite::EarthCracks, at, range * 0.45f * progress, angle, WHITE);
        }
        return;
    }
    if (s->id == "thunderstorm") {
        GroundZone zone; zone.position = pet.chargeAim; zone.radius = radius;
        DrawStormZone(zone, 0.4f + 0.6f * progress, time);
        return;
    }
    if (s->id == "glacial_bloom") {
        const Vector2 at = pet.position;
        DrawVfxSprite(VfxSprite::IceFrost, at, radius * 2.0f, 0.0f, gfx::WithAlpha(WHITE, 0.4f + 0.6f * progress));
        DrawVfxSprite(VfxSprite::IceSnow, at, radius * (0.7f - 0.3f * progress), 0.0f, gfx::WithAlpha(WHITE, 0.7f));
        DrawRing(at, radius - 2.0f, radius, 0.0f, 360.0f, 96, gfx::WithAlpha(Color{182, 246, 255, 255}, 0.7f));
        return;
    }
    if (s->id == "inferno") {
        const Vector2 dir = pet.chargeDirection;
        const Vector2 mouth = Add(pet.position, Scale(dir, pet.Radius()));
        const Vector2 side{-dir.y, dir.x};
        const float width = s->Get("projectileRadius", r, 28.0f);
        const Vector2 end = Add(pet.position, Scale(dir, s->Get("range", r, 620.0f)));
        for (float sign : {-1.0f, 1.0f}) {
            DrawLineEx(Add(mouth, Scale(side, width * sign)), Add(end, Scale(side, width * sign)), 1.5f,
                       gfx::WithAlpha(Color{255, 171, 67, 255}, 0.22f));
        }
        Projectile orb;
        orb.look = ProjectileLook::InfernoOrb; orb.position = mouth;
        orb.velocity = dir; orb.radius = width * (0.2f + 0.8f * progress);
        DrawFireProjectile(orb, time);
        return;
    }
    if (s->targeting == SkillTargeting::Cone) {
        // Fan that will be sprayed (aim locked at the start): filling violet, lime edges, and an
        // arc sweeping in from the far edge as the venom is drawn to the mouth.
        const float range = s->Get("range", r, 300.0f);
        const float spread = s->Get("angle", r, 60.0f) * kDegToRad;
        Vector2 dir = Sub(pet.chargeAim, pet.position);
        const float a = LengthSq(dir) < 1.0f ? pet.facing : std::atan2(dir.y, dir.x);
        const float a0 = (a - spread * 0.5f) * kRadToDeg;
        const float a1 = (a + spread * 0.5f) * kRadToDeg;
        DrawCircleSector(pet.position, range, a0, a1, 40, gfx::WithAlpha(kVioletC, 0.1f + 0.16f * progress));
        DrawRing(pet.position, range - 4.0f, range, a0, a1, 40, gfx::WithAlpha(kLime, 0.6f + 0.35f * progress));
        DrawLineEx(pet.position, Add(pet.position, Scale(FromAngle(a - spread * 0.5f), range)), 3.0f, gfx::WithAlpha(kLime, 0.7f));
        DrawLineEx(pet.position, Add(pet.position, Scale(FromAngle(a + spread * 0.5f), range)), 3.0f, gfx::WithAlpha(kLime, 0.7f));
        const float inner = range * (1.0f - 0.8f * progress);
        DrawRing(pet.position, std::max(0.0f, inner - 3.0f), inner, a0, a1, 40,
                 gfx::WithAlpha(kLimeLight, 0.7f * (0.6f + 0.4f * std::sin(time * 30.0f))));
        return;
    }
    const Color fire{255, 120, 40, 255};
    // Area that will erupt: filling disc, solid edge, and a ring closing in on the pet.
    DrawCircleV(pet.position, radius, gfx::WithAlpha(fire, 0.08f + 0.14f * progress));
    DrawRing(pet.position, radius - 4.0f, radius, 0.0f, 360.0f, 96, gfx::WithAlpha(fire, 0.55f + 0.35f * progress));
    const float inner = radius * (1.0f - 0.8f * progress);
    DrawRing(pet.position, std::max(0.0f, inner - 3.0f), inner, 0.0f, 360.0f, 96,
             gfx::WithAlpha(Color{255, 220, 140, 255}, 0.7f * (0.6f + 0.4f * std::sin(time * 30.0f))));
}

}  // namespace elymon
