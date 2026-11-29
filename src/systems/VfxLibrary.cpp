#include "systems/VfxLibrary.h"
#include "systems/ElementVfx.h"

#include <algorithm>
#include <cmath>

#include "systems/EffectsSystem.h"

namespace elymon::vfx {

namespace {
constexpr float kPiF = 3.14159265f;
constexpr float kUp = -kPiF * 0.5f;  // screen up
// Sound priorities (SoundPriority values).
constexpr int kBasic = 1, kStatus = 2, kImpact = 3, kSkill = 4, kUltimate = 5;

Vector2 Offset(Vector2 p, float angle, float dist) { return {p.x + std::cos(angle) * dist, p.y + std::sin(angle) * dist}; }

// --- Fire building blocks -----------------------------------------------------------------
// Flame tongue: full-colour flipbook sprite, rises and shrinks, fades through smoky dim.
VfxSpec Flame(float sizeMin, float sizeMax, float lifeMin, float lifeMax) {
    VfxSpec s;
    s.sprite = VfxSprite::Flame1;
    s.frames = 3;
    s.frameRate = 16.0f;
    s.color0 = Color{255, 255, 255, 255};
    s.color1 = Color{255, 246, 236, 255};
    s.color2 = Color{170, 120, 110, 255};
    s.alpha0 = 1.0f;
    s.alpha1 = 0.95f;
    s.alpha2 = 0.0f;
    s.sizeMin = sizeMin;
    s.sizeMax = sizeMax;
    s.sizeEnd = 0.45f;
    s.popIn = 0.15f;
    s.lifeMin = lifeMin;
    s.lifeMax = lifeMax;
    s.gravity = -140.0f;
    s.drag = 2.5f;
    s.alignToVelocity = true;
    s.randomAngle = false;
    return s;
}

// Ember: tiny additive streak that floats up and cools from white-gold to red.
VfxSpec Ember() {
    VfxSpec s;
    s.sprite = VfxSprite::Spark;
    s.blend = VfxBlend::Additive;
    s.color0 = Color{255, 244, 190, 255};
    s.color1 = Color{255, 160, 60, 255};
    s.color2 = Color{210, 60, 30, 255};
    s.alpha2 = 0.0f;
    s.sizeMin = 1.6f;
    s.sizeMax = 2.6f;
    s.sizeEnd = 0.6f;
    s.speedMin = 60.0f;
    s.speedMax = 180.0f;
    s.lifeMin = 0.5f;
    s.lifeMax = 1.0f;
    s.gravity = -90.0f;
    s.drag = 1.6f;
    s.stretch = 0.008f;
    s.alignToVelocity = true;
    return s;
}

VfxSpec Glow(Color color, float size, float life, float alpha, VfxLayer layer = VfxLayer::Over) {
    VfxSpec s;
    s.sprite = VfxSprite::SoftGlow;
    s.blend = VfxBlend::Additive;
    s.layer = layer;
    s.color0 = s.color1 = color;
    s.color2 = color;
    s.alpha0 = alpha;
    s.alpha1 = alpha * 0.6f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 1.3f;
    s.speedMin = s.speedMax = 0.0f;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    return s;
}

// Warm dark smoke (fire palette "smoke" #5A3A34), alpha only, no outline.
VfxSpec FireSmoke(float sizeMin, float sizeMax) {
    VfxSpec s;
    s.sprite = VfxSprite::Smoke;
    s.color0 = Color{120, 92, 84, 255};
    s.color1 = Color{96, 74, 68, 255};
    s.color2 = Color{80, 64, 60, 255};
    s.alpha0 = 0.0f;
    s.alpha1 = 0.55f;
    s.alpha2 = 0.0f;
    s.sizeMin = sizeMin;
    s.sizeMax = sizeMax;
    s.sizeEnd = 1.9f;
    s.speedMin = 20.0f;
    s.speedMax = 60.0f;
    s.gravity = -30.0f;
    s.drag = 1.5f;
    s.spinMin = 0.2f;
    s.spinMax = 0.7f;
    s.lifeMin = 0.9f;
    s.lifeMax = 1.5f;
    return s;
}

VfxSpec Burst(float size, float life) {
    VfxSpec s;
    s.sprite = VfxSprite::FireBurst;
    s.color0 = s.color1 = Color{255, 255, 255, 255};
    s.color2 = Color{200, 130, 110, 255};
    s.alpha0 = 1.0f;
    s.alpha1 = 0.9f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 1.45f;
    s.popIn = 0.3f;
    s.speedMin = s.speedMax = 0.0f;
    s.spinMin = 0.6f;
    s.spinMax = 1.4f;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    return s;
}

void Scorch(EffectsSystem& fx, Vector2 at, float size, float life, float rotation) {
    VfxDecal d;
    d.sprite = VfxSprite::Scorch;
    d.position = at;
    d.size = size;
    d.rotation = rotation;
    d.color = Color{255, 255, 255, 255};
    d.alpha = 0.9f;
    d.life = d.maxLife = life;
    fx.Decal(d);
}

void Wave(EffectsSystem& fx, Vector2 at, float r0, float r1, float thickness, Color color, float alpha, float life,
          VfxBlend blend = VfxBlend::Additive) {
    VfxShockwave w;
    w.position = at;
    w.radiusStart = r0;
    w.radiusEnd = r1;
    w.thickness = thickness;
    w.color = color;
    w.alpha = alpha;
    w.blend = blend;
    w.life = w.maxLife = life;
    fx.Shockwave(w);
}
}  // namespace

// ============================================================================================
// Fire / Red Fox
// ============================================================================================
void FlameShotCast(EffectsSystem& fx, Vector2 at, float direction) {
    VfxSpec puff = Flame(6.0f, 9.0f, 0.16f, 0.24f);
    puff.speedMin = 60.0f;
    puff.speedMax = 140.0f;
    puff.spread = 1.0f;
    puff.gravity = -60.0f;
    fx.Emit(puff, at, 3, direction);
    fx.Emit(Glow(Color{255, 170, 70, 255}, 14.0f, 0.14f, 0.7f), at, 1);
    fx.Sound("fire/flame_shot_cast", at, kBasic, 0.4f, 0.06f);
}

void FlameShotHit(EffectsSystem& fx, Vector2 at) {
    fx.Emit(Burst(13.0f, 0.24f), at, 1);
    VfxSpec lick = Flame(6.0f, 10.0f, 0.22f, 0.35f);
    lick.speedMin = 40.0f;
    lick.speedMax = 120.0f;
    fx.Emit(lick, at, 4, kUp);
    VfxSpec e = Ember();
    e.speedMin = 60.0f;
    e.speedMax = 160.0f;
    fx.Emit(e, at, 5);
    fx.Emit(Glow(Color{255, 160, 70, 255}, 20.0f, 0.18f, 0.6f), at, 1);
    fx.Sound("fire/flame_shot_hit", at, kBasic, 0.45f, 0.05f);
}

void FireTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float radius, bool big, float dt, float& accumulator) {
    // Accumulator counts "emission steps" so every layer keeps its own rate.
    const float back = std::atan2(-velocity.y, -velocity.x);
    float steps = 0.0f;
    accumulator += dt * (big ? 70.0f : 40.0f);
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        steps += 1.0f;
    }
    if (steps <= 0.0f) return;
    VfxSpec tongue = Flame(radius * 0.55f, radius * 0.85f, big ? 0.22f : 0.16f, big ? 0.34f : 0.24f);
    tongue.speedMin = 30.0f;
    tongue.speedMax = 90.0f;
    tongue.spread = 1.1f;
    tongue.gravity = -60.0f;
    tongue.spawnRadius = radius * 0.4f;
    fx.Emit(tongue, at, static_cast<int>(steps), back);
    if (fx.Extras() || big) {
        VfxSpec e = Ember();
        e.spread = 1.6f;
        e.speedMin = 40.0f;
        e.speedMax = 120.0f;
        e.lifeMin = 0.35f;
        e.lifeMax = 0.7f;
        fx.Emit(e, at, big ? 1 : 0 + (static_cast<int>(steps) % 2), back);
    }
    if (big && fx.Extras() && static_cast<int>(at.x * 7.0f + at.y) % 5 == 0) {
        VfxSpec smoke = FireSmoke(radius * 0.6f, radius * 0.9f);
        smoke.lifeMin = 0.5f;
        smoke.lifeMax = 0.8f;
        fx.Emit(smoke, at, 1, back);
    }
}

