#pragma once

#include <array>
#include <string>
#include <vector>

#include "core/GameTypes.h"
#include "raylib.h"
#include "world/Building.h"

// Gameplay / engine tuning values loaded from data/balance.json.
// Every field has a sensible default so the game still runs if the file is
// missing or partially invalid.
namespace elymon {

struct WindowConfig {
    std::string title = "ELYMON";
    int width = 1920;
    int height = 1080;
    int minWidth = 1024;
    int minHeight = 576;
    int targetFps = 144;
    bool vsync = true;
    bool msaa = true;
    bool startFullscreen = false;
    float maxFrameTime = 0.05f;  // clamp for long frames (window drag, breakpoints)
    // Dev (--monitor): which screen opens the window. Empty = where the OS puts it (primary).
    // "laptop" = the built-in panel (smallest physical screen), "primary", or a monitor index.
    std::string monitor;
};

struct CameraConfig {
    float smoothing = 7.5f;          // higher = snappier follow
    float baseZoom = 1.15f;
    float referenceHeight = 1080.0f; // world units visible vertically at zoom 1
    float boundsMargin = 260.0f;     // how far past the world edge the camera may look
    float menuDriftSpeed = 0.06f;
};

struct PlayerConfig {
    std::string defaultName = "Explorer";
    float radius = 34.0f;
    float moveSpeed = 280.0f;
    float acceleration = 16.0f;
    float baseMaxHp = 100.0f;
    int startLevel = 1;
};

struct PropRange {
    int count = 0;
    float minRadius = 10.0f;
    float maxRadius = 20.0f;
};

struct GreenForestConfig {
    Color groundColor{75, 124, 53, 255};
    Color outsideColor{46, 82, 36, 255};
    Color borderColor{36, 64, 28, 255};
    Color lightPatchColor{96, 150, 66, 255};
    Color darkPatchColor{58, 102, 42, 255};
    Color leafDecalColor{98, 148, 66, 255};

    PropRange trees{175, 105.0f, 165.0f};
    PropRange rocks{150, 32.0f, 64.0f};
    PropRange bushes{400, 26.0f, 44.0f};
    PropRange grassTufts{2400, 12.0f, 22.0f};
    PropRange flowers{820, 7.0f, 11.0f};
    PropRange pebbles{520, 5.0f, 10.0f};
    PropRange leafDecals{1300, 34.0f, 72.0f};
    PropRange groundPatches{0, 240.0f, 520.0f};
    PropRange logs{70, 34.0f, 46.0f};
    int spawnLogs = 5;                 // extra logs close to the spawn for the first minutes
    // Phase 4A decoration (no gameplay): shore reeds, lily pads, berry bushes (gatherable from 4C),
    // and the dense canopies past the edge of the playable forest.
    PropRange reeds{360, 16.0f, 26.0f};
    PropRange lilyPads{120, 14.0f, 24.0f};
    PropRange berryBushes{90, 30.0f, 40.0f};
    PropRange wallTrees{1300, 120.0f, 175.0f};

