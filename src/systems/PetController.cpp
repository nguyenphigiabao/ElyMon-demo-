#include "systems/PetController.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "entities/Player.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"
#include "systems/SkillSystem.h"
#include "systems/UnitSystem.h"
#include "systems/VfxLibrary.h"
#include "systems/ElementVfx.h"
#include "world/CollisionSystem.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
float DistanceToSegment(Vector2 p, Vector2 a, Vector2 b) {
    const Vector2 ab = Sub(b, a);
    const float len2 = LengthSq(ab);
    const float t = len2 > 0.0f ? Clamp(Dot(Sub(p, a), ab) / len2, 0.0f, 1.0f) : 0.0f;
    return Distance(p, Add(a, Scale(ab, t)));
}

float TurnTowards(float current, float target, float maxStep) {
    float d = std::fmod(target - current + kPi, kTau);
    if (d < 0.0f) d += kTau;
    d -= kPi;
    return current + Clamp(d, -maxStep, maxStep);
}
}  // namespace

void PetController::CommandMove(Pet& pet, Vector2 point) {
    if (pet.IsKnockedOut()) return;
    pet.moveTarget = point;
    pet.targetUnit = -1;
    pet.holdPosition = false;
    pet.stuckTimer = 0.0f;
    pet.lastGoalDistance = Distance(pet.position, point);
    if (pet.state == PetState::Casting) {
        pet.resumeState = PetState::MoveToPosition;
    } else {
        pet.state = PetState::MoveToPosition;
    }
    markerPosition_ = point;
    markerTime_ = 1.0f;
    markerAttack_ = false;
}

void PetController::CommandAttack(Pet& pet, int unitId) {
    if (pet.IsKnockedOut() || unitId < 0) return;
    pet.targetUnit = unitId;
    pet.holdPosition = false;
    pet.stuckTimer = 0.0f;
    if (pet.state == PetState::Casting) {
        pet.resumeState = PetState::AttackTarget;
    } else {
        pet.state = PetState::AttackTarget;
    }
    markerTime_ = 1.0f;
    markerAttack_ = true;
}

void PetController::CommandRecall(Pet& pet) {
    if (pet.IsKnockedOut()) return;
    pet.targetUnit = -1;
    pet.holdPosition = false;
    pet.stuckTimer = 0.0f;
    if (pet.state == PetState::Casting) {
        pet.resumeState = PetState::Return;
    } else {
        pet.state = PetState::Return;
    }
}

void PetController::PlaceNear(Pet& pet, const Player& player, const World& world) {
    const Vector2 behind = Rotate({-rules_.followDistance, rules_.followDistance * 0.4f}, player.Facing());
    pet.position = Add(player.Position(), behind);
    CollisionSystem collision;
    collision.ResolveCircle(world, pet.position, pet.Radius());
    pet.velocity = {0.0f, 0.0f};
    pet.facing = player.Facing();
    pet.stuckTimer = 0.0f;
}

void PetController::Teleport(Pet& pet, const Player& player, const World& world, EffectsSystem* effects) {
    if (effects != nullptr) effects->Ring(pet.position, 50.0f, Color{255, 255, 255, 255}, 0.35f);
    PlaceNear(pet, player, world);
    if (effects != nullptr) {
        BurstStyle poof;
        poof.colorA = Color{235, 235, 235, 255};
        poof.colorB = Color{255, 255, 255, 255};
        poof.speedMin = 40.0f;
        poof.speedMax = 140.0f;
        poof.sizeMin = 4.0f;
        poof.sizeMax = 8.0f;
        effects->Burst(pet.position, 14, poof);
    }
    pet.state = PetState::Follow;
}

void PetController::MoveTowards(Pet& pet, Vector2 goal, float speed, float dt, float arriveRadius) {
    const Vector2 to = Sub(goal, pet.position);
    const float dist = Length(to);
    if (dist <= arriveRadius) {
        pet.velocity = Scale(pet.velocity, std::exp(-12.0f * dt));
        pet.stuckTimer = 0.0f;
        pet.lastGoalDistance = dist;
        return;
    }
    // Stuck detection: little progress towards the goal -> sidestep around the obstacle.
    const float progress = pet.lastGoalDistance - dist;
    if (progress < speed * dt * 0.25f) {
        pet.stuckTimer += dt;
    } else {
        pet.stuckTimer = std::max(0.0f, pet.stuckTimer - dt * 2.0f);
    }
    pet.lastGoalDistance = dist;
    if (pet.stuckTimer > 0.35f && pet.sidestepTimer <= 0.0f) {
        pet.sidestepTimer = 0.55f;
        pet.sidestepSign = -pet.sidestepSign;
    }
    Vector2 dir = Scale(to, 1.0f / dist);
    if (pet.sidestepTimer > 0.0f) dir = Rotate(dir, pet.sidestepSign * 1.3f);
    const Vector2 desired = Scale(dir, std::min(speed, dist / std::max(dt, 1e-4f)));
    pet.velocity = Lerp(pet.velocity, desired, ExpSmoothing(14.0f, dt));
}