void FireballCast(EffectsSystem& fx, Vector2 at, float direction) {
    fx.Emit(Burst(18.0f, 0.22f), at, 1);
    VfxSpec flare = Flame(9.0f, 14.0f, 0.2f, 0.3f);
    flare.speedMin = 120.0f;
    flare.speedMax = 240.0f;
    flare.spread = 1.3f;
    flare.gravity = -40.0f;
    fx.Emit(flare, at, 5, direction);
    VfxSpec e = Ember();
    e.spread = 1.4f;
    e.speedMin = 120.0f;
    e.speedMax = 260.0f;
    fx.Emit(e, at, 6, direction);
    fx.Sound("fire/fireball_cast", at, kSkill, 0.8f);
}

void FireballExplode(EffectsSystem& fx, Vector2 at, float radius) {
    // Peak: 60-120 ms flash, then the burst blooms (easeOutBack) and a ring races to the edge.
    fx.Emit(Glow(Color{255, 236, 190, 255}, radius * 1.4f, 0.12f, 0.95f, VfxLayer::Top), at, 1);
    fx.Emit(Burst(radius * 0.85f, 0.45f), at, 1);
    Wave(fx, at, radius * 0.2f, radius * 1.15f, 12.0f, Color{255, 170, 80, 255}, 0.85f, 0.35f);
    VfxSpec tongue = Flame(10.0f, 16.0f, 0.35f, 0.6f);
    tongue.speedMin = radius * 2.0f;
    tongue.speedMax = radius * 4.2f;
    tongue.drag = 4.0f;
    tongue.gravity = -60.0f;
    tongue.essential = true;
    fx.Emit(tongue, at, 14);
    VfxSpec e = Ember();
    e.speedMin = radius * 2.0f;
    e.speedMax = radius * 6.0f;
    fx.Emit(e, at, 16);
    VfxSpec smoke = FireSmoke(16.0f, 26.0f);
    smoke.spawnRadius = radius * 0.5f;
    fx.Emit(smoke, at, 6);
    Scorch(fx, at, radius * 0.95f, 1.6f, at.x * 0.37f);
    fx.Shake(0.32f);
    fx.Sound("fire/fireball_explode", at, kImpact, 0.95f);
}

void FlameWave(EffectsSystem& fx, Vector2 origin, float angle, float spread, float range) {
    // Breath: tongues fly out with drag so they settle at the real cone range.
    VfxSpec breath = Flame(10.0f, 15.0f, 0.42f, 0.58f);
    breath.speedMin = range * 2.6f;
    breath.speedMax = range * 3.4f;
    breath.drag = 3.0f;
    breath.spread = spread * 0.95f;
    breath.gravity = -30.0f;
    breath.sizeEnd = 1.9f;
    breath.essential = true;
    fx.Emit(breath, origin, 30, angle);
    VfxSpec core = Flame(8.0f, 11.0f, 0.3f, 0.42f);
    core.speedMin = range * 2.2f;
    core.speedMax = range * 2.8f;
    core.drag = 3.4f;
    core.spread = spread * 0.45f;
    core.gravity = -20.0f;
    core.sizeEnd = 1.5f;
    fx.Emit(core, origin, 12, angle);
    // Warm light filling the cone.
    for (float k : {0.3f, 0.6f, 0.9f}) {
        fx.Emit(Glow(Color{255, 140, 50, 255}, range * 0.32f * (0.6f + k), 0.32f, 0.45f), Offset(origin, angle, range * k), 1);
    }
    VfxSpec e = Ember();
    e.spread = spread;
    e.speedMin = range * 1.2f;
    e.speedMax = range * 2.6f;
    e.drag = 2.4f;
    fx.Emit(e, origin, 18, angle);
    for (int i = 0; i < 5; ++i) {
        const float a = angle + (static_cast<float>(i) / 4.0f - 0.5f) * spread;
        VfxSpec smoke = FireSmoke(14.0f, 22.0f);
        smoke.alpha1 = 0.4f;
        fx.Emit(smoke, Offset(origin, a, range * 0.95f), 1, a);
    }
    fx.Sound("fire/flame_wave", origin, kSkill, 0.85f);
}

void BlazingDashStart(EffectsSystem& fx, Vector2 at, float direction) {
    fx.Emit(Burst(16.0f, 0.2f), at, 1);
    VfxSpec kick = Flame(9.0f, 14.0f, 0.25f, 0.35f);
    kick.speedMin = 80.0f;
    kick.speedMax = 180.0f;
    kick.spread = 1.6f;
    fx.Emit(kick, at, 6, direction + kPiF);
    fx.Sound("fire/blazing_dash", at, kSkill, 0.85f);
}

void BlazingDashStep(EffectsSystem& fx, Vector2 at, float direction, float dt, float& accumulator) {
    accumulator += dt * 80.0f;
    int n = 0;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        ++n;
    }
    if (n == 0) return;
    VfxSpec trail = Flame(10.0f, 16.0f, 0.3f, 0.45f);
    trail.speedMin = 20.0f;
    trail.speedMax = 70.0f;
    trail.spread = 1.2f;
    trail.gravity = -170.0f;
    trail.spawnRadius = 10.0f;
    trail.essential = true;
    fx.Emit(trail, at, n, direction + kPiF);
    fx.Emit(Glow(Color{255, 130, 50, 255}, 26.0f, 0.22f, 0.4f), at, (n + 1) / 2);
    VfxSpec e = Ember();
    fx.Emit(e, at, n / 2);
}

void BlazingDashEnd(EffectsSystem& fx, Vector2 at) {
    fx.Emit(Burst(20.0f, 0.28f), at, 1);
    VfxSpec e = Ember();
    e.speedMin = 100.0f;
    e.speedMax = 240.0f;
    fx.Emit(e, at, 10);
    Wave(fx, at, 10.0f, 60.0f, 8.0f, Color{255, 160, 70, 255}, 0.7f, 0.25f);
    fx.Shake(0.12f);
}