    float treeTrunkColliderRatio = 0.26f;
    float rockColliderRatio = 0.9f;
    float logColliderRatio = 0.55f;
    float canopyFadeAlpha = 0.42f;
    float leafDecalAlpha = 0.5f;
    float patchAlpha = 0.35f;
};

// Test area near the spawn with targets for trying pet skills (Phase 3).
struct TrainingGroundConfig {
    bool enabled = true;
    float offsetX = 760.0f;          // from the spawn point
    float offsetY = 0.0f;
    float radius = 320.0f;           // kept free of trees, rocks and bushes
    int dummies = 3;
    int movingTargets = 2;
    int sparringDummies = 1;
    float dummyHp = 600.0f;
    float dummyDefense = 0.0f;
    float movingTargetHp = 400.0f;
    float movingTargetSpeed = 110.0f;
    float sparringDamage = 6.0f;     // hits the player, to try healing and shields
    float sparringInterval = 2.5f;
    float sparringRange = 95.0f;
    float respawnSeconds = 2.5f;
};

// Phase 4A: terrain of the big world (biome field, Verdant Forest outline, water, paths).
// Everything is generated from the world seed; see docs/PHASE_4_PLAN.md section 9.
struct TerrainConfig {
    float cellSize = 32.0f;          // terrain sample spacing (world units)
    float verdantRadius = 3700.0f;   // mean radius of the playable Verdant Forest around the spawn
    float edgeWobble = 0.14f;        // outline variation (fraction of the radius)
    float frontierBand = 560.0f;     // depth of the dense forest drawn past the edge
    int lakeCount = 3;
    float lakeMinRadius = 280.0f;
    float lakeMaxRadius = 470.0f;
    float lakeMinSpawnDistance = 1350.0f;
    float riverWidth = 150.0f;       // full width; it varies by +/- riverWidthVariation
    float riverWidthVariation = 0.25f;
    int fordCount = 3;               // shallow crossings of the river
    float fordRadius = 120.0f;
    float shallowDepth = 30.0f;      // water closer than this to the shore can be walked through
    float pathWidth = 54.0f;
    float forestScale = 1100.0f;     // size of groves and meadows
    float spawnMeadowRadius = 900.0f;  // fewer trees right around the spawn
    // Ground colours (the ground shader blends them; see render/TerrainRenderer).
    Color meadowLight{104, 160, 70, 255};
    Color meadow{78, 128, 55, 255};
    Color meadowDark{62, 108, 46, 255};
    Color groveFloor{52, 92, 42, 255};
    Color dirt{176, 136, 84, 255};
    Color dirtDark{132, 98, 60, 255};
    Color shore{202, 178, 118, 255};
    Color waterShallow{118, 214, 216, 255};
    Color waterMid{64, 172, 204, 255};
    Color waterDeep{40, 120, 182, 255};
    Color foam{236, 252, 250, 255};
    Color frontier{30, 58, 30, 255};
};

// Phase 4A: Dynamic Biome Rotation (owner decision 2026-11-29). World time only: it does not run
// in menus, while paused or with the game closed.
struct BiomeRotationConfig {
    bool enabled = true;
    float intervalSeconds = 720.0f;   // 12 minutes between shifts
    float warningSeconds = 60.0f;     // "The world is about to shift!"
    float transitionSeconds = 6.0f;   // the shift itself (5-8 s)
};

struct WorldConfig {
    float width = 14400.0f;
    float height = 14400.0f;
    unsigned int seed = 20261126u;
    float spawnClearRadius = 420.0f;
    float gridCellSize = 256.0f;
    int placementAttempts = 40;
    float propPadding = 14.0f;
    float edgeMargin = 60.0f;
    GreenForestConfig greenForest;
    TrainingGroundConfig training;
    TerrainConfig terrain;
    float sceneryDensity = 1.0f;  // Phase 4A-2: multiplies every outer-biome scenery count
    BiomeRotationConfig rotation;
};

// EXP curve and per-level stat growth (GAME_DESIGN.md section 6).
struct ProgressionConfig {
    int maxLevel = 50;
    float expBase = 100.0f;      // EXPRequired = round(expBase * pow(Level, expExponent))
    float expExponent = 1.5f;
    float hpPerLevel = 10.0f;
    float attackPerLevel = 1.0f;
    float defensePerLevel = 1.0f;
    float baseAttack = 0.0f;     // added on top of the equipped tool's damage
    float baseDefense = 2.0f;
    float baseAttackSpeed = 1.0f;  // multiplier on every tool's swings per second
};

// One kind of gatherable node (tree, fallen log, rock).
struct ResourceNodeConfig {
    int maxDurability = 10;       // successful hits before the node is used up
    float rewardMultiplier = 1.0f;  // resources per hit = tool gathering x multiplier
    float expPerUnit = 3.0f;      // EXP for every resource unit gathered
    int goldOnDeplete = 4;
    float respawnSeconds = 45.0f;
};

struct ResourcesConfig {
    ResourceNodeConfig tree{10, 1.0f, 3.0f, 4, 45.0f};
    ResourceNodeConfig log{4, 1.0f, 3.0f, 2, 30.0f};
    ResourceNodeConfig rock{12, 1.0f, 5.0f, 6, 60.0f};
    float respawnClearance = 24.0f;  // a node only respawns when nobody stands on it
};

// Apple and Apple Crossbow (Design Update 1, sections 1-2).
struct ItemsConfig {
    float appleDropChance = 0.2f;   // per successful hit on a standing tree
    int appleHeal = 15;
    int appleMaxStack = 999;
    float appleCooldown = 1.0f;
    float feederCooldown = 1.5f;
    float feederRange = 650.0f;
    float feederProjectileSpeed = 780.0f;
    int feedHeal = 15;
    int feedExp = 25;
    // Phase 4C-1
    int meatHeal = 30;             // eating Meat (shares the Apple cooldown)
    int bowMinLevel = 5;
    int bowWood = 40;
    int bowStone = 15;
    int arrowWood = 10;            // one craft = arrowYield Arrows
    int arrowStone = 2;
    int arrowYield = 10;
    float bowDrawTime = 0.6f;      // seconds to a full draw
    float bowMinDamage = 10.0f;    // + player Attack Bonus
    float bowMaxDamage = 22.0f;
    float bowRange = 700.0f;
    float bowCooldown = 0.8f;
    float arrowSpeed = 1150.0f;
    float bagLifetime = 600.0f;    // a loot bag on the ground disappears after 10 minutes
};

// Pet progression, skill points and AI tuning (GAME_DESIGN.md sections 9, 14-16 and Design Update 1).
struct PetRulesConfig {
    int maxLevel = 50;
    float expBase = 100.0f;
    float expExponent = 1.5f;
    int mythicalLevel = 40;
    int awakenedLevel = 20;
    float postMythicalBonus = 0.25f;  // extra HP/ATK/DEF reached at max level
    std::vector<int> skillPointLevels{1, 3, 5, 7, 10, 12, 15, 17, 20, 22, 25, 27, 30, 33, 36, 40, 45, 50};
    std::array<std::vector<int>, 4> rankLevels{std::vector<int>{1, 10, 20, 30, 40}, std::vector<int>{5, 12, 22, 32, 42},
                                               std::vector<int>{10, 15, 25, 35, 45}, std::vector<int>{10, 25, 40}};
    // R (Ultimate) ranks at Lv 10 / 25 / 40 for every form; Mythical evolution is not required (owner, 3.5H-D).
    float respawnSeconds = 75.0f;
    float followDistance = 110.0f;
    float leashDistance = 1100.0f;
    float catchUpDistance = 420.0f;
    float catchUpMultiplier = 1.45f;
    float stuckTeleportSeconds = 3.0f;
    float castTime = 0.18f;
    float dashSpeed = 1500.0f;
    float bodyRadiusScale = 1.0f;

