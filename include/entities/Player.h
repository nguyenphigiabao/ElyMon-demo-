#pragma once

#include <string>

#include "combat/StatusEffects.h"
#include "core/Config.h"
#include "core/GameTypes.h"
#include "raylib.h"

namespace elymon {

// Player gameplay state. Pure logic: no drawing happens here.
class Player {
public:
    void Reset(const PlayerConfig& config, const ProgressionConfig& progression, Vector2 spawn);

    // moveInput is a normalized direction (or zero); aimWorld is the mouse in world space.
    void Update(float dt, Vector2 moveInput, Vector2 aimWorld);

    Vector2 Position() const { return position_; }
    void SetPosition(Vector2 position) { position_ = position; }
    Vector2 Velocity() const { return velocity_; }
    float Radius() const { return radius_; }
    float Facing() const { return facing_; }  // radians, 0 = +X
    float MoveSpeed() const { return moveSpeed_ * status_.MoveMultiplier(); }
    float BaseMoveSpeed() const { return moveSpeed_; }

    const std::string& Name() const { return name_; }

    // --- Progression (GAME_DESIGN.md section 6) ---
    int Level() const { return level_; }
    int MaxLevel() const { return progression_.maxLevel; }
    bool IsMaxLevel() const { return level_ >= progression_.maxLevel; }
    int Experience() const { return experience_; }
    int ExperienceToNextLevel() const;           // 0 at max level
    int AddExperience(int amount);               // returns the number of levels gained
    void SetLevel(int level);                    // used by saves / dev tools; keeps HP ratio
    // Demo save: exact level, EXP (kept below the next level) and HP (0 only when `dead`).
    void RestoreProgress(int level, int experience, float hp, bool dead);

    float Hp() const { return hp_; }
    float MaxHp() const;
    bool IsFullHealth() const { return hp_ >= MaxHp() - 0.01f; }
    // Returns the HP actually restored (never above Max HP; Decay reduces healing).
    float Heal(float amount);
    // Applies Defense and shields. Non-lethal damage (the sparring dummy) stops at 1 HP; lethal
    // damage (wild animals, Phase 4B) can bring HP to 0, which GameSession turns into death.
    float TakeDamage(float rawDamage, bool lethal = false);
    bool IsDead() const { return hp_ <= 0.0f; }
    void Revive();  // full HP, statuses cleared (respawn)
    StatusEffects& Status() { return status_; }
    const StatusEffects& Status() const { return status_; }
    float AttackBonus() const;                   // level bonus added to the tool's damage
    float Defense() const;
    float AttackSpeed() const;                   // multiplier on tool swing rate

    Inventory& Items() { return inventory_; }
    const Inventory& Items() const { return inventory_; }

    // --- Tool swing (shared by gathering now and combat in Phase 4) ---
    bool IsSwinging() const { return swingDuration_ > 0.0f; }
    float SwingProgress() const;                 // 0..1 while swinging, 0 otherwise
    int SwingCount() const { return swingCount_; }  // alternates punching hands
    void StartSwing(float duration, float impactTime);
    bool ConsumeImpact();                        // true once per swing at the impact moment

    // Animation inputs for the renderer.
    float AnimTime() const { return animTime_; }
    float WalkPhase() const { return walkPhase_; }
    float MoveBlend() const { return moveBlend_; }  // 0 idle .. 1 walking

private:
    void ApplyLevelStats(float previousMaxHp);

    ProgressionConfig progression_;
    std::string name_ = "Explorer";
    Vector2 position_{0.0f, 0.0f};
    Vector2 velocity_{0.0f, 0.0f};
    float radius_ = 34.0f;
    float moveSpeed_ = 280.0f;
    float acceleration_ = 16.0f;
    float facing_ = 0.0f;

    float baseMaxHp_ = 100.0f;
    int level_ = 1;
    int experience_ = 0;
    float hp_ = 100.0f;
    Inventory inventory_;

    StatusEffects status_;
    float swingTime_ = 0.0f;
    float swingDuration_ = 0.0f;
    float swingImpact_ = 0.5f;
    bool impactPending_ = false;
    int swingCount_ = 0;

    float animTime_ = 0.0f;
    float walkPhase_ = 0.0f;
    float moveBlend_ = 0.0f;
};

}  // namespace elymon
