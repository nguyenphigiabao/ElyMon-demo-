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
enum class UnitKind : std::uint8_t { TrainingDummy, MovingTarget, SparringDummy };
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

    void Update(float dt, World& world, CollisionSystem& collision, Player& player, EffectsSystem& effects);

    // Final damage = raw x 100 / (100 + Defense) (GAME_DESIGN.md section 17).
    DamageResult Damage(int id, float rawDamage, Color numberColor, EffectsSystem& effects, bool smallNumber = false);
    void Knockback(int id, Vector2 direction, float strength);
    void ApplyStatus(int id, StatusType type, float duration, float strength, float strength2 = 0.0f, int maxStacks = 1);

    int UnitAt(Vector2 point, float extraRadius) const;          // -1 when none
    int NearestTo(Vector2 point, float maxDistance, const std::vector<int>& exclude = {}) const;
    bool IsAlive(int id) const;
    Unit* Get(int id);
    const Unit* Get(int id) const;
    const std::vector<Unit>& Units() const { return units_; }

private:
    TrainingGroundConfig config_;
    std::vector<Unit> units_;
};

}  // namespace elymon
