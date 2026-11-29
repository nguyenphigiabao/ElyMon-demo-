#include "world/Scenery.h"

namespace elymon {

namespace {
constexpr Color kNoGlow{0, 0, 0, 0};
using L = SceneryLayer;
using W = SceneryWater;
using A = SceneryAnim;
}  // namespace

// Counts are for the default 14 400 map; World multiplies them by world.sceneryDensity.
const std::vector<SceneryDef>& SceneryTable() {
    static const std::vector<SceneryDef> table = {
        // ---- Frozen Tundra ----
        {"Snow Pine", "scenery/snow_pine", Biome::FrozenTundra, L::Canopy, 3, 240, 92.0f, 135.0f, 0.22f, true, 0.9f, W::Dry, A::Sway, kNoGlow, "scenery/pine_trunk", false, SceneryResource::Tree},
        {"Snowy Rock", "scenery/snow_rock", Biome::FrozenTundra, L::Object, 3, 110, 34.0f, 64.0f, 0.9f, true, 0.0f, W::Dry, A::None, kNoGlow, nullptr, false, SceneryResource::Rock},
        {"Ice Crystal", "scenery/ice_crystal", Biome::FrozenTundra, L::Object, 2, 55, 22.0f, 36.0f, 0.7f, true, -0.3f, W::Dry, A::Pulse, {132, 226, 255, 120}, nullptr, false},
        {"Frosted Shrub", "scenery/frost_shrub", Biome::FrozenTundra, L::Object, 2, 140, 22.0f, 34.0f, 0.0f, true, 0.2f, W::Dry, A::Breathe, kNoGlow, nullptr, false},
        {"Snow Tuft", "scenery/snow_tuft", Biome::FrozenTundra, L::Ground, 2, 800, 14.0f, 26.0f, 0.0f, false, -0.2f, W::Dry, A::None, kNoGlow, nullptr, true},
        // ---- Shadow Woods ----
        {"Ancient Tree", "scenery/ancient_tree", Biome::ShadowWoods, L::Canopy, 3, 150, 118.0f, 172.0f, 0.24f, true, 0.85f, W::Dry, A::Sway, kNoGlow, "scenery/ancient_trunk", false, SceneryResource::Tree},
        {"Giant Mushroom", "scenery/giant_mushroom", Biome::ShadowWoods, L::Canopy, 3, 55, 58.0f, 92.0f, 0.3f, true, 0.3f, W::Dry, A::Breathe, {190, 120, 255, 60}, "scenery/mushroom_stem", false},
        {"Glow Mushrooms", "scenery/glow_shroom", Biome::ShadowWoods, L::Ground, 3, 360, 12.0f, 22.0f, 0.0f, false, 0.4f, W::Dry, A::Pulse, {120, 240, 220, 110}, nullptr, true},
        {"Shadow Crystal", "scenery/shadow_crystal", Biome::ShadowWoods, L::Object, 2, 50, 22.0f, 36.0f, 0.7f, true, 0.0f, W::Dry, A::Pulse, {176, 110, 255, 120}, nullptr, false},
        {"Dark Fern", "scenery/dark_fern", Biome::ShadowWoods, L::Ground, 2, 800, 18.0f, 30.0f, 0.0f, false, 0.5f, W::Dry, A::Sway, kNoGlow, nullptr, true},
        // ---- Golden Dunes ----
        {"Cactus", "scenery/cactus", Biome::GoldenDunes, L::Object, 3, 170, 26.0f, 48.0f, 0.55f, true, 0.2f, W::Dry, A::None, kNoGlow, nullptr, false},
        {"Oasis Palm", "scenery/palm", Biome::GoldenDunes, L::Canopy, 2, 14, 95.0f, 130.0f, 0.18f, true, 0.0f, W::NearWater, A::Sway, kNoGlow, "scenery/palm_trunk", true, SceneryResource::Tree},
        {"Sandstone", "scenery/sandstone", Biome::GoldenDunes, L::Object, 3, 120, 34.0f, 70.0f, 0.9f, true, 0.5f, W::Dry, A::None, kNoGlow, nullptr, false, SceneryResource::Rock},
        {"Dry Bush", "scenery/dry_bush", Biome::GoldenDunes, L::Object, 2, 200, 16.0f, 28.0f, 0.0f, true, -0.2f, W::Dry, A::Breathe, kNoGlow, nullptr, true},
        // ---- Azure Coast ----
        {"Palm", "scenery/palm", Biome::AzureCoast, L::Canopy, 2, 70, 95.0f, 135.0f, 0.18f, true, 0.6f, W::Dry, A::Sway, kNoGlow, "scenery/palm_trunk", true, SceneryResource::Tree},
        {"Coastal Rock", "scenery/coastal_rock", Biome::AzureCoast, L::Object, 2, 50, 30.0f, 58.0f, 0.9f, true, 0.0f, W::Shore, A::None, kNoGlow, nullptr, false, SceneryResource::Rock},
        {"Coral", "scenery/coral", Biome::AzureCoast, L::Ground, 3, 160, 18.0f, 34.0f, 0.0f, false, 0.0f, W::Shallow, A::None, kNoGlow, nullptr, true},
        {"Shell", "scenery/shell", Biome::AzureCoast, L::Ground, 3, 280, 7.0f, 12.0f, 0.0f, false, -0.5f, W::Dry, A::None, kNoGlow, nullptr, true},
        {"Driftwood", "scenery/driftwood", Biome::AzureCoast, L::Object, 2, 16, 30.0f, 44.0f, 0.5f, true, -0.4f, W::Shore, A::None, kNoGlow, nullptr, true, SceneryResource::Log},
        {"Beach Grass", "scenery/beach_grass", Biome::AzureCoast, L::Ground, 2, 420, 14.0f, 22.0f, 0.0f, false, 0.5f, W::Dry, A::Sway, kNoGlow, nullptr, true},
        // ---- Inferno Highlands ----
        {"Basalt", "scenery/basalt", Biome::InfernoHighlands, L::Object, 3, 160, 34.0f, 68.0f, 0.9f, true, 0.4f, W::Dry, A::None, {255, 120, 40, 50}, nullptr, false, SceneryResource::Rock},
        {"Obsidian", "scenery/obsidian", Biome::InfernoHighlands, L::Object, 2, 80, 24.0f, 44.0f, 0.7f, true, 0.0f, W::Dry, A::None, kNoGlow, nullptr, false},
        {"Fire Crystal", "scenery/fire_crystal", Biome::InfernoHighlands, L::Object, 2, 60, 22.0f, 36.0f, 0.7f, true, -0.2f, W::Dry, A::Pulse, {255, 140, 50, 130}, nullptr, false},
        {"Charred Tree", "scenery/charred_tree", Biome::InfernoHighlands, L::Object, 2, 120, 50.0f, 80.0f, 0.3f, true, 0.6f, W::Dry, A::None, kNoGlow, nullptr, true, SceneryResource::Tree},
        {"Lava Vent", "scenery/lava_vent", Biome::InfernoHighlands, L::Ground, 1, 40, 26.0f, 40.0f, 0.0f, false, -0.4f, W::Dry, A::Pulse, {255, 110, 40, 140}, nullptr, true},
        {"Cinders", "scenery/cinders", Biome::InfernoHighlands, L::Ground, 2, 500, 14.0f, 28.0f, 0.0f, false, 0.0f, W::Dry, A::Pulse, {255, 120, 50, 40}, nullptr, true},
    };
    return table;
}

}  // namespace elymon