    int MaxRank(int slot) const { return static_cast<int>(rankLevels[static_cast<std::size_t>(slot)].size()); }
};

struct UIConfig {
    float baseScale = 1.0f;
    float controlsHintSeconds = 10.0f;
    bool showFps = true;
};

struct GameConfig {
    int version = 1;
    WindowConfig window;
    CameraConfig camera;
    PlayerConfig player;
    WorldConfig world;
    ProgressionConfig progression;
    ResourcesConfig resources;
    ItemsConfig items;
    PetRulesConfig pets;
    UIConfig ui;
    BuildingsConfig buildings = BuildingsConfig::Defaults();
};

// ---------------------------------------------------------------------------
// Equipment (data/equipment.json, GAME_DESIGN.md section 7)
// ---------------------------------------------------------------------------
struct TierConfig {
    std::string name = "Wooden";
    int minLevel = 1;
    Color color{192, 138, 82, 255};
};

struct ToolConfig {
    std::string name = "Tool";
    std::string description;
    int recipeWood = 0;             // 0 = cannot be crafted (bare hands)
    float swingsPerSecond = 2.0f;
    float reach = 40.0f;            // distance from the player's edge to the hit centre
    float hitRadius = 30.0f;
    float impactTime = 0.45f;       // moment of the hit, as a fraction of the swing
    std::array<float, kTierCount> damage{};
    std::array<float, kTierCount> woodGathering{};
    std::array<float, kTierCount> stoneGathering{};
};

struct EquipmentConfig {
    int version = 1;
    std::array<TierConfig, kTierCount> tiers;
    std::array<ToolConfig, kToolCount> tools;  // indexed by ToolKind

    static EquipmentConfig Defaults();
    const ToolConfig& Tool(ToolKind kind) const { return tools[static_cast<std::size_t>(kind)]; }
};

// Parses "#RRGGBB" or "#RRGGBBAA". Returns false (and leaves `out` untouched) on error.
bool ParseHexColor(const std::string& text, Color& out);

// Loads `path` into `config`. Missing keys keep their defaults. Returns false when
// the file is missing or is not valid JSON (config then stays at defaults).
bool LoadGameConfig(const std::string& path, GameConfig& config);

// Clamps values to safe ranges (no negative counts, sizes, speeds...).
void ValidateGameConfig(GameConfig& config);

// Loads data/equipment.json on top of EquipmentConfig::Defaults().
bool LoadEquipmentConfig(const std::string& path, EquipmentConfig& config);
void ValidateEquipmentConfig(EquipmentConfig& config);

// Loads data/buildings.json on top of BuildingsConfig::Defaults().
bool LoadBuildingsConfig(const std::string& path, BuildingsConfig& config);
void ValidateBuildingsConfig(BuildingsConfig& config);

// EXP needed to go from `level` to `level + 1`.
int ExpRequiredForLevel(const ProgressionConfig& progression, int level);

}  // namespace elymon
