#pragma once

#include <array>
#include <string>
#include <vector>

#include "combat/HitPayload.h"
#include "combat/StatusEffects.h"
#include "core/Config.h"
#include "core/GameTypes.h"
#include "data/PetDatabase.h"
#include "raylib.h"

namespace elymon {

// GAME_DESIGN.md section 15.
enum class PetState { Idle, Follow, MoveToPosition, AttackTarget, Casting, Return, KnockedOut };
const char* PetStateName(PetState state);

enum class EvolutionStage { Basic, Awakened, Mythical };

enum class UpgradeBlock { None, NoSkill, NoPoints, MaxRank, LevelTooLow };  // R no longer needs Mythical (Phase 3.5H-D)

// One pet. Every species uses this class; they differ only through PetData / SkillData.
class Pet {
public:
    void Init(const PetData* data, const PetRulesConfig& rules, int level = 1);
    const PetData* Data() const { return data_; }
    bool Valid() const { return data_ != nullptr; }

    // --- Stats (section 14): Level 1 -> 40 linear towards the Mythical stats, then +25% HP/ATK/DEF by 50.
    float BaseStat(float PetStats::*field) const;
    float MaxHp() const;
    float Attack() const;
    float Defense() const;          // includes Fortify / Decay
    float MoveSpeed() const;        // includes Chill / Haste / CC
    float AttackSpeed() const;      // includes Overcharge
    float AttackRange() const;
    float Radius() const { return data_ != nullptr ? data_->radius : 28.0f; }
    EvolutionStage Stage() const;
    const char* StageName() const;

    // --- Progression (Design Update 1, section 3)
    int Level() const { return level_; }
    int Experience() const { return experience_; }
    int ExperienceToNextLevel() const;  // 0 at max level
    bool IsMaxLevel() const { return level_ >= rules_.maxLevel; }
    int AddExperience(int amount);      // returns levels gained; keeps the HP ratio
    void SetLevel(int level);
    // Demo save: EXP, skill ranks (re-applied through the normal upgrade rules, so a save never holds
    // more ranks than the level allows), HP, and the knock-out timer when `knockedOutFor` > 0.
    // Returns how many saved ranks could not be applied (0 for a consistent save).
    int RestoreProgress(int experience, const std::array<int, kSkillSlotCount>& ranks, float hp, float knockedOutFor);

    // --- Skill points (Design Update 1, section 5)
    int SkillRank(SkillSlot slot) const { return ranks_[static_cast<std::size_t>(slot)]; }
    int MaxRank(SkillSlot slot) const;
    int SkillPointsEarned() const;
    int AvailableSkillPoints() const;
    int NextRankLevel(SkillSlot slot) const;  // level needed for the next rank, 0 when maxed
    UpgradeBlock CanUpgrade(SkillSlot slot) const;
    bool Upgrade(SkillSlot slot);
    const std::string& SkillId(SkillSlot slot) const;

    // --- Cooldowns (rank-ups never reset them)
    float CooldownRemaining(SkillSlot slot) const { return cooldowns_[static_cast<std::size_t>(slot)]; }
    float CooldownTotal(SkillSlot slot) const { return cooldownTotals_[static_cast<std::size_t>(slot)]; }
    void StartCooldown(SkillSlot slot, float seconds);
    void TickCooldowns(float dt);

    // --- Health
    float Hp() const { return hp_; }
    float Heal(float amount);          // returns HP restored
    float TakeDamage(float rawDamage); // Defense + shield; may knock the pet out
    bool IsKnockedOut() const { return state == PetState::KnockedOut; }
    void KnockOut(float respawnSeconds);
    void Revive();

    StatusEffects status;

    // --- Runtime state driven by the PetController (kept public on purpose: plain data).
    PetState state = PetState::Follow;
    PetState resumeState = PetState::Follow;
    Vector2 position{0.0f, 0.0f};
    Vector2 velocity{0.0f, 0.0f};
    Vector2 moveTarget{0.0f, 0.0f};
    float facing = 0.0f;
    int targetUnit = -1;
    bool holdPosition = false;  // stay at a commanded spot instead of following
    float attackTimer = 0.0f;
    float castTimer = 0.0f;
    float respawnTimer = 0.0f;
    // Dash
    bool dashing = false;
    Vector2 dashDirection{1.0f, 0.0f};
    float dashRemaining = 0.0f;
    HitPayload dashPayload;
    float dashPathWidth = 40.0f;
    float dashTrailDps = 0.0f;       // Blazing Dash leaves fire behind
    float dashTrailDuration = 0.0f;
    float dashTrailAccum = 0.0f;
    std::vector<int> dashHits;
    // Ultimate charge (Phase 3.5H-D): the skill fires when chargeRemaining reaches 0.
    int chargeSlot = -1;           // SkillSlot being charged, -1 = none
    float chargeRemaining = 0.0f;
    float chargeTotal = 0.0f;
    Vector2 chargeAim{0.0f, 0.0f}; // locked when the charge starts
    Vector2 chargeDirection{1.0f, 0.0f}; // straight projectile Ultimates lock direction
    float chargeFx = 0.0f;         // visual emitter accumulators (charge / dash trail)
    float dashFx = 0.0f;
    bool Charging() const { return chargeSlot >= 0; }
    // Movement helpers
    float stuckTimer = 0.0f;
    float sidestepTimer = 0.0f;
    float sidestepSign = 1.0f;
    float lastGoalDistance = 0.0f;
    // Animation
    float animTime = 0.0f;
    float attackAnim = 0.0f;   // 1 -> 0 after a basic attack
    float castAnim = 0.0f;     // 1 -> 0 after a skill
    float levelUpGlow = 0.0f;

private:
    const PetData* data_ = nullptr;
    PetRulesConfig rules_;
    int level_ = 1;
    int experience_ = 0;
    float hp_ = 1.0f;
    std::array<int, kSkillSlotCount> ranks_{};
    std::array<float, kSkillSlotCount> cooldowns_{};
    std::array<float, kSkillSlotCount> cooldownTotals_{};
};

}  // namespace elymon
