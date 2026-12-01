#pragma once

#include <array>
#include <future>
#include <random>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "core/Config.h"
#include "core/GameTypes.h"
#include "data/PetDatabase.h"
#include "entities/Pet.h"
#include "entities/Player.h"
#include "systems/AudioSystem.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"
#include "systems/EquipmentSystem.h"
#include "systems/Notifications.h"
#include "systems/PetController.h"
#include "systems/ResourceSystem.h"
#include "systems/SkillSystem.h"
#include "systems/UnitSystem.h"
#include "systems/WildlifeSystem.h"
#include "world/CollisionSystem.h"

namespace elymon {

class World;

enum class CastMode { Indicator, Instant };  // Settings: Quick Cast with Indicator / Instant Quick Cast

// Everything that belongs to one play-through: the player, their tools and items,
// the active pet, training targets, resource nodes and in-world feedback.
class GameSession {
public:
    struct FrameInput {
        Vector2 move{0.0f, 0.0f};
        Vector2 aimWorld{0.0f, 0.0f};
        bool useHeld = false;        // left mouse button held (tools)
        bool usePressed = false;     // left mouse button pressed this frame (Apple, Feeder)
        int selectItem = -1;         // hotbar slot (0-8, keys 1-9) chosen this frame, or -1
        bool commandPressed = false; // right mouse button
        bool recallPressed = false;  // Space
        std::array<bool, kSkillSlotCount> skillPressed{};
        std::array<bool, kSkillSlotCount> skillReleased{};
        bool cancelBowDraw = false;  // building and storage consume the mouse
        bool ctrlDown = false;
        CastMode castMode = CastMode::Indicator;
    };

    void Init(const GameConfig& config, const EquipmentConfig& equipment, const PetDatabase* pets, World& world,
              AudioSystem* audio);
    // Phase 4B: wild animals (call before Init / StartNewRun; null = no wildlife, e.g. older tests).
    void SetWildlife(const WildlifeDatabase* db) { wildlife_.Init(db); }
    const WildlifeSystem& Wildlife() const { return wildlife_; }

    // --- Phase 4B: Player Death & Respawn (PHASE_4_PLAN section 14.1) ---
    struct DeathReport {
        int level = 1;                    // what the player had when they died (all of it is lost)
        int experience = 0;
        Inventory items;
        std::vector<std::string> tools;   // crafted tools that were lost
        std::string killer;               // "Wolf", ...
        std::string petName;              // kept
        int petLevel = 0;
        bool petKnockedOut = false;
        int discoveredBiomes = 0;         // world progress (kept)
    };
    bool PlayerDead() const { return dead_; }
    const DeathReport& LastDeath() const { return death_; }
    int Deaths() const { return deaths_; }
    // Back at the camp with full HP and the starter items; the penalty was applied once at death.
    void Respawn(World& world);
    float RespawnProtection() const { return protection_; }

    // --- Demo Save System (Phase 4C-3, docs/SAVE_SYSTEM.md; src/core/SessionSave.cpp) ---
    // The whole play-through as JSON: player, inventory, pet, buildings + chests + windmills, loot
    // bags, rotation, exploration and the death state (always after the death penalty).
    nlohmann::json CaptureSave(const World& world) const;
    // Validates everything first and only then replaces the current run (a bad save never half-loads).
    // Wild animals start fresh; a save made mid-shift resumes on the finished layout.
    bool RestoreSave(const nlohmann::json& data, World& world, std::string* error = nullptr);
    static std::uint32_t SavedWorldSeed(const nlohmann::json& data);  // 0 when absent
    // Tests / screenshots: dies at once (penalty and Death Screen as usual). `sample`: first a Level 8
    // explorer with resources and two tools, killed by a Wolf (a filled-in Death Screen).
    void DevKillPlayer(bool sample = false);
    int DevSpawnWild(const std::string& speciesId, Vector2 at);
    void DevSampleItems();  // screenshots: Lv 6, three tools, a Bow + Arrows, food and animal materials
    void DevDamageWild(int unitId, float damage, bool byPlayer);  // tests: a hit as if from the player / pet
    void DevClearWildlife();  // tests: no nests, no animals (isolated AI checks)
    void RebuildWildlife(World& world);  // fresh nests for the current layout (dev jumps)
    // New Game: bare hands, a free Apple Crossbow and the chosen starter pet at Level 1.
    void StartNewRun(World& world, const std::string& starterPetId = {}, const std::string& playerName = {});
    void Update(float dt, const FrameInput& input, World& world);

