#include "systems/UnitSystem.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

#include "core/MathUtils.h"
#include "entities/Player.h"
#include "systems/EffectsSystem.h"
#include "systems/VfxLibrary.h"
#include "world/CollisionSystem.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

const char* UnitKindName(UnitKind kind) {
    switch (kind) {
        case UnitKind::TrainingDummy: return "Training Dummy";
        case UnitKind::MovingTarget: return "Moving Target";
        case UnitKind::SparringDummy: return "Sparring Dummy";
        case UnitKind::Wild: return "Wild Animal";
    }
    return "Target";
}

void UnitSystem::SpawnTrainingGround(const World& world, const TrainingGroundConfig& config) {
    config_ = config;
    units_.clear();
    if (!config.enabled) return;
    const Vector2 c = world.TrainingCenter();
    const float r = config.radius;
    int nextId = 0;

    auto add = [&](UnitKind kind, Vector2 pos, float hp, float radius) -> Unit& {
        Unit u;
        u.id = nextId++;
        u.kind = kind;
        u.position = pos;
        u.home = pos;
        u.maxHp = hp;
        u.hp = hp;
        u.radius = radius;
        u.defense = config.dummyDefense;
        u.facing = kPi;  // face the spawn (west)
        units_.push_back(u);
        return units_.back();
    };

    for (int i = 0; i < config.dummies; ++i) {
        const float t = config.dummies > 1 ? static_cast<float>(i) / static_cast<float>(config.dummies - 1) : 0.5f;
        add(UnitKind::TrainingDummy, {c.x - r * 0.15f, c.y + Lerp(-r * 0.55f, r * 0.55f, t)}, config.dummyHp, 30.0f);
    }
    for (int i = 0; i < config.movingTargets; ++i) {
        const float y = c.y + (i % 2 == 0 ? -r * 0.35f : r * 0.35f) + static_cast<float>(i / 2) * 50.0f;
        Unit& u = add(UnitKind::MovingTarget, {c.x + r * 0.3f, y}, config.movingTargetHp, 28.0f);
        u.moveSpeed = config.movingTargetSpeed;
        u.patrolA = {c.x + r * 0.05f, y};
        u.patrolB = {c.x + r * 0.7f, y};
        u.patrolForward = i % 2 == 0;
    }
    for (int i = 0; i < config.sparringDummies; ++i) {
        add(UnitKind::SparringDummy, {c.x + r * 0.62f, c.y + static_cast<float>(i) * 90.0f}, config.dummyHp, 32.0f);
    }
}

int UnitSystem::AddUnit(const Unit& unit) {
    for (std::size_t i = 0; i < units_.size(); ++i) {
        if (units_[i].kind == UnitKind::Wild && units_[i].slotFree) {
            const int generation = units_[i].generation + 1;
            units_[i] = unit;
            units_[i].id = static_cast<int>(i);
            units_[i].generation = generation;
            return static_cast<int>(i);
        }
    }
    Unit u = unit;
    u.id = static_cast<int>(units_.size());
    units_.push_back(u);
    return u.id;
}

std::vector<UnitSystem::Death> UnitSystem::TakeDeaths() {
    std::vector<Death> out;
    out.swap(deaths_);
    return out;
}