void FireTrailPatch(EffectsSystem& fx, Vector2 at, float radius, float dt, float& accumulator) {
    accumulator += dt * 9.0f;
    if (accumulator < 1.0f) return;
    accumulator -= 1.0f;
    VfxSpec lick = Flame(radius * 0.35f, radius * 0.55f, 0.35f, 0.55f);
    lick.speedMin = 10.0f;
    lick.speedMax = 40.0f;
    lick.spread = 0.8f;
    lick.gravity = -120.0f;
    lick.spawnRadius = radius * 0.6f;
    lick.layer = VfxLayer::Under;
    fx.Emit(lick, at, 1, kUp);
}

void BurnTick(EffectsSystem& fx, Vector2 at) {
    VfxSpec e = Ember();
    e.spawnRadius = 12.0f;
    e.speedMin = 30.0f;
    e.speedMax = 80.0f;
    e.direction = kUp;
    e.spread = 1.2f;
    fx.Emit(e, at, 2);
    fx.Sound("fire/burn_tick", at, kStatus, 0.22f, 0.3f);
}

void InfernoChargeStart(EffectsSystem& fx, Vector2 at) {
    fx.Emit(Glow(Color{255, 120, 40, 255}, 40.0f, 0.4f, 0.55f), at, 1);
    fx.Sound("fire/inferno_charge", at, kUltimate, 0.95f);
}

void InfernoCharge(EffectsSystem& fx, Vector2 at, float radius, float progress, float dt, float& accumulator) {
    // Fire is drawn in: embers race from the edge of the area to the fox, flames swirl tighter.
    accumulator += dt * 120.0f;
    int n = 0;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        ++n;
    }
    for (int i = 0; i < n; ++i) {
        const float a = fx.RandomUnit() * 2.0f * kPiF;
        const Vector2 from = Offset(at, a, radius * (0.75f + 0.25f * fx.RandomUnit()));
        VfxSpec in = Ember();
        in.gravity = 0.0f;
        in.drag = 0.0f;
        in.speedMin = in.speedMax = radius / 0.3f;
        in.spread = 0.05f;
        in.lifeMin = in.lifeMax = 0.26f;
        in.alpha0 = 0.3f;
        in.alpha1 = 1.0f;
        in.alpha2 = 0.6f;
        in.sizeMin = 2.4f;
        in.sizeMax = 3.2f;
        in.essential = true;
        fx.Emit(in, from, 1, a + kPiF);
    }
    if (n > 0) {
        VfxSpec swirl = Flame(10.0f + 10.0f * progress, 16.0f + 12.0f * progress, 0.2f, 0.3f);
        swirl.speedMin = 60.0f;
        swirl.speedMax = 120.0f;
        swirl.gravity = -200.0f;
        swirl.spawnRadius = 24.0f + 16.0f * progress;
        fx.Emit(swirl, at, std::max(1, n / 3), kUp);
        // Glow pulses a few times only (additive glows stack up quickly).
        if (fx.RandomUnit() < 0.18f) {
            fx.Emit(Glow(Color{255, 130, 50, 255}, 26.0f + 30.0f * progress, 0.12f, 0.18f + 0.14f * progress), at, 1);
        }
    }
}

void InfernoBurst(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    // Peak.
    fx.Emit(Glow(Color{255, 210, 150, 255}, radius * 0.8f, 0.14f, 0.7f, VfxLayer::Top), at, 1);
    fx.Emit(Burst(radius * 0.45f, 0.5f), at, 1);
    Wave(fx, at, 30.0f, radius * 1.02f, 22.0f, Color{255, 150, 60, 255}, 0.95f, 0.42f);
    Wave(fx, at, 20.0f, radius * 0.85f, 14.0f, Color{255, 230, 160, 255}, 0.8f, 0.3f);
    // A wall of flame erupts all along the real edge of the area.
    const int ring = 30;
    for (int i = 0; i < ring; ++i) {
        const float a = static_cast<float>(i) / static_cast<float>(ring) * 2.0f * kPiF;
        // Rising wall: every tongue points up (top-down view of flames standing on the ground).
        VfxSpec wall = Flame(16.0f, 24.0f, 0.5f, 0.75f);
        wall.speedMin = 70.0f;
        wall.speedMax = 150.0f;
        wall.spread = 0.5f;
        wall.gravity = -220.0f;
        wall.essential = true;
        fx.Emit(wall, Offset(at, a, radius * 0.93f), 1, kUp + 0.25f * std::cos(a));
    }
    // Flames everywhere inside, rising.
    VfxSpec inner = Flame(14.0f, 22.0f, 0.45f, 0.7f);
    inner.speedMin = 40.0f;
    inner.speedMax = 120.0f;
    inner.gravity = -200.0f;
    inner.spawnRadius = radius * 0.75f;
    fx.Emit(inner, at, 22, kUp);
    VfxSpec e = Ember();
    e.speedMin = radius * 1.5f;
    e.speedMax = radius * 3.0f;
    e.lifeMin = 0.6f;
    e.lifeMax = 1.2f;
    fx.Emit(e, at, 40);
    VfxSpec smoke = FireSmoke(22.0f, 34.0f);
    smoke.spawnRadius = radius * 0.9f;
    smoke.lifeMin = 1.2f;
    smoke.lifeMax = 1.9f;
    fx.Emit(smoke, at, 10);
    Scorch(fx, at, radius * 1.05f, duration + 1.0f, 0.0f);
    fx.Shake(0.6f);
    fx.Sound("fire/inferno_burst", at, kUltimate, 1.0f);
    fx.SoundLoop("fire/inferno_ground_loop", at, duration, kSkill, 0.5f);
}

void InfernoLaunch(EffectsSystem& fx, Vector2 at, float angle) {
    VfxSpec flame = Flame(16.0f, 24.0f, 0.18f, 0.3f);
    flame.speedMin = 100.0f; flame.speedMax = 200.0f;
    flame.spread = 0.55f; flame.essential = true;
    fx.Emit(flame, at, 10, angle);
    fx.Sound("fire/inferno_launch", at, kUltimate, 0.9f);
}

void InfernoImpact(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    InfernoBurst(fx, at, radius, duration);
}

void InfernoBurning(EffectsSystem& fx, Vector2 at, float radius, float fade, float dt, float& accumulator) {
    accumulator += dt * 46.0f * fade;
    int n = 0;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        ++n;
    }
    for (int i = 0; i < n; ++i) {
        // Ring edge flames (most of them) and a few inside.
        const bool edge = fx.RandomUnit() < 0.75f;
        const float a = fx.RandomUnit() * 2.0f * kPiF;
        const float d = edge ? radius * (0.88f + 0.08f * fx.RandomUnit()) : radius * (0.2f + 0.55f * fx.RandomUnit());
        VfxSpec f = Flame(edge ? 12.0f : 9.0f, edge ? 19.0f : 13.0f, 0.4f, 0.6f);
        f.speedMin = 20.0f;
        f.speedMax = 60.0f;
        f.spread = 0.5f;
        f.gravity = -160.0f;
        f.layer = VfxLayer::Under;
        f.alpha1 = 0.9f * fade;
        fx.Emit(f, Offset(at, a, d), 1, kUp);
    }
    if (n > 0 && fx.Extras()) {
        VfxSpec e = Ember();
        e.spawnRadius = radius * 0.9f;
        e.direction = kUp;
        e.spread = 1.0f;
        fx.Emit(e, at, 1);
    }
}

