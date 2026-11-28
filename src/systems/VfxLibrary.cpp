#include "systems/VfxLibrary.h"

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

void InfernoBurst(EffectsSystem& fx, Vector2 at, float radius) {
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
    Scorch(fx, at, radius * 1.05f, 4.0f, 0.0f);
    fx.Shake(0.6f);
    fx.Sound("fire/inferno_burst", at, kUltimate, 1.0f);
    fx.Sound("fire/inferno_burn", at, kUltimate, 0.65f);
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

void ChargeFizzle(EffectsSystem& fx, Vector2 at) {
    VfxSpec smoke = FireSmoke(10.0f, 16.0f);
    smoke.alpha1 = 0.5f;
    fx.Emit(smoke, at, 4);
    fx.Sound("fire/fizzle", at, kSkill, 0.6f);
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
