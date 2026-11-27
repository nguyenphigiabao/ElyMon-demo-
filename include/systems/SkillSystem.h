#pragma once

#include "combat/HitPayload.h"
#include "core/GameTypes.h"
#include "data/PetDatabase.h"
#include "raylib.h"

namespace elymon {

class CombatSystem;
class EffectsSystem;
class Pet;
class Player;
class UnitSystem;
struct PetRulesConfig;

enum class CastResult { Cast, NotLearned, OnCooldown, NoTarget, CannotAct, KnockedOut, NoSkill };

// Turns skill data into actions. Every behaviour (projectile, cone, dash, zone...)
// is written once and reused by any pet whose data asks for it.
class SkillSystem {
public:
    void Init(const PetDatabase* database, const PetRulesConfig* rules);

    const SkillData* Skill(const Pet& pet, SkillSlot slot) const;
    const SkillData* BasicAttack(const Pet& pet) const;
    const SkillData* Passive(const Pet& pet) const;

    CastResult CanCast(const Pet& pet, SkillSlot slot) const;
    CastResult Cast(Pet& pet, SkillSlot slot, Vector2 aim, Player& player, UnitSystem& units, CombatSystem& combat,
                    EffectsSystem& effects) const;

    void PerformBasicAttack(Pet& pet, int unitId, UnitSystem& units, CombatSystem& combat, EffectsSystem& effects) const;
    void UpdatePassiveAura(const Pet& pet, Player& player) const;

    HitPayload Payload(const SkillData& skill, int rankIndex, const Pet& pet) const;
    HitPayload BasicPayload(const Pet& pet) const;

    // Targeting helpers shared with the skill indicators.
    Vector2 GroundPoint(const Pet& pet, const SkillData& skill, int rankIndex, Vector2 aim) const;
    int UnitTarget(const Pet& pet, const SkillData& skill, int rankIndex, Vector2 aim, const UnitSystem& units) const;

private:
    const PetDatabase* db_ = nullptr;
    const PetRulesConfig* rules_ = nullptr;
};

}  // namespace elymon
