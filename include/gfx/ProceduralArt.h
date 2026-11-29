#pragma once

#include <string>

#include "core/Config.h"
#include "core/GameTypes.h"

namespace elymon {

class AssetManager;

// Sprite ids. Each one can be replaced by assets/<id>.png (transparent background)
// without touching gameplay code.
namespace sprites {

inline constexpr const char* kShadow = "effects/shadow";
inline constexpr const char* kSoftGlow = "effects/soft_glow";

inline constexpr const char* kTree = "environment/tree";          // + "_0".."_3" (3 = birch, Phase 4A)
inline constexpr const char* kTreeTrunk = "environment/tree_trunk";
inline constexpr const char* kBush = "environment/bush";          // + "_0".."_2"
inline constexpr const char* kRock = "environment/rock";          // + "_0".."_2"
inline constexpr const char* kGrass = "environment/grass";        // + "_0".."_2"
inline constexpr const char* kFlower = "environment/flower";      // + "_0".."_2"
inline constexpr const char* kPebble = "environment/pebble";      // + "_0".."_1"
inline constexpr const char* kLeaf = "environment/ground_leaf";   // + "_0".."_2"
inline constexpr const char* kLog = "environment/log";            // + "_0".."_1"
// Phase 4A - Verdant Forest decoration
inline constexpr const char* kTreeTrunkBirch = "environment/tree_trunk_birch";
inline constexpr const char* kBerryBush = "environment/berry_bush";      // + "_0".."_1"
inline constexpr const char* kReed = "environment/reed";                 // + "_0".."_2"
inline constexpr const char* kLilyPad = "environment/lily_pad";          // + "_0".."_1"
inline constexpr const char* kFallingLeaf = "effects/falling_leaf";      // + "_0".."_1"
inline constexpr const char* kButterflyWing = "effects/butterfly_wing";  // + "_0".."_2"
inline constexpr const char* kButterflyBody = "effects/butterfly_body";

// Tools: one sprite per tool and tier, e.g. "equipment/axe_2" = Iron Axe.
inline constexpr const char* kSword = "equipment/sword";
inline constexpr const char* kAxe = "equipment/axe";
inline constexpr const char* kPickaxe = "equipment/pickaxe";

inline constexpr const char* kIconWood = "icons/wood";
inline constexpr const char* kIconStone = "icons/stone";
inline constexpr const char* kIconGold = "icons/gold";
inline constexpr const char* kIconShard = "icons/elemental_shard";
inline constexpr const char* kIconCore = "icons/boss_core";

inline constexpr const char* kPlayerBody = "player/body";
inline constexpr const char* kPlayerHandLeft = "player/hand_left";
inline constexpr const char* kPlayerHandRight = "player/hand_right";

// Logical radius each piece of art was designed for (world units).
inline constexpr float kTreeRadius = 100.0f;
inline constexpr float kTrunkRadius = 30.0f;
inline constexpr float kBushRadius = 40.0f;
inline constexpr float kRockRadius = 50.0f;
inline constexpr float kGrassRadius = 20.0f;
inline constexpr float kFlowerRadius = 10.0f;
inline constexpr float kPebbleRadius = 10.0f;
inline constexpr float kLeafRadius = 60.0f;
inline constexpr float kPlayerBodyRadius = 34.0f;
inline constexpr float kHandRadius = 12.0f;
inline constexpr float kSoftRadius = 64.0f;
inline constexpr float kLogRadius = 30.0f;
inline constexpr float kReedRadius = 24.0f;
inline constexpr float kLilyRadius = 20.0f;
inline constexpr float kFallingLeafRadius = 8.0f;
inline constexpr float kIconRadius = 16.0f;
// Tool art is drawn pointing along +X with the grip as pivot; baseRadius = half its length.
inline constexpr float kSwordLength = 80.0f;
inline constexpr float kAxeLength = 72.0f;
inline constexpr float kPickaxeLength = 72.0f;

std::string Variant(const char* base, int variant);
std::string ToolSpriteId(ToolKind kind, int tier);  // empty for bare hands

}  // namespace sprites

// Registers every Phase 1 procedural sprite with the asset manager.
void RegisterProceduralArt(AssetManager& assets, const GreenForestConfig& forest, const EquipmentConfig& equipment);

}  // namespace elymon
