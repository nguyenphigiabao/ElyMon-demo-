#pragma once

#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "data/WildlifeDatabase.h"
#include "systems/UnitSystem.h"
#include "world/Terrain.h"

namespace elymon {

class World;
class Player;
class Pet;
class CollisionSystem;
class EffectsSystem;

// Phase 4B wild animals (docs/WILDLIFE_DESIGN.md). Animals live in "nests": a nest belongs to one
// region and one species, and only exists while that region shows the species' biome (Dynamic Biome
// Rotation). Wild animals are Units (kind Wild) so pets, skills and statuses hit them like any target;
// this system moves them, decides what they do and spawns / respawns them.
class WildlifeSystem {
public:
    struct Nest {
        int species = -1;
        int region = 0;
        Vector2 center{0.0f, 0.0f};
        int size = 1;                  // animals the nest keeps alive
        std::vector<int> members;      // unit ids (alive or dying)
        std::vector<float> respawns;   // seconds until the next missing member may return
        bool retired = false;          // its region no longer shows this biome: members leave, no respawns
    };
    // What happened to the player / pet this frame (GameSession turns it into feedback and death).
    struct Report {
        float playerDamage = 0.0f;
        float petDamage = 0.0f;
        int lastAttacker = -1;   // species index of the last animal that hurt the player
    };
    // Phase 4B-2: a ranged attack in flight (Spit / Web). Visual + gameplay, owned here.
    struct Shot {
        Vector2 position{0.0f, 0.0f};
        Vector2 velocity{0.0f, 0.0f};
        float life = 1.0f;
        float age = 0.0f;
        float damage = 0.0f;
        float radius = 12.0f;
        WildAttack kind = WildAttack::Spit;
        int species = -1;
    };
    struct Context {
        World* world = nullptr;
        CollisionSystem* collision = nullptr;
        UnitSystem* units = nullptr;
        EffectsSystem* effects = nullptr;
        Player* player = nullptr;
        Pet* pet = nullptr;             // null when there is no pet
        bool playerProtected = false;   // respawn protection: aggressive animals ignore the player
        bool playerDead = false;
    };

    void Init(const WildlifeDatabase* db);
    bool Enabled() const { return db_ != nullptr && !db_->Species().empty(); }
    const WildlifeDatabase* Database() const { return db_; }
    const WildSpecies* Species(int index) const;
    const WildSpecies* SpeciesOf(const Unit& unit) const { return Species(unit.species); }
    int SpeciesIndex(const std::string& id) const;

    // New run: nests for the world's current layout, every nest filled at once.
    void Reset(const World& world, UnitSystem& units);
    Report Update(float dt, const Context& ctx);

    // A wild unit died (UnitSystem::TakeDeaths): its nest schedules a replacement.
    void OnDeath(const UnitSystem::Death& death, UnitSystem& units);
    // Biome rotation finished: nests of biomes that left a region retire (animals not in a fight
    // leave safely), and the new biome's nests appear and fill up out of sight.
    void OnShiftEnd(const World& world, UnitSystem& units, Vector2 player);
    // The player respawned: every animal hunting them gives up and goes home.
    void ForgetPlayer(UnitSystem& units);
    void ClearNests() { nests_.clear(); }

    // Dev / tests: one animal of `species` at `at` (no nest, never respawns). Returns the unit id.
    int Spawn(int species, Vector2 at, UnitSystem& units, int nest = -1);

    const std::vector<Nest>& Nests() const { return nests_; }
    const std::vector<Shot>& Shots() const { return shots_; }
    int AliveCount(const UnitSystem& units) const;
    int ActiveCount() const { return activeCount_; }   // animals updated at full rate last frame

private:
    void BuildNests(const World& world, const BiomeAssignment& assignment, bool keepExisting);
    bool NestSpot(const World& world, int region, const WildSpecies& s, Vector2& out);
    bool MemberSpot(const World& world, const Nest& nest, const WildSpecies& s, Vector2& out);
    void UpdateAnimal(Unit& u, const WildSpecies& s, float dt, const Context& ctx, Report& report);
    bool BiteBuilding(Unit& u, const WildSpecies& species, float dt, const Context& ctx);
    void Think(Unit& u, const WildSpecies& s, float dt, const Context& ctx);
    void Move(Unit& u, const WildSpecies& s, Vector2 desired, float speed, float dt, const Context& ctx, bool avoidCamp);
    void StartChase(Unit& u, int threat, const Context& ctx, bool callPack);
    void HitTarget(Unit& u, const WildSpecies& s, int threat, float damage, const Context& ctx, Report& report);
    void Leave(Unit& u);
    void UpdateShots(float dt, const Context& ctx, Report& report);
    void ShotHit(const Shot& shot, int target, const Context& ctx, Report& report);
    void Voice(const Unit& u, const WildSpecies& s, const char* name, EffectsSystem& fx, float volume = 0.8f,
               float minInterval = 0.0f) const;
    float Roll() { return std::uniform_real_distribution<float>(0.0f, 1.0f)(rng_); }

    const WildlifeDatabase* db_ = nullptr;
    std::vector<Nest> nests_;
    std::vector<Shot> shots_;
    std::mt19937 rng_{20261129u};
    Vector2 camp_{0.0f, 0.0f};
    Vector2 training_{0.0f, 0.0f};
    int activeCount_ = 0;
    std::uint32_t layoutSeed_ = 0;
};

const char* WildStateName(WildState state);

}  // namespace elymon