// ============================================================================================
// Poison / Cobra (D4)
// Liquid group: flat lime venom with a dark violet rim (reads on grass), violet bubbles and
// layered mist, a thin additive glow only. Solid group (Petrify stone): inked sprites.
// ============================================================================================
namespace {
constexpr Color kWhite{255, 255, 255, 255};
constexpr Color kVenom{166, 224, 74, 255};
constexpr Color kVenomLight{200, 240, 112, 255};
constexpr Color kViolet{122, 63, 192, 255};
constexpr Color kMistViolet0{178, 118, 238, 255};
constexpr Color kMistViolet1{118, 68, 182, 255};
constexpr Color kMistLime0{214, 248, 140, 255};
constexpr Color kMistLime1{156, 214, 92, 255};
constexpr Color kStone{200, 194, 182, 255};

// Venom drop: the glob sprite (violet rim keeps it readable on grass), aligned to its flight.
VfxSpec Drop(float sizeMin, float sizeMax, float lifeMin, float lifeMax) {
    VfxSpec s;
    s.sprite = VfxSprite::VenomBlob;
    s.color0 = s.color1 = kWhite;
    s.color2 = Color{214, 226, 204, 255};
    s.alpha0 = 1.0f;
    s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = sizeMin;
    s.sizeMax = sizeMax;
    s.sizeEnd = 0.55f;
    s.lifeMin = lifeMin;
    s.lifeMax = lifeMax;
    s.drag = 4.0f;
    s.alignToVelocity = true;
    s.randomAngle = false;
    s.stretch = 0.0015f;
    return s;
}

// Flowing venom ribbon (3-frame flipbook), aligned to its flight.
VfxSpec Stream(float sizeMin, float sizeMax, float lifeMin, float lifeMax) {
    VfxSpec s;
    s.sprite = VfxSprite::Stream1;
    s.frames = 3;
    s.frameRate = 14.0f;
    s.color0 = s.color1 = kWhite;
    s.color2 = Color{204, 216, 196, 255};
    s.alpha0 = 1.0f;
    s.alpha1 = 0.95f;
    s.alpha2 = 0.0f;
    s.sizeMin = sizeMin;
    s.sizeMax = sizeMax;
    s.sizeEnd = 1.3f;
    s.popIn = 0.12f;
    s.lifeMin = lifeMin;
    s.lifeMax = lifeMax;
    s.drag = 3.0f;
    s.alignToVelocity = true;
    s.randomAngle = false;
    return s;
}

// Venom splat (impact peak): lopsided, grows in (easeOutBack), random orientation.
VfxSpec Splat(float size, float life) {
    VfxSpec s;
    s.sprite = VfxSprite::Splash;
    s.color0 = s.color1 = kWhite;
    s.color2 = Color{214, 222, 204, 255};
    s.alpha0 = 1.0f;
    s.alpha1 = 0.95f;
    s.alpha2 = 0.0f;
    s.sizeMin = s.sizeMax = size;
    s.sizeEnd = 1.25f;
    s.popIn = 0.28f;
    s.speedMin = s.speedMax = 0.0f;
    s.spinMin = 0.2f;
    s.spinMax = 0.6f;
    s.lifeMin = s.lifeMax = life;
    s.essential = true;
    return s;
}

// Toxic bubble: small -> swollen -> pop, played once over its life, drifting up a little.
VfxSpec Bubble(float sizeMin, float sizeMax, float life) {
    VfxSpec s;
    s.sprite = VfxSprite::Bubble1;
    s.frames = 3;
    s.playOnce = true;
    s.color0 = s.color1 = s.color2 = kWhite;
    s.alpha0 = 0.9f;
    s.alpha1 = 1.0f;
    s.alpha2 = 0.8f;
    s.sizeMin = sizeMin;
    s.sizeMax = sizeMax;
    s.popIn = 0.15f;
    s.speedMin = 4.0f;
    s.speedMax = 14.0f;
    s.direction = kUp;
    s.spread = 0.8f;
    s.gravity = -12.0f;
    s.drag = 1.0f;
    s.lifeMin = life * 0.85f;
    s.lifeMax = life * 1.15f;
    s.randomAngle = false;
    return s;
}

// Toxic mist wisp (alpha, no outline), slowly spreading and turning.
VfxSpec Mist(Color c0, Color c1, float sizeMin, float sizeMax, float lifeMin, float lifeMax, float alpha, VfxLayer layer) {
    VfxSpec s;
    s.sprite = VfxSprite::Mist;
    s.layer = layer;
    s.color0 = s.color1 = c0;
    s.color2 = c1;
    s.alpha0 = 0.0f;
    s.alpha1 = alpha;
    s.alpha2 = 0.0f;
    s.sizeMin = sizeMin;
    s.sizeMax = sizeMax;
    s.sizeEnd = 1.7f;
    s.speedMin = 15.0f;
    s.speedMax = 45.0f;
    s.drag = 1.4f;
    s.gravity = -8.0f;
    s.spinMin = 0.1f;
    s.spinMax = 0.35f;
    s.lifeMin = lifeMin;
    s.lifeMax = lifeMax;
    return s;
}
VfxSpec VioletMist(float sizeMin, float sizeMax, float lifeMin, float lifeMax, float alpha, VfxLayer layer = VfxLayer::Over) {
    return Mist(kMistViolet0, kMistViolet1, sizeMin, sizeMax, lifeMin, lifeMax, alpha, layer);
}
VfxSpec LimeMist(float sizeMin, float sizeMax, float lifeMin, float lifeMax, float alpha, VfxLayer layer = VfxLayer::Under) {
    return Mist(kMistLime0, kMistLime1, sizeMin, sizeMax, lifeMin, lifeMax, alpha, layer);
}

void VenomPuddle(EffectsSystem& fx, Vector2 at, float size, float life, float rotation) {
    // Small marks are splats (a small round puddle reads as a dot), big ones are puddles.
    VfxDecal d;
    d.sprite = size < 32.0f ? VfxSprite::Splash : VfxSprite::Puddle;
    d.position = at;
    d.size = size;
    d.rotation = rotation;
    d.color = kWhite;
    d.alpha = size < 32.0f ? 0.6f : 0.75f;
    d.life = d.maxLife = life;
    fx.Decal(d);
}

// Stone pieces (Petrify): inked rock chips and crystal shards.
VfxSpec StoneDust(float sizeMin, float sizeMax) {
    VfxSpec s;
    s.sprite = VfxSprite::Dust;
    s.color0 = s.color1 = kStone;
    s.color2 = Color{168, 162, 152, 255};
    s.alpha0 = 0.7f;
    s.alpha1 = 0.5f;
    s.alpha2 = 0.0f;
    s.sizeMin = sizeMin;
    s.sizeMax = sizeMax;
    s.sizeEnd = 1.8f;
    s.speedMin = 30.0f;
    s.speedMax = 80.0f;
    s.drag = 2.0f;
    s.spinMin = 0.2f;
    s.spinMax = 0.6f;
    s.lifeMin = 0.5f;
    s.lifeMax = 0.8f;
    return s;
}

VfxSpec CrystalShard(float sizeMin, float sizeMax) {
    VfxSpec s;
    s.sprite = VfxSprite::Crystal;
    s.color0 = s.color1 = s.color2 = kWhite;
    s.alpha0 = 1.0f;
    s.alpha1 = 1.0f;
    s.alpha2 = 0.0f;
    s.sizeMin = sizeMin;
    s.sizeMax = sizeMax;
    s.sizeEnd = 0.6f;
    s.popIn = 0.2f;
    s.speedMin = 60.0f;
    s.speedMax = 140.0f;
    s.drag = 4.0f;
    s.spinMin = 1.0f;
    s.spinMax = 3.0f;
    s.lifeMin = 0.4f;
    s.lifeMax = 0.6f;
    s.essential = true;
    return s;
}

void PoisonFizzle(EffectsSystem& fx, Vector2 at) {
    fx.Emit(VioletMist(10.0f, 15.0f, 0.5f, 0.8f, 0.45f), at, 4);
    VfxSpec d = Drop(2.4f, 3.4f, 0.2f, 0.32f);
    d.speedMin = 40.0f;
    d.speedMax = 110.0f;
    d.gravity = 160.0f;
    fx.Emit(d, at, 3);
    fx.Sound("poison/fizzle", at, kSkill, 0.6f);
}
}  // namespace