void UnitSystem::Update(float dt, World& world, CollisionSystem& collision, Player& player, EffectsSystem& effects) {
    clock_ += dt;
    for (Unit& u : units_) {
        if (u.kind == UnitKind::Wild && (u.dormant || !u.alive)) continue;  // WildlifeSystem owns them
        if (u.kind == UnitKind::Wild) u.alert = std::max(0.0f, u.alert - dt * 0.8f);
        u.hitFlash = std::max(0.0f, u.hitFlash - dt * 5.0f);
        u.wobble = std::max(0.0f, u.wobble - dt * 3.0f);
        u.iceChillVisual = std::max(0.0f, u.iceChillVisual - dt);
        u.attackAnim = std::max(0.0f, u.attackAnim - dt * 3.0f);
        u.dpsTimer += dt;
        if (u.dpsTimer >= 3.0f) {
            u.lastDps = u.damageWindow / u.dpsTimer;
            u.damageWindow = 0.0f;
            u.dpsTimer = 0.0f;
        }

        if (!u.alive) {
            u.wasPetrified = false;
            u.iceChillVisual = 0.0f;
            u.brittleFreezeSound = false;
            u.respawnTimer -= dt;
            if (u.respawnTimer <= 0.0f) {
                u.alive = true;
                u.hp = u.maxHp;
                u.position = u.home;
                u.knockVelocity = {0.0f, 0.0f};
                u.status.Clear();
                effects.Ring(u.position, 60.0f, Color{255, 240, 200, 255}, 0.4f);
            }
            continue;
        }

        // Damage / healing over time from statuses.
        const bool wasFrozen = u.status.Has(StatusType::Freeze);
        const StatusTick tick = u.status.Update(dt);
        if (wasFrozen && !u.status.Has(StatusType::Freeze)) {
            vfx::FreezeBreak(effects, u.position, u.radius, u.brittleFreezeSound);
            u.brittleFreezeSound = false;
        }
        if (tick.ready && tick.damage > 0.0f) {
            Damage(u.id, tick.damage, StatusColor(tick.mainSource), effects, true);
            if (tick.mainSource == StatusType::Burn || tick.mainSource == StatusType::Inferno) vfx::BurnTick(effects, u.position);
            if (tick.mainSource == StatusType::Poison) {
                const StatusEffect* poison = u.status.Find(StatusType::Poison);
                vfx::PoisonTick(effects, u.position, poison != nullptr ? poison->stacks : 1);
            }
            if (!u.alive) continue;
        }
        // Petrify wearing off: the stone shell cracks and falls apart (visual + sound only).
        const bool petrified = u.status.Has(StatusType::Petrify);
        if (u.wasPetrified && !petrified) vfx::PetrifyBreak(effects, u.position, u.radius);
        u.wasPetrified = petrified;

        // Knockback slides the unit; dummies spring back to their post.
        if (LengthSq(u.knockVelocity) > 1.0f) {
            u.position = Add(u.position, Scale(u.knockVelocity, dt));
            u.knockVelocity = Scale(u.knockVelocity, std::exp(-7.0f * dt));
        }
        if (u.kind == UnitKind::Wild) {
            // moved by WildlifeSystem; only knockback and collision here
        } else if (u.kind != UnitKind::MovingTarget) {
            u.position = Lerp(u.position, u.home, ExpSmoothing(2.5f, dt));
        } else if (u.status.CanMove()) {
            const Vector2 goal = u.patrolForward ? u.patrolB : u.patrolA;
            const Vector2 to = Sub(goal, u.position);
            const float dist = Length(to);
            const float step = u.moveSpeed * u.status.MoveMultiplier() * dt;
            if (dist <= step + 1.0f) {
                u.patrolForward = !u.patrolForward;
            } else {
                u.position = Add(u.position, Scale(to, step / dist));
                u.facing = std::atan2(to.y, to.x);
            }
        }
        collision.ResolveCircle(world, u.position, u.radius, 2);

        // The sparring dummy taps the player so healing and shields can be tested.
        if (u.kind == UnitKind::SparringDummy) {
            u.attackTimer -= dt;
            const float reach = config_.sparringRange + player.Radius() + u.radius;
            if (u.attackTimer <= 0.0f && u.status.CanAct() &&
                DistanceSq(u.position, player.Position()) < reach * reach) {
                u.attackTimer = config_.sparringInterval;
                u.attackAnim = 1.0f;
                u.facing = std::atan2(player.Position().y - u.position.y, player.Position().x - u.position.x);
                const float shieldBefore = player.Status().ShieldAmount();
                const float taken = player.TakeDamage(config_.sparringDamage);
                const float absorbed = shieldBefore - player.Status().ShieldAmount();
                const Vector2 p{player.Position().x, player.Position().y - 40.0f};
                if (absorbed > 0.5f) effects.Text(p, "-" + std::to_string(static_cast<int>(absorbed + 0.5f)) + " Shield",
                                                  StatusColor(StatusType::Shield), 18.0f, 0.8f);
                if (taken > 0.0f) effects.Text(p, "-" + std::to_string(static_cast<int>(taken + 0.5f)),
                                               Color{255, 110, 100, 255}, 22.0f, 0.8f);
            }
        }
    }
}

