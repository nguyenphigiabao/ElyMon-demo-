#include "data/WildlifeDatabase.h"

#include <algorithm>
#include <fstream>

#include <nlohmann/json.hpp>

#include "raylib.h"

namespace elymon {

namespace {
using json = nlohmann::json;

std::string Str(const json& n, const char* key, const std::string& fallback = {}) {
    return n.contains(key) && n.at(key).is_string() ? n.at(key).get<std::string>() : fallback;
}
float Num(const json& n, const char* key, float fallback) {
    return n.contains(key) && n.at(key).is_number() ? n.at(key).get<float>() : fallback;
}
bool Bool(const json& n, const char* key, bool fallback) {
    return n.contains(key) && n.at(key).is_boolean() ? n.at(key).get<bool>() : fallback;
}

Biome ParseBiome(const std::string& s) {
    if (s == "FrozenTundra") return Biome::FrozenTundra;
    if (s == "ShadowWoods") return Biome::ShadowWoods;
    if (s == "GoldenDunes") return Biome::GoldenDunes;
    if (s == "AzureCoast") return Biome::AzureCoast;
    if (s == "InfernoHighlands") return Biome::InfernoHighlands;
    return Biome::VerdantForest;
}

WildAttack ParseAttack(const std::string& s) {
    if (s == "bite") return WildAttack::Bite;
    if (s == "charge") return WildAttack::Charge;
    if (s == "swipe") return WildAttack::Swipe;
    if (s == "sting") return WildAttack::Sting;
    if (s == "spit") return WildAttack::Spit;
    if (s == "web") return WildAttack::Web;
    if (s == "pounce") return WildAttack::Pounce;
    return WildAttack::None;
}
}  // namespace

bool WildlifeDatabase::Load(const std::string& path) {
    species_.clear();
    errors_.clear();
    std::ifstream file(path);
    if (!file) {
        errors_.push_back("Could not open " + path);
        return false;
    }
    json root;
    try {
        file >> root;
    } catch (const json::exception& e) {
        errors_.push_back(path + ": " + e.what());
        return false;
    }
    if (root.contains("rules") && root.at("rules").is_object()) {
        const json& r = root.at("rules");
        rules_.activeRange = std::max(600.0f, Num(r, "activeRange", rules_.activeRange));
        rules_.lazyRange = std::max(rules_.activeRange, Num(r, "lazyRange", rules_.lazyRange));
        rules_.spawnMinDistance = std::max(300.0f, Num(r, "spawnMinDistance", rules_.spawnMinDistance));
        rules_.campSafeRadius = std::max(0.0f, Num(r, "campSafeRadius", rules_.campSafeRadius));
        rules_.aggressiveCampDistance = std::max(rules_.campSafeRadius, Num(r, "aggressiveCampDistance", rules_.aggressiveCampDistance));
        rules_.assistWindow = std::clamp(Num(r, "assistWindow", rules_.assistWindow), 1.0f, 60.0f);
        rules_.returnHealPerSecond = std::clamp(Num(r, "returnHealPerSecond", rules_.returnHealPerSecond), 0.0f, 5.0f);
        rules_.respawnProtection = std::clamp(Num(r, "respawnProtection", rules_.respawnProtection), 0.0f, 30.0f);
        rules_.eliteCampDistance = std::max(rules_.aggressiveCampDistance, Num(r, "eliteCampDistance", rules_.eliteCampDistance));
        rules_.referenceRegionArea = std::max(1.0e6f, Num(r, "referenceRegionArea", rules_.referenceRegionArea));
        rules_.playerKillExp = std::clamp(Num(r, "playerKillExp", rules_.playerKillExp), 0.0f, 10.0f);
        rules_.petKillExp = std::clamp(Num(r, "petKillExp", rules_.petKillExp), 0.0f, 10.0f);
        rules_.petAssistExp = std::clamp(Num(r, "petAssistExp", rules_.petAssistExp), 0.0f, 10.0f);
    }
    if (!root.contains("species") || !root.at("species").is_array()) {
        errors_.push_back(path + ": no species list");
        return false;
    }
    for (const json& n : root.at("species")) {
        WildSpecies s;
        s.id = Str(n, "id");
        if (s.id.empty()) continue;
        s.name = Str(n, "name", s.id);
        s.biome = ParseBiome(Str(n, "biome"));
        s.art = Str(n, "art");
        s.tame = Str(n, "tame");
        const std::string b = Str(n, "behavior", "passive");
        s.behavior = b == "aggressive" ? WildBehavior::Aggressive : b == "neutral" ? WildBehavior::Neutral : WildBehavior::Passive;
        s.elite = Bool(n, "elite", false);
        s.hp = std::max(1.0f, Num(n, "hp", s.hp));
        s.defense = std::max(0.0f, Num(n, "defense", s.defense));
        s.damage = std::max(0.0f, Num(n, "damage", s.damage));
        s.speed = std::max(10.0f, Num(n, "speed", s.speed));
        s.runSpeed = std::max(s.speed, Num(n, "runSpeed", s.runSpeed));
        s.radius = std::clamp(Num(n, "radius", s.radius), 8.0f, 80.0f);
        s.detect = std::max(0.0f, Num(n, "detect", s.detect));
        s.leash = std::max(200.0f, Num(n, "leash", s.leash));
        s.attack = ParseAttack(Str(n, "attack", "none"));
        s.attackRange = std::max(0.0f, Num(n, "attackRange", s.attackRange));
        s.attackInterval = std::max(0.3f, Num(n, "attackInterval", s.attackInterval));
        s.exp = std::max(0, static_cast<int>(Num(n, "exp", static_cast<float>(s.exp))));
        s.gold = std::max(0, static_cast<int>(Num(n, "gold", static_cast<float>(s.gold))));
        s.shardChance = std::clamp(Num(n, "shardChance", 0.0f), 0.0f, 1.0f);
        s.perRegion = std::max(0, static_cast<int>(Num(n, "perRegion", static_cast<float>(s.perRegion))));
        if (n.contains("pack") && n.at("pack").is_array() && n.at("pack").size() == 2) {
            s.packMin = std::max(1, n.at("pack")[0].get<int>());
            s.packMax = std::max(s.packMin, n.at("pack")[1].get<int>());
        }
        s.territory = std::max(120.0f, Num(n, "territory", s.territory));
        s.respawn = std::max(5.0f, Num(n, "respawn", s.respawn));
        s.enabled = Bool(n, "enabled", true) && !s.art.empty();
        s.pitch = std::clamp(Num(n, "pitch", 1.0f), 0.4f, 2.5f);
        if (n.contains("drops") && n.at("drops").is_array()) {
            for (const json& d : n.at("drops")) {
                WildDrop drop;
                drop.item = ItemFromKey(Str(d, "item"));
                if (drop.item == ItemId::None) {
                    errors_.push_back(s.id + ": unknown drop item '" + Str(d, "item") + "'");
                    continue;
                }
                drop.min = std::max(0, static_cast<int>(Num(d, "min", 1.0f)));
                drop.max = std::max(drop.min, static_cast<int>(Num(d, "max", static_cast<float>(drop.min))));
                drop.chance = std::clamp(Num(d, "chance", 1.0f), 0.0f, 1.0f);
                s.drops.push_back(drop);
            }
        }
        s.visual.id = s.art;
        s.visual.name = s.name;
        s.visual.element = Element::Neutral;
        s.visual.radius = s.radius;
        s.visual.base.hp = s.hp;
        s.visual.base.moveSpeed = s.speed;
        species_.push_back(s);
    }
    TraceLog(LOG_INFO, "WILDLIFE: %d species loaded (%d spawn in the world)", static_cast<int>(species_.size()),
             static_cast<int>(std::count_if(species_.begin(), species_.end(), [](const WildSpecies& s) { return s.enabled; })));
    return !species_.empty();
}

const WildSpecies* WildlifeDatabase::Find(const std::string& id) const {
    for (const WildSpecies& s : species_) {
        if (s.id == id) return &s;
    }
    return nullptr;
}

}  // namespace elymon
