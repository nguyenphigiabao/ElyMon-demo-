#include "data/PetDatabase.h"

#include <algorithm>
#include <fstream>

#include <nlohmann/json.hpp>

namespace elymon {

namespace {
using json = nlohmann::json;

std::string ReadString(const json& node, const char* key, const std::string& fallback = {}) {
    if (!node.is_object() || !node.contains(key) || !node.at(key).is_string()) return fallback;
    return node.at(key).get<std::string>();
}

float ReadFloat(const json& node, const char* key, float fallback) {
    if (!node.is_object() || !node.contains(key) || !node.at(key).is_number()) return fallback;
    return node.at(key).get<float>();
}

PetStats ReadStats(const json& node, PetStats s) {
    s.hp = ReadFloat(node, "hp", s.hp);
    s.atk = ReadFloat(node, "atk", s.atk);
    s.def = ReadFloat(node, "def", s.def);
    s.moveSpeed = ReadFloat(node, "moveSpeed", s.moveSpeed);
    s.attackSpeed = ReadFloat(node, "attackSpeed", s.attackSpeed);
    s.attackRange = ReadFloat(node, "attackRange", s.attackRange);
    s.healRating = ReadFloat(node, "heal", s.healRating);
    s.controlRating = ReadFloat(node, "control", s.controlRating);
    return s;
}

bool ParseFile(const std::string& path, json& out, std::vector<std::string>& errors) {
    std::ifstream file(path);
    if (!file) {
        errors.push_back("Could not open " + path);
        return false;
    }
    out = json::parse(file, nullptr, false);
    if (out.is_discarded() || !out.is_object()) {
        errors.push_back(path + " is not valid JSON");
        return false;
    }
    return true;
}
}  // namespace

const std::vector<SkillStatInfo>& SkillStatRegistry() {
    // Order = tooltip order.
    static const std::vector<SkillStatInfo> registry = {
        {"damage", "Damage", "", true, false},
        {"strikes", "Lightning strikes", "", true, false},
        {"healRadius", "Heal radius", "", true, false},
        {"healScaling", "Heal ATK Scaling", "% ATK", true, false},
        {"attackScaling", "Attack Scaling", "% ATK", true, false},
        {"heal", "Healing", "", true, false},
        {"shield", "Shield", "", true, false},
        {"burnDps", "Burn Damage", " per second", true, false},
        {"poisonDps", "Poison Damage", " per second", true, false},
        {"infernoDps", "Inferno Damage", " per second", true, false},
        {"tickDamage", "Area Damage", " per second", true, false},
        {"slowPct", "Slow", "%", true, false},
        {"stunDuration", "Stun", "s", true, false},
        {"freezeDuration", "Freeze", "s", true, false},
        {"petrifyDuration", "Petrify", "s", true, false},
        {"knockback", "Knockback", "", true, false},
        {"bounces", "Bounces", "", true, false},
        {"attackSpeedPct", "Attack Speed", "%", true, false},
        {"moveSpeedPct", "Movement Speed", "%", true, false},
        {"defenseBonus", "Defense", "", true, false},
        {"healingReductionPct", "Healing Reduction", "%", true, false},
        {"defenseReductionPct", "Defense Reduction", "%", true, false},
        {"regenPerSecond", "Regeneration", " HP per second", true, false},
        {"regenPerLevel", "Regeneration per Level", "", false, false},
        {"defensePerLevel", "Defense per Level", "", false, false},
        {"dashDistance", "Dash Distance", "", true, false},
        {"radius", "Radius", "", true, false},
        {"duration", "Duration", "s", true, false},
        {"range", "Range", "", true, false},
        {"cooldown", "Cooldown", "s", true, true},
        // Values that shape the behaviour but are not listed in tooltips.
        {"speed", "Speed", "", false, false},
        {"chargeTime", "Charge Time", "s", false, false},  // Ultimates: real wind-up before the effect (3.5H-D)
        {"projectileRadius", "Projectile Size", "", false, false},
        {"angle", "Angle", "", false, false},
        {"explodeRadius", "Explosion Radius", "", false, false},
        {"pierce", "Pierce", "", false, false},
        {"burnDuration", "Burn Duration", "s", false, false},
        {"burnAttackScaling", "Burn Scaling", "", false, false},
        {"poisonDuration", "Poison Duration", "s", false, false},
        {"infernoDuration", "Inferno Duration", "s", false, false},
        {"poisonAttackScaling", "Poison Scaling", "", false, false},
        {"maxStacks", "Max Stacks", "", false, false},
        {"slowDuration", "Slow Duration", "s", false, false},
        {"bounceRange", "Bounce Range", "", false, false},
        {"falloff", "Bounce Falloff", "", false, false},
        {"trailDuration", "Trail Duration", "s", false, false},
        {"trailDps", "Trail Damage", " per second", true, false},
        {"pathWidth", "Path Width", "", false, false},
        {"tickInterval", "Tick Interval", "s", false, false},
        {"petShieldRatio", "Pet Shield", "", false, false},
        {"auraRadius", "Aura Radius", "", false, false},
        {"hastePct", "Haste", "%", true, false},
        {"strikeRadius", "Strike Radius", "", false, false},
    };
    return registry;
}

SkillBehavior SkillBehaviorFromName(const std::string& n) {
    if (n == "basicRanged") return SkillBehavior::BasicRanged;
    if (n == "basicMelee") return SkillBehavior::BasicMelee;
    if (n == "passive") return SkillBehavior::Passive;
    if (n == "projectile") return SkillBehavior::Projectile;
    if (n == "cone") return SkillBehavior::Cone;
    if (n == "dash") return SkillBehavior::Dash;
    if (n == "groundZone") return SkillBehavior::GroundZone;
    if (n == "selfPulse") return SkillBehavior::SelfPulse;
    if (n == "healAllies") return SkillBehavior::HealAllies;
    if (n == "shieldAllies") return SkillBehavior::ShieldAllies;
    if (n == "selfBuff") return SkillBehavior::SelfBuff;
    if (n == "chainLightning") return SkillBehavior::ChainLightning;
    if (n == "targetDebuff") return SkillBehavior::TargetDebuff;
    if (n == "nova") return SkillBehavior::Nova;
    return SkillBehavior::Unknown;
}

SkillTargeting SkillTargetingFromName(const std::string& n) {
    if (n == "direction") return SkillTargeting::Direction;
    if (n == "cone") return SkillTargeting::Cone;
    if (n == "groundPoint") return SkillTargeting::GroundPoint;
    if (n == "selfArea") return SkillTargeting::SelfArea;
    if (n == "unit") return SkillTargeting::Unit;
    if (n == "self") return SkillTargeting::Self;
    return SkillTargeting::None;
}

PassiveEffect PassiveEffectFromName(const std::string& n) {
    if (n == "onHitStatus") return PassiveEffect::OnHitStatus;
    if (n == "playerRegen") return PassiveEffect::PlayerRegen;
    if (n == "playerDefense") return PassiveEffect::PlayerDefense;
    if (n == "playerHaste") return PassiveEffect::PlayerHaste;
    return PassiveEffect::None;
}

float SkillData::Get(const std::string& key, int rankIndex, float fallback) const {
    const auto it = stats.find(key);
    if (it == stats.end() || it->second.empty()) return fallback;
    const std::vector<float>& v = it->second;
    const int i = std::clamp(rankIndex, 0, static_cast<int>(v.size()) - 1);
    return v[static_cast<std::size_t>(i)];
}

int SkillData::RankCount() const {
    std::size_t n = 1;
    for (const auto& [key, values] : stats) n = std::max(n, values.size());
    return static_cast<int>(n);
}

bool PetDatabase::Load(const std::string& petsPath, const std::string& skillsPath) {
    pets_.clear();
    skills_.clear();
    petIndex_.clear();
    skillIndex_.clear();
    errors_.clear();
    const bool skillsOk = LoadSkills(skillsPath);
    const bool petsOk = LoadPets(petsPath);
    Validate();
    for (const std::string& e : errors_) TraceLog(LOG_WARNING, "PETS: %s", e.c_str());
    TraceLog(LOG_INFO, "PETS: %d pets and %d skills loaded", static_cast<int>(pets_.size()),
             static_cast<int>(skills_.size()));
    return skillsOk && petsOk && errors_.empty();
}

bool PetDatabase::LoadSkills(const std::string& path) {
    json root;
    if (!ParseFile(path, root, errors_)) return false;
    if (!root.contains("skills") || !root.at("skills").is_array()) {
        errors_.push_back("skills.json needs a \"skills\" list");
        return false;
    }
    const json& list = root.at("skills");
    for (std::size_t i = 0; i < list.size(); ++i) {
        const json& node = list.at(i);
        SkillData s;
        s.id = ReadString(node, "id");
        if (s.id.empty()) {
            errors_.push_back("A skill has no id");
            continue;
        }
        s.name = ReadString(node, "name", s.id);
        s.description = ReadString(node, "description");
        s.slot = ReadString(node, "slot");
        s.behavior = SkillBehaviorFromName(ReadString(node, "behavior"));
        s.targeting = SkillTargetingFromName(ReadString(node, "targeting"));
        s.passive = PassiveEffectFromName(ReadString(node, "passive"));
        s.element = ElementFromName(ReadString(node, "element", "Neutral"));
        if (s.behavior == SkillBehavior::Unknown) errors_.push_back("Skill '" + s.id + "' has an unknown behavior");

        if (node.contains("stats") && node.at("stats").is_object()) {
            const json& stats = node.at("stats");
            for (const SkillStatInfo& info : SkillStatRegistry()) {
                if (!stats.contains(info.key)) continue;
                const json& v = stats.at(info.key);
                std::vector<float> values;
                try {
                    if (v.is_number()) {
                        values.push_back(v.get<float>());
                    } else if (v.is_array()) {
                        for (std::size_t r = 0; r < v.size(); ++r) values.push_back(v.at(r).get<float>());
                    }
                } catch (const json::exception&) {
                    errors_.push_back("Skill '" + s.id + "' stat '" + info.key + "' is not a number");
                    continue;
                }
                if (!values.empty()) s.stats[info.key] = values;
            }
        }
        if (skillIndex_.count(s.id) != 0) {
            errors_.push_back("Duplicate skill id '" + s.id + "'");
            continue;
        }
        skillIndex_[s.id] = skills_.size();
        skills_.push_back(std::move(s));
    }
    return true;
}

bool PetDatabase::LoadPets(const std::string& path) {
    json root;
    if (!ParseFile(path, root, errors_)) return false;
    if (!root.contains("pets") || !root.at("pets").is_array()) {
        errors_.push_back("pets.json needs a \"pets\" list");
        return false;
    }
    const json& list = root.at("pets");
    for (std::size_t i = 0; i < list.size(); ++i) {
        const json& node = list.at(i);
        PetData p;
        p.id = ReadString(node, "id");
        if (p.id.empty()) {
            errors_.push_back("A pet has no id");
            continue;
        }
        p.name = ReadString(node, "name", p.id);
        p.role = ReadString(node, "role");
        p.description = ReadString(node, "description");
        p.element = ElementFromName(ReadString(node, "element"));
        p.starter = node.contains("starter") && node.at("starter").is_boolean() && node.at("starter").get<bool>();
        p.price = static_cast<int>(ReadFloat(node, "price", 0.0f));
        p.radius = ReadFloat(node, "radius", 28.0f);
        if (node.contains("stats")) p.base = ReadStats(node.at("stats"), p.base);
        p.mythical = p.base;
        if (node.contains("mythical") && node.at("mythical").is_object()) {
            const json& m = node.at("mythical");
            p.mythicalId = ReadString(m, "id");
            p.mythicalName = ReadString(m, "name");
            p.mythicalElement = ElementFromName(ReadString(m, "element"));
            if (m.contains("stats")) p.mythical = ReadStats(m.at("stats"), p.base);
        }
        p.basicAttack = ReadString(node, "basicAttack");
        p.passive = ReadString(node, "passive");
        if (node.contains("skills") && node.at("skills").is_object()) {
            const json& sk = node.at("skills");
            for (int s = 0; s < kSkillSlotCount; ++s) {
                p.skills[static_cast<std::size_t>(s)] = ReadString(sk, SkillSlotKey(static_cast<SkillSlot>(s)));
            }
        }
        if (petIndex_.count(p.id) != 0) {
            errors_.push_back("Duplicate pet id '" + p.id + "'");
            continue;
        }
        petIndex_[p.id] = pets_.size();
        pets_.push_back(std::move(p));
    }
    return true;
}

void PetDatabase::Validate() {
    for (const PetData& p : pets_) {
        auto check = [&](const std::string& id, const char* what) {
            if (!id.empty() && Skill(id) == nullptr) errors_.push_back(p.name + ": unknown " + what + " '" + id + "'");
        };
        check(p.basicAttack, "basic attack");
        check(p.passive, "passive");
        for (int s = 0; s < 3; ++s) check(p.skills[static_cast<std::size_t>(s)], "skill");
        check(p.skills[3], "ultimate");
        if (p.base.hp <= 0.0f || p.base.attackSpeed <= 0.0f) errors_.push_back(p.name + ": invalid base stats");
    }
}

const PetData* PetDatabase::Pet(const std::string& id) const {
    const auto it = petIndex_.find(id);
    return it == petIndex_.end() ? nullptr : &pets_[it->second];
}

const SkillData* PetDatabase::Skill(const std::string& id) const {
    const auto it = skillIndex_.find(id);
    return it == skillIndex_.end() ? nullptr : &skills_[it->second];
}

std::vector<const PetData*> PetDatabase::Starters() const {
    std::vector<const PetData*> out;
    for (const PetData& p : pets_) {
        if (p.starter) out.push_back(&p);
    }
    return out;
}

}  // namespace elymon
