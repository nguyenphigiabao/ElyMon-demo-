#pragma once

#include <string>

#include "raylib.h"

namespace elymon {

class AssetManager;
class PetDatabase;

namespace sprites {

// Pets: "pets/basic/<pet id>_body", "_tail", "_paw" and "_wing" (assets/pets/basic/*.png can replace them).
std::string PetBody(const std::string& petId);
std::string PetTail(const std::string& petId);
std::string PetPaw(const std::string& petId);
std::string PetWing(const std::string& petId);
std::string SkillIcon(const std::string& skillId);  // "icons/skills/<skill id>"

inline constexpr const char* kDummy = "enemies/training_dummy";
inline constexpr const char* kSparringDummy = "enemies/sparring_dummy";
inline constexpr const char* kMovingTarget = "enemies/moving_target";
inline constexpr const char* kApple = "equipment/apple";
inline constexpr const char* kFeeder = "equipment/apple_crossbow";
inline constexpr const char* kFist = "icons/bare_hands";

inline constexpr float kPetArtRadius = 30.0f;
inline constexpr float kUnitArtRadius = 30.0f;
inline constexpr float kItemArtRadius = 16.0f;
inline constexpr float kIconArtRadius = 24.0f;

}  // namespace sprites

// How a pet's separate parts are assembled and animated at runtime (all positions in
// units of the pet's art radius, facing +X, +Y = the pet's right side).
struct PetLook {
    int legs = 4;                   // 4 = quadruped paws, 0 = none (snake, bird)
    Vector2 frontPaw{0.30f, 0.36f}; // x, |y|
    Vector2 backPaw{-0.52f, 0.34f};
    float pawRadius = 0.15f;
    float stride = 0.16f;           // paw travel while running
    bool wings = false;
    Vector2 wingRoot{0.02f, 0.50f}; // x, |y|
    float tailBase = -0.70f;        // x of the tail pivot
    float tailSway = 1.0f;          // multiplier on the tail swing
    Vector2 eye{0.50f, 0.19f};      // x, |y| for blinking
    float eyeRadius = 0.10f;
    Color lid{240, 128, 44, 255};   // fur colour around the eyes
    float hop = 0.08f;              // body hop while running
    bool slither = false;           // snakes sway instead of hopping
};

const PetLook& PetLookFor(const std::string& petId);

// Registers pet, training target, item and skill-icon art (Phase 3, redesigned in Phase 3.5).
void RegisterPetArt(AssetManager& assets, const PetDatabase& pets);

}  // namespace elymon