void PetController::UpdateDash(Pet& pet, float dt, World& world, CollisionSystem& collision, UnitSystem& units,
                               CombatSystem& combat, EffectsSystem& effects) {
    const float step = std::min(pet.dashRemaining, rules_.dashSpeed * dt);
    const Vector2 start = pet.position;
    Vector2 next = Add(start, Scale(pet.dashDirection, step));
    collision.ResolveCircle(world, next, pet.Radius());
    const float moved = Distance(start, next);

    for (const Unit& u : units.Units()) {
        if (!u.alive || std::find(pet.dashHits.begin(), pet.dashHits.end(), u.id) != pet.dashHits.end()) continue;
        if (DistanceToSegment(u.position, start, next) <= pet.dashPathWidth * 0.5f + u.radius) {
            combat.ApplyHit(u.id, pet.dashPayload, start, units, effects);
            pet.dashHits.push_back(u.id);
            if (pet.dashPayload.element == Element::Lightning) {
                vfx::ElectricStrike(effects,start,u.position);
            }
        }
    }

    // Blazing Dash: fire patches every few steps.
    if (pet.dashTrailDps > 0.0f && pet.dashTrailDuration > 0.0f) {
        pet.dashTrailAccum += moved;
        while (pet.dashTrailAccum >= 40.0f) {
            pet.dashTrailAccum -= 40.0f;
            GroundZone z;
            z.element = pet.dashPayload.element;
            z.position = next;
            z.radius = 30.0f;
            z.duration = pet.dashTrailDuration;
            z.remaining = z.duration;
            z.tickInterval = 0.5f;
            z.tick.element = z.element;
            z.tick.damage = pet.dashTrailDps * z.tickInterval;
            z.small = true;
            combat.AddZone(z);
        }
    }

    const bool fire = pet.dashPayload.element == Element::Fire;  // Blazing Dash: VFX v2 (D3)
    const float dirAngle = std::atan2(pet.dashDirection.y, pet.dashDirection.x);
    if (fire) {
        vfx::BlazingDashStep(effects, start, dirAngle, dt, pet.dashFx);
    } else if(pet.dashPayload.element==Element::Lightning) {
        vfx::ElementTravel(effects,Element::Lightning,start,pet.dashDirection,false,dt,pet.dashFx);
    } else {
        BurstStyle streak;
        streak.colorA = CombatSystem::ElementColor(pet.dashPayload.element);
        streak.colorB = CombatSystem::ElementAccent(pet.dashPayload.element);
        streak.speedMin = 10.0f;
        streak.speedMax = 60.0f;
        streak.life = 0.35f;
        effects.Burst(start, 3, streak);
    }

    pet.position = next;
    pet.velocity = Scale(pet.dashDirection, rules_.dashSpeed * 0.3f);
    pet.dashRemaining -= step;
    if (pet.dashRemaining <= 0.5f || moved < step * 0.3f) {
        pet.dashing = false;
        pet.dashRemaining = 0.0f;
        pet.velocity = {0.0f, 0.0f};
        if (fire) vfx::BlazingDashEnd(effects, pet.position);
        if (pet.dashPayload.element == Element::Lightning) vfx::DashArrive(effects, pet.position);
    }
}