void VenomShotCast(EffectsSystem& fx, Vector2 at, float direction) {
    VfxSpec spit = Drop(3.0f, 4.5f, 0.16f, 0.24f);
    spit.speedMin = 90.0f;
    spit.speedMax = 170.0f;
    spit.spread = 0.9f;
    fx.Emit(spit, at, 3, direction);
    fx.Emit(Splat(7.0f, 0.14f), at, 1);
    fx.Emit(Glow(kVenom, 12.0f, 0.14f, 0.3f), at, 1);
    fx.Sound("poison/venom_shot_cast", at, kBasic, 0.4f, 0.06f);
}

void VenomShotHit(EffectsSystem& fx, Vector2 at) {
    fx.Emit(Splat(13.0f, 0.26f), at, 1);
    VfxSpec d = Drop(2.4f, 3.8f, 0.22f, 0.38f);
    d.speedMin = 90.0f;
    d.speedMax = 210.0f;
    d.drag = 5.0f;
    d.gravity = 160.0f;
    fx.Emit(d, at, 5);
    fx.Emit(VioletMist(9.0f, 13.0f, 0.4f, 0.6f, 0.4f), at, 1);
    VenomPuddle(fx, at, 11.0f, 1.1f, at.x * 0.13f);
    fx.Sound("poison/venom_hit", at, kBasic, 0.45f, 0.05f);
}

void VenomTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float radius, bool big, float dt, float& accumulator) {
    const float back = std::atan2(-velocity.y, -velocity.x);
    accumulator += dt * (big ? 34.0f : 20.0f);
    int steps = 0;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        ++steps;
    }
    if (steps == 0) return;
    // Drips peeling off the back and falling (screen down) as the glob flies.
    VfxSpec drip = Drop(radius * 0.22f, radius * 0.36f, 0.25f, 0.4f);
    drip.speedMin = 15.0f;
    drip.speedMax = 50.0f;
    drip.spread = 1.3f;
    drip.gravity = 170.0f;
    drip.drag = 2.0f;
    drip.spawnRadius = radius * 0.4f;
    fx.Emit(drip, at, steps, back);
    if (!big) return;
    for (int i = 0; i < steps; ++i) {
        if (fx.RandomUnit() < 0.35f) {
            VfxSpec m = VioletMist(radius * 0.6f, radius * 0.9f, 0.5f, 0.8f, 0.35f);
            m.speedMin = 10.0f;
            m.speedMax = 30.0f;
            fx.Emit(m, at, 1, back);
        }
        if (fx.Extras() && fx.RandomUnit() < 0.25f) {
            VfxSpec b = Bubble(radius * 0.25f, radius * 0.35f, 0.45f);
            b.spawnRadius = radius * 0.5f;
            fx.Emit(b, at, 1);
        }
    }
}

void PoisonOrbCast(EffectsSystem& fx, Vector2 at, float direction) {
    fx.Emit(Splat(15.0f, 0.2f), at, 1);
    VfxSpec d = Drop(3.5f, 5.5f, 0.22f, 0.34f);
    d.speedMin = 130.0f;
    d.speedMax = 250.0f;
    d.spread = 1.2f;
    fx.Emit(d, at, 6, direction);
    fx.Emit(VioletMist(12.0f, 18.0f, 0.5f, 0.8f, 0.45f), at, 2);
    fx.Emit(Glow(kVenom, 18.0f, 0.16f, 0.35f), at, 1);
    fx.Sound("poison/poison_orb_cast", at, kSkill, 0.8f);
}

void PoisonOrbBurst(EffectsSystem& fx, Vector2 at, float radius) {
    // Peak: short lime glint, the splat blooms, a slime ring rolls out to the real radius.
    fx.Emit(Glow(kVenomLight, radius * 1.2f, 0.12f, 0.45f, VfxLayer::Top), at, 1);
    fx.Emit(Splat(radius * 0.72f, 0.5f), at, 1);
    Wave(fx, at, radius * 0.25f, radius * 1.1f, 10.0f, kVenom, 0.7f, 0.34f, VfxBlend::Alpha);
    Wave(fx, at, radius * 0.2f, radius * 0.9f, 6.0f, kViolet, 0.6f, 0.28f, VfxBlend::Alpha);
    // Slime globs and short streams flung out, settling at the edge of the area (drag).
    VfxSpec blob = Drop(5.0f, 8.0f, 0.45f, 0.7f);
    blob.speedMin = radius * 2.6f;
    blob.speedMax = radius * 4.0f;
    blob.drag = 4.6f;
    blob.gravity = 60.0f;
    blob.essential = true;
    fx.Emit(blob, at, 12);
    VfxSpec st = Stream(7.0f, 10.0f, 0.3f, 0.45f);
    st.speedMin = radius * 2.0f;
    st.speedMax = radius * 3.2f;
    st.drag = 4.2f;
    fx.Emit(st, at, 6);
    // Aftermath: violet mist over, lime mist hugging the ground, bubbles, a venom puddle.
    VfxSpec mist = VioletMist(18.0f, 28.0f, 1.0f, 1.6f, 0.45f);
    mist.spawnRadius = radius * 0.5f;
    fx.Emit(mist, at, 7);
    VfxSpec low = LimeMist(20.0f, 30.0f, 0.8f, 1.2f, 0.3f);
    low.spawnRadius = radius * 0.6f;
    fx.Emit(low, at, 4);
    VfxSpec b = Bubble(5.0f, 8.0f, 0.6f);
    b.spawnRadius = radius * 0.6f;
    fx.Emit(b, at, 6);
    VenomPuddle(fx, at, radius * 0.85f, 2.4f, at.x * 0.21f);
    fx.Shake(0.16f);
    fx.Sound("poison/poison_orb_burst", at, kImpact, 0.9f);
}

void ToxicPoolStart(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    fx.Emit(Splat(radius * 0.5f, 0.35f), at, 1);
    VfxSpec d = Drop(3.5f, 6.0f, 0.3f, 0.5f);
    d.speedMin = radius * 2.0f;
    d.speedMax = radius * 3.2f;
    d.drag = 5.0f;
    d.essential = true;
    fx.Emit(d, at, 10);
    Wave(fx, at, radius * 0.3f, radius * 1.04f, 8.0f, kViolet, 0.55f, 0.4f, VfxBlend::Alpha);
    VfxSpec low = LimeMist(radius * 0.22f, radius * 0.32f, 0.9f, 1.3f, 0.3f);
    low.spawnRadius = radius * 0.5f;
    fx.Emit(low, at, 4);
    fx.Sound("poison/toxic_pool_start", at, kSkill, 0.8f);
    fx.SoundLoop("poison/toxic_pool_loop", at, duration, kSkill, 0.5f);
}

