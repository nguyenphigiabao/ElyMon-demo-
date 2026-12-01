#pragma once
#include "core/GameTypes.h"
#include "raylib.h"
namespace elymon { class EffectsSystem;
namespace vfx {
void ElementCast(EffectsSystem&, Element, Vector2, float angle, bool basic);
void ElementTravel(EffectsSystem&, Element, Vector2, Vector2 velocity, bool basic, float dt, float& accumulator);
void ElementHit(EffectsSystem&, Element, Vector2, bool basic);
void WaterHeal(EffectsSystem&, Vector2, float radius, bool passive = false);
void WaterHealWave(EffectsSystem&, Vector2, float radius);
void ElementBuff(EffectsSystem&, Element, Vector2, float radius, bool ending = false);
void EarthSlam(EffectsSystem&, Vector2, float radius, float angle = 0, float spread = 6.2831853f);
void ElectricStrike(EffectsSystem&, Vector2 from, Vector2 to, bool ultimate = false, bool basic = false);
void ElementCharge(EffectsSystem&, Element, Vector2, float radius, float dt, float& accumulator);
void ElementChargeStart(EffectsSystem&, Element, Vector2);
void DashArrive(EffectsSystem&, Vector2);  // Thunder Dash end flash (visual only)
void TidalLaunch(EffectsSystem&, Vector2, float angle);
}}
