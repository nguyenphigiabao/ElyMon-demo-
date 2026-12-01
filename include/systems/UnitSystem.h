#pragma once

#include <vector>

#include "combat/StatusEffects.h"
#include "core/Config.h"
#include "core/GameTypes.h"
#include "raylib.h"

namespace elymon {

class EffectsSystem;
class Player;
class World;
class CollisionSystem;

// Things that pets can target and damage. Phase 3 only has training targets;
// the Enemy System (Phase 4) adds monsters and bosses to the same list.
enum class UnitKind : std::uint8_t { TrainingDummy, MovingTarget, SparringDummy, Wild };

// Phase 4B: who dealt the damage (pet skills and their statuses count as the pet).
enum class DamageSource : std::uint8_t { Pet, Player };

// Phase 4B wild animal AI (docs/WILDLIFE_DESIGN.md section 3). Taming / Tamed arrive in 4E.
enum class WildState : std::uint8_t { Idle, Wander, Rest, Flee, Chase, Attack, Return, Leaving };
const char* UnitKindName(UnitKind kind);

struct Unit {
    int id = -1;
    UnitKind kind = UnitKind::TrainingDummy;
    Vector2 position{0.0f, 0.0f};
    Vector2 home{0.0f, 0.0f};
    Vector2 knockVelocity{0.0f, 0.0f};
    float radius = 30.0f;
    float hp = 100.0f;
    float maxHp = 100.0f;
    float defense = 0.0f;
    float moveSpeed = 0.0f;
    bool alive = true;
    bool isBoss = false;
    float respawnTimer = 0.0f;
    StatusEffects status;
    float hitFlash = 0.0f;
    float wobble = 0.0f;       // dummies sway when hit
    bool wasPetrified = false; // effect trigger only: the stone breaks (VFX + sound) when Petrify ends
    float iceChillVisual = 0.0f; // presentation only; Poison's slow keeps its existing look
    bool brittleFreezeSound = false; // sound of the current Freeze onset/expiry; no gameplay effect
    float facing = 0.0f;
    Vector2 patrolA{0.0f, 0.0f};
    Vector2 patrolB{0.0f, 0.0f};
    bool patrolForward = true;
    float attackTimer = 0.0f;
    float attackAnim = 0.0f;
    float damageWindow = 0.0f;  // damage taken in the last few seconds (DPS readout)
    float dpsTimer = 0.0f;
    float lastDps = 0.0f;
    // --- Phase 4B wild animals (kind == Wild); driven by WildlifeSystem ---
    int species = -1;
    int region = 0;
    WildState wildState = WildState::Idle;
    Vector2 velocity{0.0f, 0.0f};
    Vector2 goal{0.0f, 0.0f};
    float territory = 400.0f;
    float stateTimer = 0.0f;
    float attackCooldown = 0.0f;
    float windup = 0.0f;          // > 0 while an attack winds up (telegraph)
    float dash = 0.0f;            // > 0 while charging
    Vector2 dashDir{1.0f, 0.0f};
    bool dashHit = false;
    int threat = 0;               // 0 none, 1 player, 2 pet
    float threatTimer = 0.0f;
    float lastPetTouch = -1000.0f;   // UnitSystem clock: the pet damaged / controlled it
    float lastPlayerHit = -1000.0f;
    DamageSource lastHit = DamageSource::Pet;
    bool dormant = false;         // far from the player: no updates at all
    bool slotFree = false;        // dead and gone: the spawner may reuse this id
    float animTime = 0.0f;
    float alert = 0.0f;           // 1 -> 0: "!" above a startled / angry animal
    int generation = 0;           // new animal in this slot (renderer resets its springs)
    int nest = -1;                // WildlifeSystem nest (-1 = none / dev spawn)
    float fade = 1.0f;            // 0..1 drawn opacity (spawning in / leaving after a biome shift)
    float seenHit = -1000.0f;     // newest hit the AI has already reacted to
    float tired = 0.0f;           // seconds spent running (flee bursts slow down)
    float voiceTimer = 0.0f;      // idle calls
    int buildingTarget = -1;      // stable ID while winding up a bite on a structure
    float nextSpikeHit = 0.0f;
    float lazyAcc = 0.0f;         // far animals think less often

    float EffectiveDefense() const { return (defense + status.DefenseBonus()) * status.DefenseMultiplier(); }
};

struct DamageResult {
    float dealt = 0.0f;
    bool defeated = false;
};

class UnitSystem {
public:
    void SpawnTrainingGround(const World& world, const TrainingGroundConfig& config);
    void Clear() { units_.clear(); }
    // Phase 4B: a wild animal; reuses a free slot so ids stay small and stable. Returns its id.
    int AddUnit(const Unit& unit);
    struct Death {
        int id = -1;
        int species = -1;
        Vector2 position{0.0f, 0.0f};
        DamageSource killer = DamageSource::Pet;
        bool petHelped = false;     // the pet damaged / controlled it within the assist window
        bool playerHelped = false;
    };
    std::vector<Death> TakeDeaths();
    float Clock() const { return clock_; }
    void SetAssistWindow(float seconds) { assistWindow_ = seconds; }

    void Update(float dt, World& world, CollisionSystem& collision, Player& player, EffectsSystem& effects);

    // Final damage = raw x 100 / (100 + Defense) (GAME_DESIGN.md section 17).
    DamageResult Damage(int id, float rawDamage, Color numberColor, EffectsSystem& effects, bool smallNumber = false,
                        DamageSource source = DamageSource::Pet);
    void Knockback(int id, Vector2 direction, float strength);
    void ApplyStatus(int id, StatusType type, float duration, float strength, float strength2 = 0.0f, int maxStacks = 1);

    int UnitAt(Vector2 point, float extraRadius) const;          // -1 when none
    int NearestTo(Vector2 point, float maxDistance, const std::vector<int>& exclude = {}) const;
    bool IsAlive(int id) const;
    Unit* Get(int id);
    const Unit* Get(int id) const;
    const std::vector<Unit>& Units() const { return units_; }
    std::vector<Unit>& MutableUnits() { return units_; }  // WildlifeSystem drives wild units

private:
    TrainingGroundConfig config_;
    std::vector<Unit> units_;
    std::vector<Death> deaths_;
    float clock_ = 0.0f;
    float assistWindow_ = 10.0f;
};

}  // namespace elymon