void ToxicPoolTick(EffectsSystem& fx, Vector2 at, float radius, float fade, float dt, float& accumulator) {
    accumulator += dt * 16.0f * fade;
    int n = 0;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        ++n;
    }
    for (int i = 0; i < n; ++i) {
        const float a = fx.RandomUnit() * 2.0f * kPiF;
        const float d = radius * 0.8f * std::sqrt(fx.RandomUnit());
        if (fx.RandomUnit() < 0.7f) {  // bubbles rise, swell and pop on the surface
            VfxSpec b = Bubble(6.0f, 11.0f, 0.7f);
            b.layer = VfxLayer::Under;
            fx.Emit(b, Offset(at, a, d), 1);
        } else {  // mist creeping low over the pool
            VfxSpec m = (i % 2 == 0) ? VioletMist(radius * 0.2f, radius * 0.32f, 1.3f, 1.9f, 0.26f * fade, VfxLayer::Under)
                                     : LimeMist(radius * 0.2f, radius * 0.32f, 1.3f, 1.9f, 0.24f * fade);
            m.speedMin = 8.0f;
            m.speedMax = 24.0f;
            fx.Emit(m, Offset(at, a, d * 0.8f), 1);
        }
    }
}

void ToxicPoolEnd(EffectsSystem& fx, Vector2 at, float radius) {
    VfxSpec m = VioletMist(radius * 0.25f, radius * 0.35f, 0.8f, 1.2f, 0.35f, VfxLayer::Under);
    m.spawnRadius = radius * 0.7f;
    fx.Emit(m, at, 5);
    VfxSpec b = Bubble(4.0f, 6.0f, 0.4f);
    b.spawnRadius = radius * 0.6f;
    b.layer = VfxLayer::Under;
    fx.Emit(b, at, 4);
}

void VenomCurse(EffectsSystem& fx, Vector2 from, Vector2 to, float targetRadius) {
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float len = std::sqrt(dx * dx + dy * dy);
    const float angle = std::atan2(dy, dx);
    // A venom stream spat from the mouth to the target, flowing forward.
    const int n = std::max(4, static_cast<int>(len / 34.0f));
    VfxSpec st = Stream(8.0f, 10.0f, 0.22f, 0.32f);
    st.speedMin = 60.0f;
    st.speedMax = 120.0f;
    st.spread = 0.15f;
    st.essential = true;
    for (int i = 0; i < n; ++i) {
        const float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(n);
        fx.Emit(st, {from.x + dx * t, from.y + dy * t}, 1, angle);
    }
    VfxSpec spray = Drop(2.5f, 4.0f, 0.25f, 0.4f);
    spray.speedMin = 60.0f;
    spray.speedMax = 140.0f;
    spray.spread = 2.4f;
    fx.Emit(spray, {from.x + dx * 0.5f, from.y + dy * 0.5f}, 6, angle);
    for (float k : {0.25f, 0.55f, 0.85f}) fx.Emit(Glow(kViolet, 22.0f, 0.25f, 0.22f), {from.x + dx * k, from.y + dy * k}, 1);
    // On the target: splat, the cobra's slit eye opens above it, violet mist wraps around.
    fx.Emit(Splat(targetRadius * 0.75f, 0.32f), to, 1);
    // Over the target's body (the space above it holds the health bar and damage numbers).
    const Vector2 eyeAt{to.x, to.y - targetRadius * 0.25f};
    VfxSpec eye;
    eye.sprite = VfxSprite::CurseEye;
    eye.color0 = eye.color1 = eye.color2 = kWhite;
    eye.alpha0 = 1.0f;
    eye.alpha1 = 1.0f;
    eye.alpha2 = 0.0f;
    eye.sizeMin = eye.sizeMax = targetRadius * 0.55f;
    eye.sizeEnd = 1.05f;
    eye.popIn = 0.25f;
    eye.speedMin = eye.speedMax = 0.0f;
    eye.lifeMin = eye.lifeMax = 1.1f;
    eye.randomAngle = false;
    eye.essential = true;
    eye.layer = VfxLayer::Top;
    fx.Emit(Glow(kViolet, 36.0f, 0.5f, 0.4f), eyeAt, 1);
    fx.Emit(eye, eyeAt, 1);
    VfxSpec wrap = VioletMist(12.0f, 18.0f, 1.0f, 1.4f, 0.45f);
    wrap.spawnRadius = targetRadius;
    wrap.spinMin = 0.6f;
    wrap.spinMax = 1.2f;
    wrap.speedMin = 10.0f;
    wrap.speedMax = 30.0f;
    fx.Emit(wrap, to, 7);
    fx.Sound("poison/venom_curse", from, kSkill, 0.85f);
    (void)len;
}

void PoisonTick(EffectsSystem& fx, Vector2 at, int stacks) {
    VfxSpec b = Bubble(3.5f, 5.5f, 0.45f);
    b.spawnRadius = 12.0f;
    b.speedMin = 10.0f;
    b.speedMax = 30.0f;
    fx.Emit(b, at, 1 + std::max(0, stacks - 1) / 2);
    fx.Sound("poison/poison_tick", at, kStatus, 0.2f, 0.3f);
}

void PetrifyChargeStart(EffectsSystem& fx, Vector2 at, float angle) {
    // The cobra rears up (renderer) and its hood glows; venom gathers at the mouth.
    fx.Emit(Glow(kViolet, 44.0f, 0.4f, 0.45f), Offset(at, angle, 14.0f), 1);
    VfxSpec m = VioletMist(10.0f, 14.0f, 0.4f, 0.6f, 0.4f);
    m.spawnRadius = 18.0f;
    fx.Emit(m, at, 3);
    fx.Sound("poison/petrify_charge", at, kUltimate, 0.95f);
    fx.Sound("poison/cobra_hiss", at, kUltimate, 0.6f);
}

void PetrifyCharge(EffectsSystem& fx, Vector2 at, float angle, float spread, float range, float progress, float dt,
                   float& accumulator) {
    // Venom is drawn in from the whole fan towards the mouth.
    accumulator += dt * 110.0f;
    int n = 0;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        ++n;
    }
    const Vector2 mouth = Offset(at, angle, 22.0f);
    for (int i = 0; i < n; ++i) {
        const float a = angle + (fx.RandomUnit() - 0.5f) * spread;
        const float dist = range * (0.45f + 0.5f * fx.RandomUnit());
        const Vector2 from = Offset(at, a, dist);
        const float toMouth = std::atan2(mouth.y - from.y, mouth.x - from.x);
        const float travel = std::sqrt((mouth.x - from.x) * (mouth.x - from.x) + (mouth.y - from.y) * (mouth.y - from.y));
        VfxSpec in = Drop(2.6f, 3.6f, 0.26f, 0.3f);
        in.drag = 0.0f;
        in.gravity = 0.0f;
        in.stretch = 0.0f;
        in.speedMin = in.speedMax = travel / 0.28f;
        in.spread = 0.05f;
        in.alpha0 = 0.25f;
        in.alpha1 = 1.0f;
        in.alpha2 = 0.7f;
        in.sizeEnd = 0.8f;
        in.essential = true;
        fx.Emit(in, from, 1, toMouth);
    }
    if (n > 0) {
        if (fx.RandomUnit() < 0.35f) {
            VfxSpec m = VioletMist(8.0f + 8.0f * progress, 12.0f + 8.0f * progress, 0.3f, 0.4f, 0.35f);
            m.spawnRadius = 20.0f;
            fx.Emit(m, mouth, 1);
        }
        if (fx.RandomUnit() < 0.2f) fx.Emit(Glow(kVenom, 20.0f + 24.0f * progress, 0.12f, 0.15f + 0.15f * progress), mouth, 1);
    }
}

