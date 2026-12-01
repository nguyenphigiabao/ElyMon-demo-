#pragma once

#include <string>
#include <vector>

#include "raylib.h"

namespace elymon {

class AssetManager;

// Phase 3.5H-B: pets assembled from separate hand-authored SVG parts
// (assets/svg/pets/<pet>/<variant>/*.svg) and animated procedurally.
//
// Every part file uses the same pet-centred coordinate system (facing +X, +Y = the pet's
// right side, `data-units` SVG units per art unit, art radius 30) and declares its rotation
// pivot with `data-pivot`. Left-side parts (ear, eye) are mirrored for the right side.
struct RigPart {
    std::string sprite;          // sprite id, empty when the part does not exist
    Vector2 pivot{0.0f, 0.0f};   // pet-space position of the pivot, art units
    bool Valid() const { return !sprite.empty(); }
};

// Personality / motion tuning per design (purely visual).
struct RigMotion {
    float earRestDeg = 0.0f;     // extra ear angle (+ = outwards)
    float earFlattenDeg = 26.0f; // ears fold back while running
    float earSpring = 120.0f;    // stiffer = twitchier ears
    float tailSwayDeg = 9.0f;    // idle swish per segment
    float tailRunDeg = 4.0f;     // swish while running (tail streams behind)
    float tailLag = 0.11f;       // follow-through when turning
    float tailSpring = 60.0f;
    float hop = 0.07f;           // body hop while running (x radius)
    float headBob = 0.025f;
    float breathe = 0.022f;
    float lookDeg = 24.0f;       // idle look-around range
    float lungeHead = 0.20f;     // head reach on attacks (x radius)
    float headLeadMax = 0.6f;    // how far the head may turn ahead of the body (rad)
    float wingRestDeg = 0.0f;    // wings: folded pose offset
    float wingFlapDeg = 34.0f;   // wings: flap amplitude while moving
    bool slither = false;        // snakes sway the whole body instead of hopping
    int crestMode = 0;           // 0 = flame flicker, 1 = tongue flick, 2 = static (antlers)
};

struct PetRig {
    std::string petId;
    std::string variant;     // "a", "b", "c"
    std::string name;        // shown in the Graphics Preview
    std::string note;
    RigPart body, head, ear, tail, crest, paw, wing;
    RigPart eyeOpen, eyeClosed, eyeHappy, eyeFocus;
    Vector2 frontPaw{0.20f, 0.34f};  // x, |y| in art radii
    Vector2 backPaw{-0.62f, 0.30f};
    float pawRadius = 0.15f;
    float stride = 0.18f;
    int tailSegments = 4;
    bool isDefault = false;  // used in game unless --pet-variant overrides it
    RigMotion motion;
};

// Registers every SVG rig found under assets/svg/pets (sprites are baked by the AssetManager).
void RegisterPetRigs(AssetManager& assets, const std::string& assetRoot);
const PetRig* FindPetRig(const std::string& petId, const std::string& variant);
// The approved design for a species ("" when it has no SVG rig yet).
std::string DefaultPetVariant(const std::string& petId);
std::vector<const PetRig*> PetRigsFor(const std::string& petId);

// Damped spring used for secondary motion.
struct Spring {
    float x = 0.0f;
    float v = 0.0f;
    void Step(float target, float stiffness, float damping, float dt) {
        const float a = (target - x) * stiffness - v * damping;
        v += a * dt;
        x += v * dt;
    }
};

enum class PetExpression { Auto = -1, Open = 0, Closed, Happy, Focus };

// Visual-only animation memory for one on-screen pet (never read by gameplay).
struct PetAnimState {
    bool init = false;
    float lastAnimTime = 0.0f;
    float bodyAngle = 0.0f;
    float prevFacing = 0.0f;
    float turnRate = 0.0f;   // smoothed angular velocity of the facing (rad/s)
    float idleTime = 0.0f;
    float lookTimer = 0.0f;
    float lookTarget = 0.0f;
    float twitchTimer = 2.0f;
    float twitch = 0.0f;
    int twitchSide = 0;
    unsigned seed = 1u;
    Spring headTurn;
    Spring earL, earR;
    Spring tail[6];
    float windup = 0.0f;     // smoothed Ultimate charge pose (0..1), eases out after release/cancel
    std::string petKey;      // species currently animated (springs reset when it changes)
    PetExpression forceExpression = PetExpression::Auto;  // Graphics Preview
};

}  // namespace elymon
