#pragma once

#include <string>

#include "raylib.h"

namespace elymon {

class EffectsSystem;

// Skill effect presets (Phase 3.5H-D). Each function describes one moment of one effect
// (cast, travel, impact, aftermath) with EffectsSystem v2 calls plus its sound cue. Gameplay
// code calls them at the exact spot where it used to call Burst/Ring; they never touch
// gameplay state. Intensity hierarchy: basic < Q/E/F < R (SKILL_VFX_SFX_PLAN.md section 7).
namespace vfx {

// Exercises every v2 feature at once - VFX Lab "V" key.
void FoundationDemo(EffectsSystem& fx, Vector2 at);

// ---- Fire / Red Fox (D3) ----------------------------------------------------------------
// Flame Shot (basic): small fireball - muzzle puff, short flame trail, pop on impact.
void FlameShotCast(EffectsSystem& fx, Vector2 at, float direction);
void FlameShotHit(EffectsSystem& fx, Vector2 at);
// Travel for both fire projectiles: flame tongues peeling off backwards, embers, smoke (big).
void FireTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float radius, bool big, float dt, float& accumulator);
// Fireball (Q).
void FireballCast(EffectsSystem& fx, Vector2 at, float direction);
void FireballExplode(EffectsSystem& fx, Vector2 at, float radius);
// Flame Wave (E): breath of fire filling the real cone.
void FlameWave(EffectsSystem& fx, Vector2 origin, float angle, float spread, float range);
// Blazing Dash (F).
void BlazingDashStart(EffectsSystem& fx, Vector2 at, float direction);
void BlazingDashStep(EffectsSystem& fx, Vector2 at, float direction, float dt, float& accumulator);
void BlazingDashEnd(EffectsSystem& fx, Vector2 at);
void FireTrailPatch(EffectsSystem& fx, Vector2 at, float radius, float dt, float& accumulator);
// Burning Touch / Burn status tick (very light, the burning look itself is drawn on the target).
void BurnTick(EffectsSystem& fx, Vector2 at);
// Inferno (R): charge (0.35 s), eruption, burning ring.
void InfernoChargeStart(EffectsSystem& fx, Vector2 at);
void InfernoCharge(EffectsSystem& fx, Vector2 at, float radius, float progress, float dt, float& accumulator);
void InfernoBurst(EffectsSystem& fx, Vector2 at, float radius, float duration = 3.0f);
void InfernoLaunch(EffectsSystem& fx, Vector2 at, float angle);
void InfernoImpact(EffectsSystem& fx, Vector2 at, float radius, float duration);
void InfernoBurning(EffectsSystem& fx, Vector2 at, float radius, float fade, float dt, float& accumulator);
// ---- Poison / Cobra (D4) -------------------------------------------------------------------
// Liquid venom (lime body, dark violet rim), bubbles and layered mist; never round dots.
// Venom Shot (basic): spit glob.
void VenomShotCast(EffectsSystem& fx, Vector2 at, float direction);
void VenomShotHit(EffectsSystem& fx, Vector2 at);
// Travel for both venom projectiles: drips falling off, mist and bubbles behind the orb (big).
void VenomTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, float radius, bool big, float dt, float& accumulator);
// Poison Orb (Q).
void PoisonOrbCast(EffectsSystem& fx, Vector2 at, float direction);
void PoisonOrbBurst(EffectsSystem& fx, Vector2 at, float radius);
// Toxic Pool (E): pour, bubbling surface (the pool itself is drawn by the renderer), dissolve.
void ToxicPoolStart(EffectsSystem& fx, Vector2 at, float radius, float duration);
void ToxicPoolTick(EffectsSystem& fx, Vector2 at, float radius, float fade, float dt, float& accumulator);
void ToxicPoolEnd(EffectsSystem& fx, Vector2 at, float radius);
// Venom Curse (F): venom stream from the mouth, slit-eye sigil over the target.
void VenomCurse(EffectsSystem& fx, Vector2 from, Vector2 to, float targetRadius);
// Toxic Touch / Poison status tick (the bubbling look itself is drawn on the target).
void PoisonTick(EffectsSystem& fx, Vector2 at, int stacks);
// Petrifying Venom (R): charge (0.35 s), venom fan.
void PetrifyChargeStart(EffectsSystem& fx, Vector2 at, float angle);
void PetrifyCharge(EffectsSystem& fx, Vector2 at, float angle, float spread, float range, float progress, float dt,
                   float& accumulator);
void PetrifyingVenom(EffectsSystem& fx, Vector2 origin, float angle, float spread, float range);
// Petrify status: stone forms / stone breaks (the shell itself is drawn on the target).
void PetrifyOn(EffectsSystem& fx, Vector2 at, float radius);
void PetrifyBreak(EffectsSystem& fx, Vector2 at, float radius);

// Ice / Snowy Owl (D5-A). All callbacks are presentation-only.
void IceCast(EffectsSystem& fx, Vector2 at, float angle, bool shard);
void IceTravel(EffectsSystem& fx, Vector2 at, Vector2 velocity, bool shard, float dt, float& accumulator);
void IceHit(EffectsSystem& fx, Vector2 at, bool shard);
void ChillOn(EffectsSystem& fx, Vector2 at, float radius, bool brittle = false);
void FreezeOn(EffectsSystem& fx, Vector2 at, float radius, bool brittle = false);
void FreezeBreak(EffectsSystem& fx, Vector2 at, float radius, bool brittle = false);
void FrostWind(EffectsSystem& fx, Vector2 at, float angle, float spread, float range);
void FrozenFieldStart(EffectsSystem& fx, Vector2 at, float radius, float duration);
void FrozenFieldTick(EffectsSystem& fx, Vector2 at, float radius, float dt, float& accumulator);
void FrozenFieldEnd(EffectsSystem& fx, Vector2 at, float radius);
void GlacialChargeStart(EffectsSystem& fx, Vector2 at);
void GlacialCharge(EffectsSystem& fx, Vector2 at, float radius, float progress, float dt, float& accumulator);
void GlacialBloom(EffectsSystem& fx, Vector2 at, float radius, float duration);

// ---- Ultimate charge dispatch ----------------------------------------------------------------
// Area of a charging Ultimate (aim locked when the charge starts).
struct ChargeArea {
    Vector2 at{0.0f, 0.0f};
    float angle = 0.0f;   // aim direction, radians
    float radius = 0.0f;  // self-area Ultimates
    float range = 0.0f;   // cone Ultimates
    float spread = 0.0f;  // cone width, radians
};
void UltimateChargeStart(EffectsSystem& fx, const std::string& skillId, const ChargeArea& area);
void UltimateCharge(EffectsSystem& fx, const std::string& skillId, const ChargeArea& area, float progress, float dt,
                    float& accumulator);
// A charge cancelled by crowd control or a knock-out (fire sputter / venom hiss).
void ChargeFizzle(EffectsSystem& fx, Vector2 at, bool venom = false);

}  // namespace vfx
}  // namespace elymon