bool PetController::Update(Pet& pet, float dt, World& world, CollisionSystem& collision, Player& player,
                           UnitSystem& units, CombatSystem& combat, const SkillSystem& skills, EffectsSystem& effects) {
    if (!pet.Valid()) return false;
    pet.animTime += dt;
    pet.attackAnim = std::max(0.0f, pet.attackAnim - dt * 4.0f);
    pet.castAnim = std::max(0.0f, pet.castAnim - dt * 3.0f);
    pet.levelUpGlow = std::max(0.0f, pet.levelUpGlow - dt * 0.8f);
    markerTime_ = std::max(0.0f, markerTime_ - dt * 1.4f);
    pet.TickCooldowns(dt);

    if (pet.IsKnockedOut()) {
        pet.respawnTimer -= dt;
        if (pet.respawnTimer <= 0.0f) {
            pet.Revive();
            PlaceNear(pet, player, world);
            effects.Ring(pet.position, 80.0f, Color{255, 240, 180, 255}, 0.6f);
            return true;
        }
        return false;
    }

    const StatusTick tick = pet.status.Update(dt);
    if (tick.ready && tick.heal > 0.0f) pet.Heal(tick.heal);
    skills.UpdatePassiveAura(pet, player);
    pet.sidestepTimer = std::max(0.0f, pet.sidestepTimer - dt);

    if (pet.dashing) {
        UpdateDash(pet, dt, world, collision, units, combat, effects);
        return false;
    }

    if (pet.castTimer > 0.0f) {
        if (pet.state != PetState::Casting) {
            pet.resumeState = pet.state;
            pet.state = PetState::Casting;
        }
        pet.castTimer -= dt;
        pet.velocity = Scale(pet.velocity, std::exp(-15.0f * dt));
        if (pet.castTimer <= 0.0f) pet.state = pet.resumeState;
        return false;
    }
    if (pet.state == PetState::Casting) pet.state = pet.resumeState;

    pet.attackTimer = std::max(0.0f, pet.attackTimer - dt);
    const float toPlayer = Distance(pet.position, player.Position());
    const float follow = rules_.followDistance;
    const float runSpeed = std::max(pet.MoveSpeed(), player.BaseMoveSpeed() * 0.98f * pet.status.MoveMultiplier());

    if ((pet.state == PetState::MoveToPosition || pet.state == PetState::AttackTarget ||
         (pet.state == PetState::Idle && pet.holdPosition)) &&
        toPlayer > rules_.leashDistance) {
        CommandRecall(pet);  // never wander off too far from the player
    }

    switch (pet.state) {
        case PetState::Idle:
            pet.velocity = Scale(pet.velocity, std::exp(-10.0f * dt));
            if (!pet.holdPosition && toPlayer > follow * 1.5f) pet.state = PetState::Follow;
            break;
        case PetState::Follow: {
            const Vector2 away = Normalize(Sub(pet.position, player.Position()));
            const Vector2 goal = Add(player.Position(), Scale(LengthSq(away) > 0.0f ? away : Vector2{-1.0f, 0.0f}, follow));
            const float speed = toPlayer > rules_.catchUpDistance ? runSpeed * rules_.catchUpMultiplier : runSpeed;
            MoveTowards(pet, goal, speed, dt, 18.0f);
            if (toPlayer <= follow * 1.15f) {
                pet.state = PetState::Idle;
                pet.holdPosition = false;
            }
            break;
        }
        case PetState::MoveToPosition:
            MoveTowards(pet, pet.moveTarget, pet.MoveSpeed(), dt, 8.0f);
            if (Distance(pet.position, pet.moveTarget) <= 12.0f) {
                pet.state = PetState::Idle;  // stop at the destination
                pet.holdPosition = true;
            } else if (pet.stuckTimer > rules_.stuckTeleportSeconds) {
                pet.state = PetState::Idle;  // unreachable spot: stop trying
                pet.holdPosition = true;
                pet.stuckTimer = 0.0f;
            }
            break;
        case PetState::AttackTarget: {
            const Unit* target = units.Get(pet.targetUnit);
            if (target == nullptr || !target->alive) {
                pet.targetUnit = -1;
                pet.state = PetState::Follow;
                break;
            }
            const float reach = pet.AttackRange() + target->radius + pet.Radius() * 0.3f;
            const float dist = Distance(pet.position, target->position);
            if (dist > reach) {
                MoveTowards(pet, target->position, pet.MoveSpeed(), dt, reach * 0.9f);
                if (pet.stuckTimer > rules_.stuckTeleportSeconds) {
                    pet.targetUnit = -1;
                    pet.state = PetState::Return;
                }
            } else {
                pet.velocity = Scale(pet.velocity, std::exp(-14.0f * dt));
                pet.facing = TurnTowards(pet.facing,
                                         std::atan2(target->position.y - pet.position.y, target->position.x - pet.position.x),
                                         dt * 12.0f);
                if (pet.attackTimer <= 0.0f && pet.status.CanAct()) {
                    skills.PerformBasicAttack(pet, pet.targetUnit, units, combat, effects);
                    pet.attackTimer = 1.0f / std::max(0.1f, pet.AttackSpeed());
                }
            }
            break;
        }
        case PetState::Return: {
            MoveTowards(pet, player.Position(), runSpeed * rules_.catchUpMultiplier, dt, follow);
            if (toPlayer <= follow * 1.1f) pet.state = PetState::Follow;
            break;
        }
        case PetState::Casting:
        case PetState::KnockedOut: break;
    }

    // Never get stuck forever: hop back to the player.
    if ((pet.state == PetState::Follow || pet.state == PetState::Return) &&
        pet.stuckTimer > rules_.stuckTeleportSeconds) {
        Teleport(pet, player, world, &effects);
    } else if (toPlayer > rules_.leashDistance * 1.6f) {
        Teleport(pet, player, world, &effects);
    }

    pet.position = Add(pet.position, Scale(pet.velocity, dt));
    collision.ResolveCircle(world, pet.position, pet.Radius(), 3);
    // Soft separation so the pet does not sit on top of the player.
    const Vector2 sep = Sub(pet.position, player.Position());
    const float minDist = pet.Radius() + player.Radius();
    const float d = Length(sep);
    if (d < minDist && d > 0.01f) pet.position = Add(player.Position(), Scale(sep, minDist / d));

    if (LengthSq(pet.velocity) > 400.0f && pet.state != PetState::AttackTarget) {
        pet.facing = TurnTowards(pet.facing, std::atan2(pet.velocity.y, pet.velocity.x), dt * 10.0f);
    }
    return false;
}

}  // namespace elymon
