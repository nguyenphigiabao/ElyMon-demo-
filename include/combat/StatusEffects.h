#pragma once

#include <cstdint>
#include <vector>

#include "raylib.h"

namespace elymon {

// GAME_DESIGN.md section 17.
enum class StatusType : std::uint8_t {
    Burn,          // damage over time
    Inferno,       // enhanced burn (Magma pets, Phase 5)
    Chill,         // movement speed reduction
    Freeze,        // temporary immobilization (no moving, no acting)
    Shock,         // short stun
    Root,          // cannot move, can still act
    Silence,       // cannot use skills
    Poison,        // damage over time, stacks
    Decay,         // reduced healing and defense
    Regeneration,  // HP recovery over time
    Fortify,       // increased defense
    Shield,        // absorbs damage
    Knockback,     // brief displacement (the push itself is applied by the caller)
    Haste,         // increased movement speed
    Overcharge,    // increased attack speed
    Petrify,       // turned to stone: no moving, no acting (hard CC, Cobra Ultimate, Phase 3.5H-D)
    Count
};

const char* StatusName(StatusType type);
Color StatusColor(StatusType type);
bool IsHardCrowdControl(StatusType type);  // Freeze, Shock, Root, Silence, Petrify
bool IsDebuff(StatusType type);

struct StatusEffect {
    StatusType type = StatusType::Burn;
    float remaining = 0.0f;
    float duration = 0.0f;
    float strength = 0.0f;   // dps per stack, slow/haste fraction, DEF bonus, shield HP, regen per second...
    float strength2 = 0.0f;  // Decay: defense reduction fraction
    int stacks = 1;
};

struct StatusRules {
    float maxDuration = 10.0f;          // nothing lasts forever
    float freezeMaxNormal = 3.0f;
    float petrifyMaxNormal = 3.0f;      // same cap as Freeze for normal targets
    float bossHardCcReduction = 0.7f;   // bosses take 70% shorter hard CC
    float maxSlow = 0.8f;
    float tickInterval = 0.5f;
};

// Damage and healing produced by statuses since the last report.
struct StatusTick {
    float damage = 0.0f;
    float heal = 0.0f;
    StatusType mainSource = StatusType::Burn;
    bool ready = false;  // true every tickInterval while there is something to report
};

class StatusEffects {
public:
    // Adds or refreshes an effect. Stacking effects (Burn, Poison) gain a stack up to
    // maxStacks; others keep the stronger value and the longer duration.
    void Apply(StatusType type, float duration, float strength, float strength2 = 0.0f, int maxStacks = 1,
               bool isBoss = false);
    void Remove(StatusType type);
    void Clear();

    StatusTick Update(float dt);

    // Shield absorbs damage first; returns what is left over.
    float AbsorbDamage(float damage);
    float ShieldAmount() const;

    bool Has(StatusType type) const;
    const StatusEffect* Find(StatusType type) const;
    const std::vector<StatusEffect>& All() const { return effects_; }

    bool CanMove() const;    // false while frozen, petrified, shocked or rooted
    bool CanAct() const;     // false while frozen, petrified or shocked
    bool CanCast() const;    // also false while silenced
    float MoveMultiplier() const;
    float AttackSpeedMultiplier() const;
    float DefenseBonus() const;
    float DefenseMultiplier() const;  // Decay
    float HealingMultiplier() const;  // Decay

    static StatusRules& Rules();

private:
    StatusEffect* FindMutable(StatusType type);
    std::vector<StatusEffect> effects_;
    float tickTimer_ = 0.0f;
    float pendingDamage_ = 0.0f;
    float pendingHeal_ = 0.0f;
    StatusType pendingSource_ = StatusType::Burn;
};

}  // namespace elymon