DamageResult UnitSystem::Damage(int id, float rawDamage, Color numberColor, EffectsSystem& effects, bool smallNumber,
                                DamageSource source) {
    DamageResult result;
    Unit* u = Get(id);
    if (u == nullptr || !u->alive || rawDamage <= 0.0f) return result;
    if (u->kind == UnitKind::Wild) {
        u->lastHit = source;
        if (source == DamageSource::Pet) {
            u->lastPetTouch = clock_;
        } else {
            u->lastPlayerHit = clock_;
        }
        u->dormant = false;
    }
    const float reduced = rawDamage * 100.0f / (100.0f + std::max(0.0f, u->EffectiveDefense()));
    const float dealt = std::min(u->hp, u->status.AbsorbDamage(reduced));
    u->hp -= dealt;
    u->hitFlash = 1.0f;
    u->wobble = std::min(1.0f, u->wobble + 0.6f);
    u->damageWindow += dealt;
    result.dealt = dealt;

    const int shown = std::max(1, static_cast<int>(std::lround(dealt)));
    effects.Text({u->position.x, u->position.y - u->radius - 14.0f}, std::to_string(shown), numberColor,
                 smallNumber ? 18.0f : 26.0f, smallNumber ? 0.7f : 0.9f);

    if (u->hp <= 0.0f && u->kind == UnitKind::Wild) {
        // A wild animal falls: a soft puff and a few motes; WildlifeSystem respawns it elsewhere later.
        u->hp = 0.0f;
        u->alive = false;
        result.defeated = true;
        Death d;
        d.id = u->id;
        d.species = u->species;
        d.position = u->position;
        d.killer = source;
        d.petHelped = clock_ - u->lastPetTouch <= assistWindow_;
        d.playerHelped = clock_ - u->lastPlayerHit <= assistWindow_;
        deaths_.push_back(d);
        BurstStyle puff;
        puff.colorA = Color{236, 226, 206, 255};
        puff.colorB = Color{196, 182, 160, 255};
        puff.speedMin = 40.0f;
        puff.speedMax = 150.0f;
        puff.sizeMin = 5.0f;
        puff.sizeMax = 11.0f;
        puff.life = 0.9f;
        effects.Burst(u->position, 16, puff);
        effects.Ring(u->position, u->radius * 1.6f, Color{255, 246, 220, 255}, 0.45f);
        return result;
    }
    if (u->hp <= 0.0f) {
        u->hp = 0.0f;
        u->alive = false;
        u->respawnTimer = config_.respawnSeconds;
        result.defeated = true;
        BurstStyle pieces;
        pieces.colorA = Color{214, 180, 110, 255};
        pieces.colorB = Color{150, 110, 60, 255};
        pieces.squares = true;
        pieces.speedMin = 80.0f;
        pieces.speedMax = 240.0f;
        pieces.life = 0.8f;
        effects.Burst(u->position, 20, pieces);
        effects.Text({u->position.x, u->position.y - 50.0f}, "Defeated!", Color{255, 236, 160, 255}, 24.0f, 1.2f);
    }
    return result;
}

void UnitSystem::Knockback(int id, Vector2 direction, float strength) {
    Unit* u = Get(id);
    if (u == nullptr || !u->alive || strength <= 0.0f) return;
    const float scale = u->isBoss ? 0.3f : 1.0f;
    u->knockVelocity = Add(u->knockVelocity, Scale(Normalize(direction), strength * 6.0f * scale));
    u->status.Apply(StatusType::Knockback, 0.25f, 1.0f);
    u->wobble = 1.0f;
}

void UnitSystem::ApplyStatus(int id, StatusType type, float duration, float strength, float strength2, int maxStacks) {
    Unit* u = Get(id);
    if (u == nullptr || !u->alive) return;
    if (u->kind == UnitKind::Wild) {
        u->lastPetTouch = clock_;  // crowd control by the pet counts as an assist
        u->dormant = false;
    }
    u->status.Apply(type, duration, strength, strength2, maxStacks, u->isBoss);
}

int UnitSystem::UnitAt(Vector2 point, float extraRadius) const {
    int best = -1;
    float bestDist = std::numeric_limits<float>::max();
    for (const Unit& u : units_) {
        if (!u.alive) continue;
        const float d = Distance(point, u.position);
        if (d <= u.radius + extraRadius && d < bestDist) {
            bestDist = d;
            best = u.id;
        }
    }
    return best;
}

int UnitSystem::NearestTo(Vector2 point, float maxDistance, const std::vector<int>& exclude) const {
    int best = -1;
    float bestDist = maxDistance;
    for (const Unit& u : units_) {
        if (!u.alive || std::find(exclude.begin(), exclude.end(), u.id) != exclude.end()) continue;
        const float d = Distance(point, u.position) - u.radius;
        if (d <= bestDist) {
            bestDist = d;
            best = u.id;
        }
    }
    return best;
}

bool UnitSystem::IsAlive(int id) const {
    const Unit* u = Get(id);
    return u != nullptr && u->alive;
}

Unit* UnitSystem::Get(int id) {
    if (id < 0 || id >= static_cast<int>(units_.size())) return nullptr;
    return &units_[static_cast<std::size_t>(id)];
}

const Unit* UnitSystem::Get(int id) const {
    if (id < 0 || id >= static_cast<int>(units_.size())) return nullptr;
    return &units_[static_cast<std::size_t>(id)];
}

}  // namespace elymon