void PetrifyingVenom(EffectsSystem& fx, Vector2 origin, float angle, float spread, float range) {
    // Peak at the mouth.
    fx.Emit(Glow(kVenomLight, 70.0f, 0.12f, 0.5f, VfxLayer::Top), origin, 1);
    fx.Emit(Splat(22.0f, 0.3f), origin, 1);
    // Three main venom streams flowing out to the real range (drag), the fan filled between them.
    for (int k = -1; k <= 1; ++k) {
        VfxSpec main = Stream(12.0f, 17.0f, 0.45f, 0.6f);
        main.speedMin = range * 2.6f;
        main.speedMax = range * 3.4f;
        main.drag = 3.0f;
        main.spread = 0.16f;
        main.sizeEnd = 1.6f;
        main.essential = true;
        fx.Emit(main, origin, 7, angle + static_cast<float>(k) * spread * 0.32f);
    }
    VfxSpec fill = Stream(9.0f, 12.0f, 0.38f, 0.5f);
    fill.speedMin = range * 2.0f;
    fill.speedMax = range * 3.0f;
    fill.drag = 3.2f;
    fill.spread = spread * 0.95f;
    fx.Emit(fill, origin, 12, angle);
    // A thin sheet of venom mist right behind the streams, so the fan reads as one spray.
    for (int i = 0; i < 5; ++i) {
        const float a = angle + (static_cast<float>(i) / 4.0f - 0.5f) * spread * 0.8f;
        VfxSpec sheet = LimeMist(26.0f, 34.0f, 0.5f, 0.7f, 0.42f, VfxLayer::Over);
        sheet.speedMin = range * 1.6f;
        sheet.speedMax = range * 2.2f;
        sheet.drag = 3.0f;
        sheet.spread = 0.2f;
        fx.Emit(sheet, origin, 1, a);
    }
    VfxSpec drops = Drop(3.0f, 6.0f, 0.5f, 0.8f);
    drops.speedMin = range * 1.8f;
    drops.speedMax = range * 3.6f;
    drops.drag = 2.8f;
    drops.spread = spread;
    drops.gravity = 40.0f;
    fx.Emit(drops, origin, 30, angle);
    // Layered toxic mist through the whole fan: dark violet low, lime above.
    for (int i = 0; i < 14; ++i) {
        const float a = angle + (fx.RandomUnit() - 0.5f) * spread * 0.9f;
        const float d = range * (0.25f + 0.7f * fx.RandomUnit());
        VfxSpec m = VioletMist(30.0f, 46.0f, 1.3f, 1.9f, 0.5f, VfxLayer::Under);
        m.speedMin = 20.0f;
        m.speedMax = 50.0f;
        m.spread = 0.6f;
        fx.Emit(m, Offset(origin, a, d), 1, a);
    }
    for (int i = 0; i < 10; ++i) {
        const float a = angle + (fx.RandomUnit() - 0.5f) * spread * 0.85f;
        const float d = range * (0.3f + 0.6f * fx.RandomUnit());
        VfxSpec m = LimeMist(22.0f, 32.0f, 0.9f, 1.3f, 0.38f, VfxLayer::Over);
        m.speedMin = 25.0f;
        m.speedMax = 60.0f;
        m.spread = 0.6f;
        fx.Emit(m, Offset(origin, a, d), 1, a);
    }
    // The venom crashes along the real edge of the fan.
    for (int i = 0; i < 9; ++i) {
        const float a = angle - spread * 0.5f + spread * static_cast<float>(i) / 8.0f;
        fx.Emit(Splat(14.0f + 4.0f * fx.RandomUnit(), 0.42f), Offset(origin, a, range * 0.95f), 1);
    }
    for (int i = 0; i < 6; ++i) {
        const float a = angle + (fx.RandomUnit() - 0.5f) * spread * 0.8f;
        VenomPuddle(fx, Offset(origin, a, range * (0.3f + 0.6f * fx.RandomUnit())), 14.0f + 12.0f * fx.RandomUnit(), 2.8f,
                    fx.RandomUnit() * 2.0f * kPiF);
    }
    for (float k : {0.35f, 0.7f}) fx.Emit(Glow(kVenom, range * 0.3f, 0.3f, 0.2f), Offset(origin, angle, range * k), 1);
    fx.Shake(0.45f);
    fx.Sound("poison/petrify_spray", origin, kUltimate, 1.0f);
}

void PetrifyOn(EffectsSystem& fx, Vector2 at, float radius) {
    VfxSpec c = CrystalShard(radius * 0.22f, radius * 0.3f);
    c.spawnRadius = radius * 0.5f;
    fx.Emit(c, at, 5);
    VfxSpec dust = StoneDust(10.0f, 16.0f);
    dust.spawnRadius = radius * 0.6f;
    fx.Emit(dust, at, 5);
    Wave(fx, at, radius * 0.6f, radius * 1.5f, 6.0f, Color{214, 208, 194, 255}, 0.7f, 0.3f, VfxBlend::Alpha);
    fx.Sound("poison/petrify_on", at, kImpact, 0.85f, 0.08f);  // one cue for a whole group
}

void PetrifyBreak(EffectsSystem& fx, Vector2 at, float radius) {
    VfxSpec debris;
    debris.sprite = VfxSprite::Debris;
    debris.color0 = debris.color1 = debris.color2 = Color{196, 190, 178, 255};
    debris.alpha1 = 1.0f;
    debris.alpha2 = 0.0f;
    debris.sizeMin = 4.0f;
    debris.sizeMax = 7.0f;
    debris.speedMin = 140.0f;
    debris.speedMax = 300.0f;
    debris.direction = kUp;
    debris.spread = 2.8f;
    debris.gravity = 520.0f;
    debris.drag = 1.0f;
    debris.spinMin = 4.0f;
    debris.spinMax = 10.0f;
    debris.lifeMin = 0.55f;
    debris.lifeMax = 0.85f;
    debris.spawnRadius = radius * 0.5f;
    debris.essential = true;
    fx.Emit(debris, at, 10);
    VfxSpec c = CrystalShard(radius * 0.2f, radius * 0.28f);
    c.speedMin = 120.0f;
    c.speedMax = 220.0f;
    c.gravity = 400.0f;
    c.drag = 1.0f;
    c.direction = kUp;
    c.spread = 2.4f;
    c.spinMin = 3.0f;
    c.spinMax = 8.0f;
    c.lifeMin = 0.5f;
    c.lifeMax = 0.7f;
    fx.Emit(c, at, 4);
    VfxSpec dust = StoneDust(12.0f, 18.0f);
    dust.spawnRadius = radius * 0.6f;
    fx.Emit(dust, at, 6);
    fx.Emit(LimeMist(10.0f, 14.0f, 0.5f, 0.8f, 0.3f, VfxLayer::Over), at, 2);
    fx.Shake(0.08f);
    fx.Sound("poison/petrify_break", at, kImpact, 0.85f, 0.08f);
}