    const char* PlacementIssue(const World& world, BuildingKind kind, Vector2 position) const;
    bool PlaceBuilding(World& world, BuildingKind kind, Vector2 position);
    bool RemoveBuilding(World& world, int id);
    int NearbyChest(const World& world) const;
    void TransferChest(World& world, int id, bool deposit, int slot);
    CraftResult Craft(ToolKind kind);
    // Phase 4C-1: Bow and Arrows (Crafting menu).
    CraftResult CraftItem(ItemId item);
    bool CanCraftItem(ItemId item) const;
    // Hotbar: slot 0-8 in hand. Empty slot or a material = bare hands. Slots 1-3 of tools not crafted yet
    // are locked hints (Q7): selecting one explains how to craft it.
    bool SelectSlot(int slot);
    int SelectedSlot() const { return selectedSlot_; }
    bool SelectTool(ToolKind kind);
    // Inventory screen operations (they keep the hand in sync).
    void InventoryMove(int from, int to);
    void InventoryQuickMove(int from);
    void InventorySplit(int from);
    void InventorySort();
    // Gives items to the player; what does not fit drops as a loot bag at `where` (Q6).
    void GiveItem(ItemId item, int amount, Vector2 where, bool showText = true);

    struct LootBag {
        Vector2 position{0.0f, 0.0f};
        std::vector<ItemStack> items;
        float life = 600.0f;
        float pickupDelay = 1.0f;  // a fresh bag waits a moment (and until the player has room)
        float bob = 0.0f;
    };
    const std::vector<LootBag>& Bags() const { return bags_; }
    struct ArrowShot {
        Vector2 position{0.0f, 0.0f};
        Vector2 velocity{0.0f, 0.0f};
        float travelled = 0.0f;
        float range = 700.0f;
        float damage = 10.0f;
        float stuck = -1.0f;  // >= 0: stuck in the ground / a tree, fading out
    };
    const std::vector<ArrowShot>& Arrows() const { return arrows_; }
    float BowDraw() const { return bowDraw_; }       // 0..1 while drawing
    float BowCooldown() const { return bowCooldown_; }
    bool UpgradeSkill(SkillSlot slot);  // spends a Skill Point (Ctrl+Q/E/F/R or the + button)

    // Skill aiming (Quick Cast with Indicator).
    bool IsAiming() const { return aimingSlot_ >= 0; }
    int AimingSlot() const { return aimingSlot_; }
    Vector2 AimPoint() const { return aimPoint_; }
    void CancelAim() { aimingSlot_ = -1; }

    Player& GetPlayer() { return player_; }
    const Player& GetPlayer() const { return player_; }
    const EquipmentSystem& Equipment() const { return equipment_; }
    const ResourceSystem& Resources() const { return resources_; }
    const EffectsSystem& Effects() const { return effects_; }
    void SetVfxQuality(int level) { effects_.SetQuality(level); }
    float TakeShakeTrauma() { return effects_.TakeShake(); }  // camera shake requests (visual only)
    const NotificationFeed& Notifications() const { return notifications_; }
    NotificationFeed& Notifications() { return notifications_; }
    const CollisionResult& LastCollision() const { return lastCollision_; }
    const UnitSystem& Units() const { return units_; }
    const CombatSystem& Combat() const { return combat_; }
    const SkillSystem& Skills() const { return skills_; }
    const PetController& PetAI() const { return petController_; }
    const PetDatabase* PetDb() const { return petDb_; }
    const ItemsConfig& Items() const { return config_.items; }
    const PetRulesConfig& PetRules() const { return config_.pets; }

    bool HasPet() const { return pet_.Valid(); }
    Pet& ActivePet() { return pet_; }
    const Pet& ActivePet() const { return pet_; }

    int CurrentTier() const { return equipment_.TierIndexForLevel(player_.Level()); }
    ToolStats SelectedToolStats() const { return equipment_.Stats(equipment_.Selected(), player_.Level()); }
    float AppleCooldown() const { return appleCooldown_; }
    float FeederCooldown() const { return feederCooldown_; }
    float EatAnim() const { return eatAnim_; }
    float FeederAnim() const { return feederAnim_; }

