#pragma once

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
void InfernoBurst(EffectsSystem& fx, Vector2 at, float radius);
void InfernoBurning(EffectsSystem& fx, Vector2 at, float radius, float fade, float dt, float& accumulator);
// A charge cancelled by crowd control or a knock-out.
void ChargeFizzle(EffectsSystem& fx, Vector2 at);

}  // namespace vfx
}  // namespace elymon
