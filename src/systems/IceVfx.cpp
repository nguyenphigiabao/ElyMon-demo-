#include "systems/VfxLibrary.h"
#include "systems/EffectsSystem.h"
#include "core/MathUtils.h"
#include <cmath>

namespace elymon::vfx {
using namespace math;
namespace {
VfxSpec Chips(bool big = false) {
    VfxSpec s;
    s.sprite = VfxSprite::IceShard;
    s.sizeMin = big ? 3.0f : 1.5f; s.sizeMax = big ? 7.0f : 3.5f;
    s.speedMin = big ? 80.0f : 30.0f; s.speedMax = big ? 210.0f : 90.0f;
    s.lifeMin = 0.25f; s.lifeMax = 0.55f;
    s.spinMin = -4.0f; s.spinMax = 4.0f;
    s.gravity = 70.0f; s.drag = 3.0f; s.sizeEnd = 0.2f;
    return s;
}
VfxSpec Frost() {
    VfxSpec s;
    s.sprite = VfxSprite::IceMist; s.layer = VfxLayer::Under;
    s.sizeMin = 12.0f; s.sizeMax = 24.0f;
    s.alpha0 = 0.0f; s.alpha1 = 0.5f;
    s.speedMin = 8.0f; s.speedMax = 24.0f;
    s.lifeMin = 0.45f; s.lifeMax = 0.8f;
    s.sizeEnd = 1.6f; s.randomAngle = false;
    return s;
}
void Glint(EffectsSystem& fx, Vector2 at, float size) {
    VfxSpec s;
    s.sprite = VfxSprite::Star4; s.blend = VfxBlend::Additive;
    s.sizeMin = s.sizeMax = size; s.essential = true;
    s.speedMin = s.speedMax = 0.0f;
    s.lifeMin = s.lifeMax = 0.18f; s.sizeEnd = 0.1f;
    s.color0 = s.color1 = Color{190, 247, 255, 255};
    fx.Emit(s, at, 1);
}
void Fracture(EffectsSystem& fx, Vector2 at, float radius, float life) {
    VfxDecal d;
    d.sprite = VfxSprite::IceFrost; d.position = at; d.size = radius;
    d.life = d.maxLife = life; d.alpha = 0.8f;
    fx.Decal(d);
}
}
void IceCast(EffectsSystem& fx, Vector2 at, float angle, bool shard) {
    auto s = Chips(shard); s.direction = angle; s.spread = 0.65f;
    fx.Emit(s, at, shard ? 8 : 3);
    Glint(fx, at, shard ? 17.0f : 8.0f);
    fx.Sound(shard ? "ice/shard_cast" : "ice/feather_cast", at, shard ? 4 : 1, shard ? 0.85f : 0.65f, 0.06f);
}
void IceTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, bool shard, float dt, float& accumulator) {
    auto s = Chips(false);
    s.direction = std::atan2(velocity.y, velocity.x) + kPi; s.spread = 0.5f;
    s.speedMin = 10.0f; s.speedMax = 40.0f;
    s.sizeMin = 1.0f; s.sizeMax = shard ? 3.0f : 2.0f;
    fx.EmitRate(s, at, shard ? 35.0f : 16.0f, dt, accumulator);
}
void IceHit(EffectsSystem& fx, Vector2 at, bool shard) {
    fx.Emit(Chips(shard), at, shard ? 12 : 5);
    Glint(fx, at, shard ? 25.0f : 11.0f);
    auto s = Frost(); s.sizeMin = 8.0f; s.sizeMax = 13.0f;
    fx.Emit(s, at, shard ? 3 : 1);
    fx.Sound(shard ? "ice/shard_hit" : "ice/feather_hit", at, shard ? 3 : 1, shard ? 0.8f : 0.5f, 0.08f);
}
void ChillOn(EffectsSystem& fx, Vector2 at, float radius, bool brittle) {
    auto s = Chips(); s.spawnRadius = radius * 0.7f;
    s.sprite = VfxSprite::IceSnow; s.speedMax = 18.0f; s.speedMin = 4.0f;
    s.gravity = -12.0f; s.sizeMin = 3.0f; s.sizeMax = 5.0f;
    fx.Emit(s, at, 3);
    fx.Sound(brittle ? "ice/fracture_chill" : "ice/chill", at, 2, 0.3f, 0.18f);
}
void FreezeOn(EffectsSystem& fx, Vector2 at, float radius, bool brittle) {
    Glint(fx, at, radius * 1.1f);
    fx.Emit(Chips(), at, 8);
    fx.Sound(brittle ? "ice/fracture_freeze" : "ice/freeze", at, 3, 0.85f, 0.08f);
}
void FreezeBreak(EffectsSystem& fx, Vector2 at, float radius, bool brittle) {
    auto s = Chips(true); s.spawnRadius = radius * 0.7f;
    fx.Emit(s, at, 10);
    fx.Emit(Frost(), at, 3);
    fx.Sound(brittle ? "ice/fracture_thaw" : "ice/thaw", at, 2, 0.45f, 0.12f);
}
void FrostWind(EffectsSystem& fx, Vector2 at, float angle, float spread, float range) {
    // The cone hits immediately. Staggered streaks already span its real footprint;
    // only their wispy tails drift, avoiding an apparent delayed projectile hit.
    for (int row = 0; row < 3; ++row) {
        const float distance = range * (0.25f + static_cast<float>(row) * 0.27f);
        for (int i = 0; i < 5; ++i) {
            const float a = angle + (static_cast<float>(i) / 4.0f - 0.5f) * spread * 0.85f;
            VfxSpec s = Frost(); s.sprite = VfxSprite::IceWind; s.essential = true;
            s.layer = VfxLayer::Over; s.randomAngle = false; s.direction = a; s.alignToVelocity = true;
            s.sizeMin = s.sizeMax = 12.0f + static_cast<float>(row) * 7.0f;
            s.lifeMin = s.lifeMax = 0.34f + static_cast<float>(row) * 0.06f;
            s.alpha0 = 0.7f; s.alpha1 = 0.5f; s.sizeEnd = 1.1f;
            s.speedMin = s.speedMax = 15.0f; s.spread = 0.0f;
            const Vector2 p = Add(at, Scale(FromAngle(a), distance));
            fx.Emit(s, p, 1);
            auto chip = Chips(); chip.direction = a; chip.spread = 0.15f;
            chip.speedMin = 40.0f; chip.speedMax = 100.0f;
            fx.Emit(chip, p, 2);
        }
    }
    fx.Sound("ice/frost_wind", at, 4, 0.85f);
}
void FrozenFieldStart(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    Fracture(fx, at, radius, 0.5f);
    auto s = Frost(); s.spawnRadius = radius * 0.75f;
    fx.Emit(s, at, 12);
    fx.Sound("ice/field_form", at, 4, 0.8f);
    fx.SoundLoop("ice/frost_bed", at, duration, 2, 0.32f);
}
void FrozenFieldTick(EffectsSystem& fx, Vector2 at, float radius, float dt, float& accumulator) {
    auto s = Frost(); s.spawnRadius = radius * 0.72f;
    fx.EmitRate(s, at, 12.0f, dt, accumulator);
}
void FrozenFieldEnd(EffectsSystem& fx, Vector2 at, float radius) {
    auto s = Chips(true); s.spawnRadius = radius * 0.8f;
    fx.Emit(s, at, 24);
    Fracture(fx, at, radius, 0.5f);
    fx.Sound("ice/field_break", at, 4, 0.8f);
}
void GlacialChargeStart(EffectsSystem& fx, Vector2 at) {
    fx.Sound("ice/bloom_charge", at, 5, 0.85f);
}
void GlacialCharge(EffectsSystem& fx, Vector2 at, float radius, float progress, float dt, float& accumulator) {
    auto s = Chips(); s.sprite = VfxSprite::IceSnow;
    s.spawnRadius = radius * (1.0f - progress) * 0.8f;
    s.speedMin = s.speedMax = 0.0f; s.gravity = -30.0f;
    s.lifeMin = s.lifeMax = 0.25f; s.sizeMin = 3.0f; s.sizeMax = 6.0f;
    fx.EmitRate(s, at, 70.0f, dt, accumulator);
}
void GlacialBloom(EffectsSystem& fx, Vector2 at, float radius, float duration) {
    Glint(fx, at, radius * 0.35f);
    auto s = Chips(true); s.spawnRadius = radius * 0.28f;
    s.speedMin = 160.0f; s.speedMax = 320.0f;
    fx.Emit(s, at, 34);
    auto mist = Frost(); mist.spawnRadius = radius * 0.72f;
    mist.sizeMin = 25.0f; mist.sizeMax = 40.0f;
    fx.Emit(mist, at, 16);
    fx.Shake(0.14f);
    fx.Sound("ice/bloom_erupt", at, 5, 0.95f);
    fx.SoundLoop("ice/frost_bed", at, duration, 2, 0.18f);
}
}  // namespace elymon::vfx
