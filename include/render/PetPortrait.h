#pragma once

#include <string>

#include "raylib.h"

namespace elymon {

class AssetManager;
struct PetRig;

// Draws an SVG-rigged pet without animation memory (HUD portrait, starter cards):
// gentle breathing, tail sway, blinking and a running gait driven by `run` (0..1).
// `radius` is the pet's visual radius, `angle` its facing in radians.
// `headOnly` draws just the head (ears, crest, eyes) centred on `center`, for round portraits.
void DrawPetRigStill(const AssetManager& assets, const PetRig& rig, Vector2 center, float radius, float angle,
                     float time, float run = 0.0f, bool headOnly = false);

// The approved rig for a species, or nullptr while it still uses the classic art.
const PetRig* ApprovedPetRig(const std::string& petId);

}  // namespace elymon
