#pragma once

#include <array>
#include <random>
#include <string>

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
        int selectItem = -1;         // HeldItem index chosen this frame, or -1
        bool commandPressed = false; // right mouse button
        bool recallPressed = false;  // Space
        std::array<bool, kSkillSlotCount> skillPressed{};
        std::array<bool, kSkillSlotCount> skillReleased{};
        bool ctrlDown = false;
        CastMode castMode = CastMode::Indicator;
    };

    void Init(const GameConfig& config, const EquipmentConfig& equipment, const PetDatabase* pets, World& world,
              AudioSystem* audio);
    // New Game: bare hands, a free Apple Crossbow and the chosen starter pet at Level 1.
    void StartNewRun(World& world, const std::string& starterPetId = {}, const std::string& playerName = {});
    void Update(float dt, const FrameInput& input, World& world);

    CraftResult Craft(ToolKind kind);
    bool SelectItem(HeldItem item);
    bool SelectTool(ToolKind kind) { return SelectItem(ItemOf(kind)); }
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
    void DevVfxDemo(Vector2 where);      // foundation demo burst (shockwave, glow, sparks, smoke, sound)
    void DevCast(SkillSlot slot, Vector2 aim) { TryCast(slot, aim); }   // VFX Lab screenshots
    void DevAttack(int unitId) { petController_.CommandAttack(pet_, unitId); }
    // Tests: copies every sound cue the session sends to the mixer (one vector per frame).
    void DevTapSounds(std::vector<std::vector<SoundCue>>* tap) { soundTap_ = tap; }
    // VFX Lab: petrify a unit directly (preview of the Petrify status look and sounds).
    void DevPetrify(int unitId, float seconds);
    void DevFreeze(int unitId, float seconds);

    // Stops every in-world sound at once (new run, back to the main menu).
    void SilenceWorld();

    // Named sound through the mixer (skills, impacts); positional by default.
    void PlaySfx(const std::string& name, Vector2 where, SoundPriority priority = SoundPriority::Skill,
                 float volume = 1.0f, float minInterval = 0.0f);

private:
    void PerformImpact(World& world);
    void OnLevelsGained(int gained, int previousTier);
    void OnPetLevelsGained(int gained, int previousPoints);
    void HandleItems(const FrameInput& input);
    void HandlePetInput(const FrameInput& input);
    void TryCast(SkillSlot slot, Vector2 aim);
    void FeedPet();
    void Deny(const std::string& message, float cooldown = 1.2f);
    void Play(SoundId sound, float volume = 1.0f);
    void UpdateSoundLoops(float dt);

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
    Pet pet_;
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
};

}  // namespace elymon
