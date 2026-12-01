#pragma once

#include "core/Config.h"
#include "raylib.h"

namespace elymon {

class CollisionSystem;
class CombatSystem;
class EffectsSystem;
class Pet;
class Player;
class SkillSystem;
class UnitSystem;
class World;

// Finite State Machine for the active pet (GAME_DESIGN.md section 15):
// Idle, Follow, MoveToPosition, AttackTarget, Casting, Return, KnockedOut.
class PetController {
public:
    void Init(const PetRulesConfig& rules) { rules_ = rules; }

    void CommandMove(Pet& pet, Vector2 point);   // right click on the ground
    void CommandAttack(Pet& pet, int unitId);    // right click on a target
    void CommandRecall(Pet& pet);                // Space
    void PlaceNear(Pet& pet, const Player& player, const World& world);

    // Returns true when the pet respawned this frame.
    bool Update(Pet& pet, float dt, World& world, CollisionSystem& collision, Player& player, UnitSystem& units,
                CombatSystem& combat, const SkillSystem& skills, EffectsSystem& effects);

    // Feedback markers for the renderer.
    Vector2 MarkerPosition() const { return markerPosition_; }
    float MarkerTime() const { return markerTime_; }  // > 0 while visible
    bool MarkerIsAttack() const { return markerAttack_; }

private:
    void MoveTowards(Pet& pet, Vector2 goal, float speed, float dt, float arriveRadius);
    void UpdateDash(Pet& pet, float dt, World& world, CollisionSystem& collision, UnitSystem& units,
                    CombatSystem& combat, EffectsSystem& effects);
    void Teleport(Pet& pet, const Player& player, const World& world, EffectsSystem* effects);

    PetRulesConfig rules_;
    Vector2 markerPosition_{0.0f, 0.0f};
    float markerTime_ = 0.0f;
    bool markerAttack_ = false;
};

}  // namespace elymon
