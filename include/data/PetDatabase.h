#pragma once

#include <array>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/GameTypes.h"
#include "raylib.h"

namespace elymon {

struct PetStats {
    float hp = 100.0f;
    float atk = 10.0f;
    float def = 5.0f;
    float moveSpeed = 200.0f;
    float attackSpeed = 1.0f;   // basic attacks per second
    float attackRange = 100.0f; // world units
    float healRating = 1.0f;    // overview ratings shown in Pet Information only
    float controlRating = 1.0f;
};

// One pet species (data/pets.json). Pets differ only through data; there is a single Pet class.
struct PetData {
    std::string id;
    std::string name;
    std::string role;
    std::string description;
    Element element = Element::Neutral;
    bool starter = false;
    int price = 0;
    float radius = 28.0f;
    PetStats base;               // Level 1
    std::string mythicalId;
    std::string mythicalName;
    Element mythicalElement = Element::Neutral;
    PetStats mythical;           // Level 40
    std::string basicAttack;
    std::string passive;
    std::array<std::string, kSkillSlotCount> skills;  // Q, E, F, R (R empty for basic forms)
};

enum class SkillBehavior {
    BasicRanged,     // homing basic-attack projectile
    BasicMelee,      // instant basic-attack strike
    Passive,
    Projectile,      // linear skillshot / projectile
    Cone,
    Dash,
    GroundZone,      // persistent ground effect at a target point
    SelfPulse,       // area of effect around the pet
    HealAllies,
    ShieldAllies,
    SelfBuff,
    ChainLightning,  // targeted, bounces between enemies
    TargetDebuff,    // targeted status
    Nova,            // Ultimate: burst around the pet + burning ground (Red Fox Inferno, 3.5H-D)
    Unknown
};

enum class SkillTargeting { None, Direction, Cone, GroundPoint, SelfArea, Unit, Self };

enum class PassiveEffect { None, OnHitStatus, PlayerRegen, PlayerDefense, PlayerHaste };

// One skill (data/skills.json). Every stat may hold one value or one value per rank.
struct SkillData {
    std::string id;
    std::string name;
    std::string description;
    std::string slot;  // "Basic", "Passive", "Q", "E", "F", "R"
    SkillBehavior behavior = SkillBehavior::Unknown;
    SkillTargeting targeting = SkillTargeting::None;
    PassiveEffect passive = PassiveEffect::None;
    Element element = Element::Neutral;
    std::unordered_map<std::string, std::vector<float>> stats;

    bool Has(const std::string& key) const { return stats.count(key) != 0; }
    // rankIndex is 0-based; constants apply to every rank.
    float Get(const std::string& key, int rankIndex, float fallback = 0.0f) const;
    int RankCount() const;  // longest per-rank list (1 for constants only)
};

// Stat names understood by the skill system, with how the tooltip shows them.
struct SkillStatInfo {
    const char* key;
    const char* label;
    const char* suffix;   // e.g. "s", "%", " per second"
    bool showInTooltip;
    bool lowerIsBetter;
};
const std::vector<SkillStatInfo>& SkillStatRegistry();

SkillBehavior SkillBehaviorFromName(const std::string& name);
SkillTargeting SkillTargetingFromName(const std::string& name);
PassiveEffect PassiveEffectFromName(const std::string& name);

class PetDatabase {
public:
    // Loads data/pets.json and data/skills.json. Errors are collected, not thrown.
    bool Load(const std::string& petsPath, const std::string& skillsPath);

    const PetData* Pet(const std::string& id) const;
    const SkillData* Skill(const std::string& id) const;
    const std::vector<PetData>& Pets() const { return pets_; }
    std::vector<const PetData*> Starters() const;
    const std::vector<std::string>& Errors() const { return errors_; }

private:
    bool LoadPets(const std::string& path);
    bool LoadSkills(const std::string& path);
    void Validate();

    std::vector<PetData> pets_;
    std::vector<SkillData> skills_;
    std::unordered_map<std::string, std::size_t> petIndex_;
    std::unordered_map<std::string, std::size_t> skillIndex_;
    std::vector<std::string> errors_;
};

}  // namespace elymon