void ChargeFizzle(EffectsSystem& fx, Vector2 at, bool venom) {
    if (venom) {
        PoisonFizzle(fx, at);
        return;
    }
    VfxSpec smoke = FireSmoke(10.0f, 16.0f);
    smoke.alpha1 = 0.5f;
    fx.Emit(smoke, at, 4);
    fx.Sound("fire/fizzle", at, kSkill, 0.6f);
}

void UltimateChargeStart(EffectsSystem& fx, const std::string& skillId, const ChargeArea& area) {
    if(skillId=="tidal_surge" || skillId=="earthen_rupture" || skillId=="thunderstorm") {
        ElementChargeStart(fx,skillId=="tidal_surge"?Element::Water:skillId=="earthen_rupture"?Element::Earth:Element::Lightning,area.at);return;
    }
    if (skillId == "glacial_bloom") GlacialChargeStart(fx, area.at);
    else if (skillId == "inferno") InfernoChargeStart(fx, area.at);
    else if (skillId == "petrifying_venom") PetrifyChargeStart(fx, area.at, area.angle);
}

void UltimateCharge(EffectsSystem& fx, const std::string& skillId, const ChargeArea& area, float progress, float dt,
                    float& accumulator) {
    if(skillId=="tidal_surge" || skillId=="earthen_rupture" || skillId=="thunderstorm") {
        ElementCharge(fx,skillId=="tidal_surge"?Element::Water:skillId=="earthen_rupture"?Element::Earth:Element::Lightning,area.at,60,dt,accumulator);return;
    }
    if (skillId == "glacial_bloom") GlacialCharge(fx, area.at, area.radius, progress, dt, accumulator);
    else if (skillId == "inferno") InfernoCharge(fx, area.at, area.radius, progress, dt, accumulator);
    else if (skillId == "petrifying_venom") PetrifyCharge(fx, area.at, area.angle, area.spread, area.range, progress, dt, accumulator);
}

void FoundationDemo(EffectsSystem& fx, Vector2 at) {
    // Flash (additive, above the canopy) - very short peak.
    VfxSpec flash;
    flash.sprite = VfxSprite::SoftGlow;
    flash.blend = VfxBlend::Additive;
    flash.layer = VfxLayer::Top;
    flash.color0 = flash.color1 = Color{255, 244, 214, 255};
    flash.color2 = Color{255, 170, 80, 255};
    flash.alpha0 = 0.9f;
    flash.alpha1 = 0.45f;
    flash.alpha2 = 0.0f;
    flash.sizeMin = flash.sizeMax = 70.0f;
    flash.sizeEnd = 1.5f;
    flash.speedMin = flash.speedMax = 0.0f;
    flash.lifeMin = flash.lifeMax = 0.2f;
    flash.essential = true;
    fx.Emit(flash, at, 1);

    // Shockwave on the ground.
    VfxShockwave wave;
    wave.position = at;
    wave.radiusStart = 20.0f;
    wave.radiusEnd = 150.0f;
    wave.thickness = 14.0f;
    wave.color = Color{255, 236, 200, 255};
    wave.alpha = 0.9f;
    wave.life = wave.maxLife = 0.45f;
    fx.Shockwave(wave);

    // Streak sparks, stretched along their velocity.
    VfxSpec spark;
    spark.sprite = VfxSprite::Spark;
    spark.blend = VfxBlend::Additive;
    spark.color0 = Color{255, 250, 210, 255};
    spark.color1 = Color{255, 190, 70, 255};
    spark.color2 = Color{230, 80, 30, 255};
    spark.sizeMin = 2.5f;
    spark.sizeMax = 4.0f;
    spark.sizeEnd = 0.5f;
    spark.speedMin = 260.0f;
    spark.speedMax = 520.0f;
    spark.drag = 3.0f;
    spark.lifeMin = 0.3f;
    spark.lifeMax = 0.55f;
    spark.stretch = 0.004f;
    spark.alignToVelocity = true;
    fx.Emit(spark, at, 18);

    // Rock debris, falling with gravity (solid group: inked sprite).
    VfxSpec debris;
    debris.sprite = VfxSprite::Debris;
    debris.color0 = debris.color1 = debris.color2 = Color{200, 186, 160, 255};
    debris.alpha1 = 1.0f;
    debris.alpha2 = 0.0f;
    debris.sizeMin = 4.0f;
    debris.sizeMax = 7.0f;
    debris.speedMin = 140.0f;
    debris.speedMax = 300.0f;
    debris.direction = -1.5708f;
    debris.spread = 2.6f;
    debris.gravity = 520.0f;
    debris.drag = 1.0f;
    debris.spinMin = 4.0f;
    debris.spinMax = 10.0f;
    debris.lifeMin = 0.55f;
    debris.lifeMax = 0.85f;
    fx.Emit(debris, at, 8);

    // Smoke puffs rising slowly (alpha, no outline).
    VfxSpec smoke;
    smoke.sprite = VfxSprite::Smoke;
    smoke.color0 = Color{150, 140, 136, 255};
    smoke.color1 = Color{120, 112, 110, 255};
    smoke.color2 = Color{90, 84, 82, 255};
    smoke.alpha0 = 0.0f;
    smoke.alpha1 = 0.65f;
    smoke.alpha2 = 0.0f;
    smoke.sizeMin = 16.0f;
    smoke.sizeMax = 26.0f;
    smoke.sizeEnd = 1.8f;
    smoke.speedMin = 30.0f;
    smoke.speedMax = 80.0f;
    smoke.gravity = -25.0f;
    smoke.drag = 1.5f;
    smoke.spinMin = 0.2f;
    smoke.spinMax = 0.8f;
    smoke.lifeMin = 0.9f;
    smoke.lifeMax = 1.4f;
    smoke.spawnRadius = 20.0f;
    fx.Emit(smoke, at, 6);

    // Twinkles.
    VfxSpec star;
    star.sprite = VfxSprite::Star4;
    star.blend = VfxBlend::Additive;
    star.color0 = star.color1 = Color{255, 250, 230, 255};
    star.color2 = Color{255, 200, 120, 255};
    star.sizeMin = 5.0f;
    star.sizeMax = 9.0f;
    star.sizeEnd = 0.2f;
    star.popIn = 0.25f;
    star.speedMin = 40.0f;
    star.speedMax = 120.0f;
    star.lifeMin = 0.4f;
    star.lifeMax = 0.7f;
    star.spawnRadius = 50.0f;
    fx.Emit(star, at, 5);

    // Scorch mark that lingers on the ground.
    VfxDecal scorch;
    scorch.sprite = VfxSprite::SoftGlow;
    scorch.position = at;
    scorch.size = 70.0f;
    scorch.color = Color{40, 26, 20, 255};
    scorch.alpha = 0.45f;
    scorch.life = scorch.maxLife = 2.0f;
    fx.Decal(scorch);

    fx.Shake(0.45f);
}

}  // namespace elymon::vfx
