#pragma once

#include <string>
#include <vector>

#include "core/Inventory.h"
#include "data/PetDatabase.h"
#include "world/Biome.h"

namespace elymon {

// Phase 4B: wild animals (data/wildlife.json). Wild animals use basic behaviours and attacks only,
// never the elemental Q/E/F/R of awakened pets. Numbers are trial values for play-testing.
enum class WildBehavior { Passive, Neutral, Aggressive };
enum class WildAttack { None, Bite, Charge, Swipe, Sting, Spit, Web, Pounce };
// Charge (boar) and Pounce (tiger) are straight dashes with a lane telegraph; the rest are melee bites.
inline bool IsDashAttack(WildAttack a) { return a == WildAttack::Charge || a == WildAttack::Pounce; }
// Spit (ember glob) and Web (sticky strand, slows) are shot from range; up close these animals bite.
inline bool IsRangedAttack(WildAttack a) { return a == WildAttack::Spit || a == WildAttack::Web; }

// Phase 4C-1: what a defeated animal leaves (rolled once per kill).
struct WildDrop {
    ItemId item = ItemId::None;
    int min = 1;
    int max = 1;
    float chance = 1.0f;
};

struct WildSpecies {
    std::string id;
    std::string name;
    Biome biome = Biome::VerdantForest;
    std::string art;            // SVG rig id (assets/svg/pets/<art>/a); empty = no art yet
    std::string tame;           // pet id it awakens into (Phase 4E); empty = not tameable
    WildBehavior behavior = WildBehavior::Passive;
    bool elite = false;
    float hp = 100.0f;
    float defense = 0.0f;
    float damage = 0.0f;
    float speed = 120.0f;       // wandering
    float runSpeed = 300.0f;    // fleeing / chasing
    float radius = 24.0f;
    float detect = 360.0f;      // notices the player (flee or chase)
    float leash = 1100.0f;      // gives up past this distance from its territory
    WildAttack attack = WildAttack::None;
    float attackRange = 0.0f;
    float attackInterval = 1.5f;
    int exp = 10;
    int gold = 1;
    float shardChance = 0.0f;
    int perRegion = 4;
    int packMin = 1;
    int packMax = 1;
    float territory = 480.0f;
    float respawn = 90.0f;
    bool enabled = true;
    float pitch = 1.0f;         // voice pitch of its sounds
    PetData visual;             // proxy for the SVG rig renderer (id = art, element Neutral)
    std::vector<WildDrop> drops;
};

struct WildlifeRules {
    float activeRange = 2400.0f;    // full AI around the player
    float lazyRange = 4200.0f;      // slow AI ticks; beyond this, wild animals sleep
    float spawnMinDistance = 1100.0f;
    float campSafeRadius = 900.0f;  // aggressive animals never chase into the camp
    float aggressiveCampDistance = 1700.0f;
    float assistWindow = 10.0f;     // seconds a pet's help counts as an assist
    float returnHealPerSecond = 0.25f;
    float respawnProtection = 5.0f; // aggressive animals ignore a player who just respawned
    float eliteCampDistance = 3000.0f;   // big beasts (bear, tiger, lion) live deeper in their biome
    float referenceRegionArea = 34.56e6f; // perRegion is "nests in a region of this area" (scaled by real area)
    float playerKillExp = 2.0f;          // player EXP for every animal the team defeats, x species EXP
    float petKillExp = 2.5f;             // pet EXP for its own kill, x species EXP
    float petAssistExp = 1.5f;           // pet EXP for an assist, x species EXP
};

class WildlifeDatabase {
public:
    bool Load(const std::string& path);
    const std::vector<WildSpecies>& Species() const { return species_; }
    const WildSpecies* Find(const std::string& id) const;
    const WildlifeRules& Rules() const { return rules_; }
    const std::vector<std::string>& Errors() const { return errors_; }

private:
    std::vector<WildSpecies> species_;
    WildlifeRules rules_;
    std::vector<std::string> errors_;
};

}  // namespace elymon