    // Testing helpers (bound to F6-F10 only in builds with ELYMON_DEV_TOOLS).
    void DevGrantResources(int amount);
    void DevAddLevels(int levels, World& world);
    void DevAddPetLevels(int levels);

    // VFX Lab (--vfx-lab, Phase 3.5H-D): a throw-away run used to preview skills.
    // Pet at `petLevel` with every rank it can learn, player + pet moved next to `where`.
    void DevPrepareLab(int petLevel, Vector2 where, World& world);
    void DevLabTick();                   // unlimited casting: cooldowns cleared, pet kept healthy
    void DevVfxDemo(Vector2 where);
    // --view (Phase 4A screenshots): moves the player (and the pet beside them) to a spot.
    void DevTeleport(Vector2 where, World& world);      // foundation demo burst (shockwave, glow, sparks, smoke, sound)
    void DevCast(SkillSlot slot, Vector2 aim) { TryCast(slot, aim); }   // VFX Lab screenshots
    void DevAttack(int unitId) { petController_.CommandAttack(pet_, unitId); }
    // Tests: copies every sound cue the session sends to the mixer (one vector per frame).
    void DevTapSounds(std::vector<std::vector<SoundCue>>* tap) { soundTap_ = tap; }
    // VFX Lab: petrify a unit directly (preview of the Petrify status look and sounds).
    void DevPetrify(int unitId, float seconds);
    void DevFreeze(int unitId, float seconds);

    // --- Phase 4A: Dynamic Biome Rotation (world time; menus / pause stop it) ---
    enum class ShiftPhase { Calm, Warning, Shifting };
    ShiftPhase RotationPhase() const { return shiftPhase_; }
    float SecondsToShift() const { return shiftTimer_; }        // until the shift starts
    float ShiftProgress() const { return shiftProgress_; }      // 0..1 while shifting
    int RotationIndex() const { return rotationIndex_; }
    bool RotationPaused() const { return rotationPaused_; }
    bool RotationEnabled() const { return config_.world.rotation.enabled; }
    // The prepared next layout (worker thread), once ready; null otherwise. Read-only.
    const std::vector<WorldProp>* PreparedEcology() const { return preparedReady_ ? &prepared_ : nullptr; }
    const BiomeAssignment& PendingAssignment() const { return pendingAssignment_; }
    // Dev tools (ELYMON_DEV_TOOLS builds and launch flags only).
    void DevForceShift(World& world);                 // start the shift now (prepares the layout first)
    void DevResetRotationTimer() { shiftTimer_ = config_.world.rotation.intervalSeconds; shiftPhase_ = ShiftPhase::Calm; }
    void DevToggleRotationPause() { rotationPaused_ = !rotationPaused_; }
    void DevJumpRotation(World& world, int index);    // instant layout `index`, no transition (screenshots)
    void DevSetRotationInterval(float seconds) { config_.world.rotation.intervalSeconds = seconds; shiftTimer_ = std::min(shiftTimer_, seconds); }
    void DevFreezeShift(float progress) { frozenShift_ = progress; }  // hold a shift at this progress (screenshots)

    // Phase 4A-2: exploration (World Map fog and biome discovery). Persistent with saves in 4H.
    static constexpr float kExploreCell = 128.0f;     // world units per fog cell
    static constexpr float kExploreRadius = 1150.0f;  // revealed around the player
    const std::vector<std::uint8_t>& Explored() const { return explored_; }
    int ExploredColumns() const { return exploreCols_; }
    int ExploredRevision() const { return exploreRevision_; }
    bool Discovered(Biome biome) const { return (discovered_ >> static_cast<int>(biome)) & 1u; }

    // Stops every in-world sound at once (new run, back to the main menu).
    void SilenceWorld();

    // Named sound through the mixer (skills, impacts); positional by default.
    void PlaySfx(const std::string& name, Vector2 where, SoundPriority priority = SoundPriority::Skill,
                 float volume = 1.0f, float minInterval = 0.0f, float pitch = 1.0f);

private:
    void PerformImpact(World& world);
    void RefreshHeld();
    void UpdateBow(float dt, const FrameInput& input);
    void UpdateArrows(float dt, World& world);
    void UpdateBags(float dt);
    void EatFood(ItemId food, int heal);
    void GiveStarterItems();
    bool HitWildAnimal(Vector2 hitCenter, const ToolStats& stats);
    void HandleWildDeaths();
    void RewardKill(const UnitSystem::Death& death);
    void Die();
    void OnLevelsGained(int gained, int previousTier);
    void OnPetLevelsGained(int gained, int previousPoints);
    void HandleItems(const FrameInput& input);
    void HandlePetInput(const FrameInput& input);
    void TryCast(SkillSlot slot, Vector2 aim);
    void FeedPet();
    void Deny(const std::string& message, float cooldown = 1.2f);
    void Play(SoundId sound, float volume = 1.0f);
    void UpdateSoundLoops(float dt);
    void UpdateExploration(const World& world);
    void UpdateRotation(float dt, World& world);
    void StartPreparing(const World& world, int index);
    bool CollectPrepared(bool wait);
    void BeginShift(World& world);
    void ApplyRemap(World& world, const std::vector<int>& remap);
    std::vector<ClearCircle> Occupied(const World& world) const;
    void UpdateBuildings(float dt, World& world);
    void DropBuilding(World& world, int id, bool refund);
    int nextBuildingId_ = 1;
    void ResetRotation(World& world);

    // Looping sound beds started by effects (SoundCue::loopSeconds), stopped after their game time.
    struct SoundLoop {
        int handle = 0;
        float remaining = 0.0f;
    };
    std::vector<SoundLoop> soundLoops_;
    std::vector<std::vector<SoundCue>>* soundTap_ = nullptr;  // tests only

    GameConfig config_;
    const PetDatabase* petDb_ = nullptr;
    Player player_;
    EquipmentSystem equipment_;
    ResourceSystem resources_;
    EffectsSystem effects_;
    NotificationFeed notifications_;
    CollisionSystem collision_;
    CollisionResult lastCollision_{};
    UnitSystem units_;
    CombatSystem combat_;
    SkillSystem skills_;
    PetController petController_;
    WildlifeSystem wildlife_;
    Pet pet_;
    bool dead_ = false;
    int selectedSlot_ = 3;
    std::vector<LootBag> bags_;
    std::vector<ArrowShot> arrows_;
    float bowDraw_ = 0.0f;
    float bowCooldown_ = 0.0f;
    bool wasDrawing_ = false;
    float fullDenyTimer_ = 0.0f;
    DeathReport death_;
    int deaths_ = 0;
    float protection_ = 0.0f;
    int lastKiller_ = -1;
    float lastPetSupport_ = -1000.0f;  // UnitSystem clock: the pet last healed / shielded / buffed the player
    AudioSystem* audio_ = nullptr;
    std::mt19937 rng_{20261126u};

    int aimingSlot_ = -1;
    Vector2 aimPoint_{0.0f, 0.0f};
    float denyCooldown_ = 0.0f;
    std::string lastDeny_;
    float appleCooldown_ = 0.0f;
    float feederCooldown_ = 0.0f;
    float eatAnim_ = 0.0f;
    float feederAnim_ = 0.0f;
    bool elementPetBuff_ = false, elementPlayerBuff_ = false;
    float waterRegenFx_ = 0.0f;
    std::vector<std::uint8_t> explored_;
    int exploreCols_ = 0;
    int exploreRows_ = 0;
    int exploreRevision_ = 0;
    int lastExploreCell_ = -1;
    std::uint32_t discovered_ = 0;
    // Biome rotation
    ShiftPhase shiftPhase_ = ShiftPhase::Calm;
    float shiftTimer_ = 720.0f;
    float shiftProgress_ = 0.0f;
    float settleTimer_ = 0.0f;
    float frozenShift_ = -1.0f;
    int rotationIndex_ = 0;
    bool rotationPaused_ = false;
    std::future<std::vector<WorldProp>> preparing_;
    std::vector<WorldProp> prepared_;
    bool preparedReady_ = false;
    int preparedIndex_ = -1;
    BiomeAssignment pendingAssignment_{};
};

}  // namespace elymon
