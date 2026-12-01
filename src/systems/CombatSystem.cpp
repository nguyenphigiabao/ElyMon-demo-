#include "systems/CombatSystem.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "systems/EffectsSystem.h"
#include "systems/UnitSystem.h"
#include "systems/VfxLibrary.h"
#include "systems/ElementVfx.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
Color MixColor(Color a, Color b, float t) {
    auto lerp = [t](unsigned char x, unsigned char y) {
        return static_cast<unsigned char>(std::lround(static_cast<float>(x) + (static_cast<float>(y) - x) * t));
    };
    return Color{lerp(a.r, b.r), lerp(a.g, b.g), lerp(a.b, b.b), 255};
}

bool HitsWorld(const World& world, Vector2 p, float radius, std::vector<int>& scratch) {
    world.QueryColliders(p, radius, scratch);
    for (int id : scratch) {
        const WorldProp& prop = world.Props()[static_cast<std::size_t>(id)];
        if (!prop.active) continue;
        const float r = prop.colliderRadius + radius;
        if (DistanceSq(p, prop.position) < r * r) return true;
    }
    return false;
}

float AngleDiff(float a, float b) {
    float d = std::fmod(a - b + kPi, kTau);
    if (d < 0.0f) d += kTau;
    return std::fabs(d - kPi);
}

// First contact of a moving circle against a stationary circle (normalized step).
// Used by the large Inferno orb so it cannot tunnel through a trunk at low FPS.
float SweepCircle(Vector2 from, Vector2 step, Vector2 center, float radius) {
    const Vector2 rel = Sub(from, center);
    const float c = LengthSq(rel) - radius * radius;
    if (c <= 0.0f) return 0.0f;
    const float a = LengthSq(step);
    if (a < 0.0001f) return 2.0f;
    const float b = rel.x * step.x + rel.y * step.y;
    const float disc = b * b - a * c;
    if (disc < 0.0f) return 2.0f;
    const float t = (-b - std::sqrt(disc)) / a;
    return t >= 0.0f && t <= 1.0f ? t : 2.0f;
}
}  // namespace

Color CombatSystem::ElementColor(Element e) {
    switch (e) {
        case Element::Fire: return Color{255, 122, 48, 255};
        case Element::Ice: return Color{132, 224, 255, 255};
        case Element::Water: return Color{70, 150, 255, 255};
        case Element::Earth: return Color{176, 128, 78, 255};
        case Element::Lightning: return Color{255, 214, 58, 255};
        case Element::Poison: return Color{166, 96, 224, 255};
        case Element::Magma: return Color{255, 90, 30, 255};
        case Element::Glacial: return Color{150, 220, 255, 255};
        case Element::Tidal: return Color{40, 160, 230, 255};
        case Element::Quake: return Color{140, 100, 60, 255};
        case Element::Thunder: return Color{255, 230, 90, 255};
        case Element::Blight: return Color{120, 60, 170, 255};
        default: return Color{235, 235, 235, 255};
    }
}

Color CombatSystem::ElementAccent(Element e) {
    switch (e) {
        case Element::Fire: return Color{255, 224, 96, 255};
        case Element::Ice: return Color{245, 252, 255, 255};
        case Element::Water: return Color{160, 240, 235, 255};
        case Element::Earth: return Color{130, 176, 84, 255};
        case Element::Lightning: return Color{255, 255, 235, 255};
        case Element::Poison: return Color{156, 226, 64, 255};
        default: return Color{255, 255, 255, 255};
    }
}

void CombatSystem::Clear() {
    projectiles_.clear();
    zones_.clear();
}

void CombatSystem::RemapProps(const std::vector<int>& remap) {
    if (remap.empty()) return;
    for (GroundZone& z : zones_) {
        std::vector<int> kept;
        for (int id : z.burningProps) {
            if (id >= 0 && id < static_cast<int>(remap.size()) && remap[static_cast<std::size_t>(id)] >= 0) {
                kept.push_back(remap[static_cast<std::size_t>(id)]);
            }
        }
        z.burningProps = std::move(kept);
    }
}

void CombatSystem::ApplyHit(int unitId, const HitPayload& h, Vector2 from, UnitSystem& units, EffectsSystem& effects) {
    const Unit* u = units.Get(unitId);
    if (u == nullptr || !u->alive) return;
    const Vector2 target = u->position;
    if (h.damage > 0.0f) {
        const Color number = MixColor(Color{255, 255, 255, 255}, ElementColor(h.element), 0.35f);
        units.Damage(unitId, h.damage, number, effects);
        if (!units.IsAlive(unitId)) return;
    }
    if (h.burnDps > 0.0f && h.burnDuration > 0.0f) units.ApplyStatus(unitId, StatusType::Burn, h.burnDuration, h.burnDps, 0.0f, h.burnStacks);
    if (h.infernoDps > 0.0f && h.infernoDuration > 0.0f) {
        units.ApplyStatus(unitId, StatusType::Inferno, h.infernoDuration, h.infernoDps);
    }
    if (h.poisonDps > 0.0f && h.poisonDuration > 0.0f) {
        units.ApplyStatus(unitId, StatusType::Poison, h.poisonDuration, h.poisonDps, 0.0f, h.poisonStacks);
    }
    if (h.slowPct > 0.0f && h.slowDuration > 0.0f) {
        const bool chilled = u->status.Has(StatusType::Chill);
        units.ApplyStatus(unitId, StatusType::Chill, h.slowDuration, h.slowPct);
        if (h.element == Element::Ice) {
            Unit* iced = units.Get(unitId);
            iced->iceChillVisual = std::max(iced->iceChillVisual, h.slowDuration);
            if (!chilled) vfx::ChillOn(effects, target, u->radius, h.brittleIceSound);
        }
    }
    if (h.stunDuration > 0.0f) units.ApplyStatus(unitId, StatusType::Shock, h.stunDuration, 1.0f);
    if (h.freezeDuration > 0.0f) {
        const bool frozen = u->status.Has(StatusType::Freeze);
        units.ApplyStatus(unitId, StatusType::Freeze, h.freezeDuration, 1.0f);
        if (!frozen && u->status.Has(StatusType::Freeze)) {
            units.Get(unitId)->brittleFreezeSound = h.brittleIceSound;
            vfx::FreezeOn(effects, target, u->radius, h.brittleIceSound);
        }
    }
    if (h.petrifyDuration > 0.0f) {
        const bool petrified = u->status.Has(StatusType::Petrify);  // a refresh does not re-form the stone
        units.ApplyStatus(unitId, StatusType::Petrify, h.petrifyDuration, 1.0f);
        const Unit* stone = units.Get(unitId);
        if (!petrified && stone != nullptr && stone->status.Has(StatusType::Petrify)) {
            vfx::PetrifyOn(effects, stone->position, stone->radius);
        }
    }
    if (h.decayDuration > 0.0f) units.ApplyStatus(unitId, StatusType::Decay, h.decayDuration, h.decayHealPct, h.decayDefPct);
    if (h.knockback > 0.0f) units.Knockback(unitId, Sub(target, from), h.knockback);
}

int CombatSystem::HitCircle(Vector2 center, float radius, const HitPayload& payload, UnitSystem& units,
                            EffectsSystem& effects) {
    int count = 0;
    for (const Unit& u : units.Units()) {
        if (!u.alive) continue;
        const float r = radius + u.radius;
        if (DistanceSq(center, u.position) <= r * r) {
            ApplyHit(u.id, payload, center, units, effects);
            ++count;
        }
    }
    return count;
}

int CombatSystem::HitCone(Vector2 origin, float angle, float spread, float range, const HitPayload& payload,
                          UnitSystem& units, EffectsSystem& effects) {
    int count = 0;
    for (const Unit& u : units.Units()) {
        if (!u.alive) continue;
        const Vector2 to = Sub(u.position, origin);
        const float dist = Length(to);
        if (dist > range + u.radius) continue;
        const float slack = dist > 1.0f ? std::atan(u.radius / dist) : kPi;
        if (AngleDiff(std::atan2(to.y, to.x), angle) <= spread * 0.5f + slack) {
            ApplyHit(u.id, payload, origin, units, effects);
            ++count;
        }
    }
    return count;
}

void CombatSystem::Explode(const Projectile& p, const World& world, UnitSystem& units, EffectsSystem& effects) {
    HitCircle(p.position, p.explodeRadius, p.payload, units, effects);
    if (p.look == ProjectileLook::InfernoOrb) {
        GroundZone z;
        z.element = Element::Fire; z.position = p.position; z.radius = p.explodeRadius;
        z.duration = z.remaining = p.groundDuration;
        z.tickInterval = z.tickTimer = p.groundTickInterval;
        z.tick.element = Element::Fire;
        z.tick.damage = p.groundDps * z.tickInterval;
        z.tick.infernoDps = p.payload.infernoDps;
        z.tick.infernoDuration = 0.6f; // entrants ignite; initial hits keep their full 7s
        z.visual = 4;
        std::vector<int> candidates;
        world.QueryVisible({z.position.x - z.radius, z.position.y - z.radius, z.radius * 2.0f, z.radius * 2.0f}, candidates);
        for (int id : candidates) {
            const auto& prop = world.Props()[static_cast<std::size_t>(id)];
            if (!prop.active || (prop.kind != PropKind::Tree && prop.kind != PropKind::Log &&
                                prop.kind != PropKind::Rock && prop.kind != PropKind::Bush)) continue;
            const float reach = z.radius + std::max(prop.colliderRadius, prop.radius * 0.35f);
            if (DistanceSq(z.position, prop.position) <= reach * reach) z.burningProps.push_back(id);
        }
        AddZone(z);
        vfx::InfernoImpact(effects, p.position, p.explodeRadius, p.groundDuration);
        return;
    }
    if (p.look == ProjectileLook::Fireball) {
        vfx::FireballExplode(effects, p.position, p.explodeRadius);
        return;
    }
    if (p.look == ProjectileLook::PoisonOrb) {
        vfx::PoisonOrbBurst(effects, p.position, p.explodeRadius);
        return;
    }
    effects.Ring(p.position, p.explodeRadius, ElementColor(p.element), 0.35f);
    BurstStyle burst;
    burst.colorA = ElementColor(p.element);
    burst.colorB = ElementAccent(p.element);
    burst.speedMin = 60.0f;
    burst.speedMax = p.explodeRadius * 3.5f;
    burst.sizeMin = 3.0f;
    burst.sizeMax = 7.0f;
    burst.life = 0.5f;
    effects.Burst(p.position, 18, burst);
}

void CombatSystem::SpawnTrail(const Projectile& p, EffectsSystem& effects) {
    BurstStyle trail;
    trail.colorA = ElementColor(p.element);
    trail.colorB = ElementAccent(p.element);
    trail.speedMin = 5.0f;
    trail.speedMax = 40.0f;
    trail.sizeMin = p.radius * 0.25f;
    trail.sizeMax = p.radius * 0.5f;
    trail.life = 0.35f;
    trail.squares = p.look == ProjectileLook::Stone || p.look == ProjectileLook::Boulder;
    effects.Burst(p.position, 1, trail);
}

CombatEvents CombatSystem::Update(float dt, const World& world, UnitSystem& units, const Pet* pet,
                                  EffectsSystem& effects) {
    CombatEvents events;
    std::vector<int> scratch;

    for (Projectile& p : projectiles_) {
        if (!p.alive) continue;
        p.age += dt;
        p.spin += dt * 8.0f;

        if (p.homingPet) {
            if (pet == nullptr || pet->IsKnockedOut()) {
                p.alive = false;
                continue;
            }
            const Vector2 to = Sub(pet->position, p.position);
            const float dist = Length(to);
            if (dist <= pet->Radius() + p.radius) {
                p.alive = false;
                ++events.applesDelivered;
                continue;
            }
            p.velocity = Scale(to, p.speed / std::max(1.0f, dist));
        } else if (p.homingUnit >= 0) {
            const Unit* u = units.Get(p.homingUnit);
            if (u != nullptr && u->alive) {
                const Vector2 to = Sub(u->position, p.position);
                p.velocity = Scale(Normalize(to), p.speed);
            }
        }

        const Vector2 previous = p.position;
        const bool inferno = p.look == ProjectileLook::InfernoOrb;
        const bool tidal=p.look==ProjectileLook::TidalWave;
        Vector2 step = Scale(p.velocity, dt);
        if(tidal && Length(step)>p.range-p.traveled)step=Scale(Normalize(step),std::max(0.0f,p.range-p.traveled));
        if (inferno && Length(step) > p.range - p.traveled) step = Scale(Normalize(step), std::max(0.0f, p.range - p.traveled));
        p.position = Add(p.position, step);
        p.traveled += Length(step);
        const bool fireLook = p.look == ProjectileLook::FlameBolt || p.look == ProjectileLook::Fireball || inferno;
        const bool venomLook = p.look == ProjectileLook::Venom || p.look == ProjectileLook::PoisonOrb;
        const bool iceLook = p.look == ProjectileLook::Feather || p.look == ProjectileLook::Shard;
        const bool newLook=p.element==Element::Water || p.element==Element::Earth;
        if (fireLook || venomLook || iceLook || newLook) {
            // Visual-only comet tail history (60 Hz) and the travel emitter.
            p.trailTimer += dt;
            if (p.trailTimer >= 1.0f / 60.0f) {
                p.trailTimer = 0.0f;
                for (int i = static_cast<int>(p.trail.size()) - 1; i > 0; --i) p.trail[static_cast<std::size_t>(i)] = p.trail[static_cast<std::size_t>(i - 1)];
                p.trail[0] = p.position;
                p.trailCount = std::min(p.trailCount + 1, static_cast<int>(p.trail.size()));
            }
            if(newLook) {
                vfx::ElementTravel(effects,p.element,p.position,p.velocity,p.homingUnit>=0,dt,p.fxAccum);
            } else if (fireLook) {
                vfx::FireTravel(effects, p.position, p.velocity, p.radius, p.look == ProjectileLook::Fireball || inferno, dt, p.fxAccum);
            } else if (iceLook) {
                vfx::IceTravel(effects, p.position, p.velocity, p.look == ProjectileLook::Shard, dt, p.fxAccum);
            } else {
                vfx::VenomTravel(effects, p.position, p.velocity, p.radius, p.look == ProjectileLook::PoisonOrb, dt, p.fxAccum);
            }
        } else if (static_cast<int>(p.age * 60.0f) % 2 == 0) {
            SpawnTrail(p, effects);
        }
        if (p.homingPet) continue;
        if(tidal){
            // Sweep a flat wave front: rectangular strip of width150, no spherical end-cap.
            const Vector2 axis=Normalize(p.velocity),side{-axis.y,axis.x};
            for(const auto& u:units.Units()){
                if(!u.alive || std::find(p.hits.begin(),p.hits.end(),u.id)!=p.hits.end())continue;
                const Vector2 rel=Sub(u.position,previous);
                const float along=rel.x*axis.x+rel.y*axis.y,across=std::fabs(rel.x*side.x+rel.y*side.y);
                if(along>=-u.radius && along<=Length(step)+u.radius && across<=p.radius+u.radius){
                    ApplyHit(u.id,p.payload,Sub(u.position,axis),units,effects);p.hits.push_back(u.id);
                    vfx::ElementHit(effects,Element::Water,u.position,false);
                }
            }
            if(p.traveled>=p.range-.001f){p.alive=false;effects.Sound("water/tidal_end",p.position,4,.7f);}
            continue;
        }

        if (inferno) {
            float contact = 2.0f;
            for (const Unit& u : units.Units()) {
                if (u.alive) contact = std::min(contact, SweepCircle(previous, step, u.position, p.radius + u.radius));
            }
            world.QueryColliders(Add(previous, Scale(step, 0.5f)), Length(step) * 0.5f + p.radius, scratch);
            for (int id : scratch) {
                const auto& prop = world.Props()[static_cast<std::size_t>(id)];
                if (prop.active) contact = std::min(contact, SweepCircle(previous, step, prop.position, p.radius + prop.colliderRadius));
            }
            if (contact <= 1.0f || p.traveled >= p.range - 0.001f) {
                if (contact <= 1.0f) p.position = Add(previous, Scale(step, contact));
                Explode(p, world, units, effects);
                p.alive = false;
            }
            continue;
        }

        // Units
        for (const Unit& u : units.Units()) {
            if (!u.alive || std::find(p.hits.begin(), p.hits.end(), u.id) != p.hits.end()) continue;
            if (p.homingUnit >= 0 && u.id != p.homingUnit) continue;
            const float r = p.radius + u.radius;
            if (DistanceSq(p.position, u.position) > r * r) continue;
            if (p.explodeRadius > 0.0f) {
                Explode(p, world, units, effects);
                p.alive = false;
                break;
            }
            ApplyHit(u.id, p.payload, Sub(p.position, p.velocity), units, effects);
            if(newLook){vfx::ElementHit(effects,p.element,p.position,p.homingUnit>=0);p.hits.push_back(u.id);if(!p.pierce){p.alive=false;break;}continue;}
            if (p.look == ProjectileLook::FlameBolt || p.look == ProjectileLook::Venom || iceLook) {
                if (p.look == ProjectileLook::FlameBolt) vfx::FlameShotHit(effects, p.position);
                else if (iceLook) vfx::IceHit(effects, p.position, p.look == ProjectileLook::Shard);
                else vfx::VenomShotHit(effects, p.position);
                p.hits.push_back(u.id);
                if (!p.pierce) {
                    p.alive = false;
                    break;
                }
                continue;
            }
            BurstStyle hit;
            hit.colorA = ElementColor(p.element);
            hit.colorB = ElementAccent(p.element);
            hit.speedMin = 40.0f;
            hit.speedMax = 160.0f;
            hit.life = 0.35f;
            effects.Burst(p.position, 7, hit);
            p.hits.push_back(u.id);
            if (!p.pierce) {
                p.alive = false;
                break;
            }
        }
        if (!p.alive) continue;

        // Trees and rocks stop skill shots (homing basic attacks fly over them).
        const bool blocked = p.homingUnit < 0 && HitsWorld(world, p.position, p.radius * 0.6f, scratch);
        if (blocked || p.traveled >= p.range) {
            if(newLook)vfx::ElementHit(effects,p.element,p.position,p.homingUnit>=0);
            if (iceLook) vfx::IceHit(effects, p.position, p.look == ProjectileLook::Shard);
            // A basic attack that lost its target fizzles visibly instead of vanishing.
            if (p.look == ProjectileLook::FlameBolt) vfx::FlameShotHit(effects, p.position);
            if (p.look == ProjectileLook::Venom) vfx::VenomShotHit(effects, p.position);
            if (p.explodeRadius > 0.0f) Explode(p, world, units, effects);
            p.alive = false;
        }
    }
    projectiles_.erase(std::remove_if(projectiles_.begin(), projectiles_.end(), [](const Projectile& p) { return !p.alive; }),
                       projectiles_.end());

    for (GroundZone& z : zones_) {
        if(z.strikes>0){
            z.age+=dt;z.remaining-=dt;
            while(z.strikesDone<z.strikes && z.age+0.0001f>=z.strikesDone*z.tickInterval){
                // Each storm pulse strikes all currently living targets in the area.
                for (const auto& u : units.Units()) {
                    if (!u.alive || DistanceSq(u.position,z.position) > (z.radius+u.radius)*(z.radius+u.radius)) continue;
                    const Vector2 at = u.position;
                    ApplyHit(u.id,z.tick,z.position,units,effects);
                    vfx::ElectricStrike(effects,{at.x-30,at.y-210},at,true);
                }
                ++z.strikesDone;
            }
            continue;
        }
        z.remaining -= dt;
        z.age += dt;
        z.tickTimer -= dt;
        if (z.tickTimer <= 0.0f) {
            z.tickTimer += z.tickInterval;
            HitCircle(z.position, z.radius, z.tick, units, effects);
        }
        // Element particles rising from the zone.
        if (z.visual == 2 || z.visual == 4) {
            vfx::InfernoBurning(effects, z.position, z.radius, std::min(1.0f, z.remaining / 0.6f), dt, z.fxAccum);
            if (z.visual == 4 && z.remaining <= 0.0f) effects.Sound("fire/fizzle", z.position, 2, 0.4f);
        } else if (z.element == Element::Fire && z.small) {
            vfx::FireTrailPatch(effects, z.position, z.radius, dt, z.fxAccum);
        } else if (z.element == Element::Poison && !z.small) {
            vfx::ToxicPoolTick(effects, z.position, z.radius, std::min({1.0f, z.age / 0.3f, z.remaining / 0.6f}), dt, z.fxAccum);
            if (z.remaining <= 0.0f) vfx::ToxicPoolEnd(effects, z.position, z.radius);
        } else if (z.element == Element::Ice) {
            vfx::FrozenFieldTick(effects, z.position, z.radius, dt, z.fxAccum);
            if (z.remaining <= 0.0f) {
                if (z.visual == 3) effects.Sound("ice/fracture_thaw", z.position, 3, 0.55f);
                else vfx::FrozenFieldEnd(effects, z.position, z.radius);
            }
        } else if (static_cast<int>(z.age * 30.0f) % (z.small ? 4 : 2) == 0) {
            BurstStyle mote;
            mote.colorA = ElementColor(z.element);
            mote.colorB = ElementAccent(z.element);
            mote.speedMin = 10.0f;
            mote.speedMax = 50.0f;
            mote.sizeMin = 2.0f;
            mote.sizeMax = z.small ? 4.0f : 5.0f;
            mote.life = 0.6f;
            const float a = z.age * 7.3f;
            const float d = z.radius * 0.8f * std::fabs(std::sin(z.age * 3.1f));
            effects.Burst(Add(z.position, Scale(FromAngle(a), d)), 1, mote);
        }
        if (z.remaining <= 0.0f && z.endFreeze > 0.0f) {
            HitPayload freeze;
            freeze.element = z.element;
            freeze.freezeDuration = z.endFreeze;
            const int frozen = HitCircle(z.position, z.radius, freeze, units, effects);
            if (frozen > 0 && z.element != Element::Ice) effects.Ring(z.position, z.radius, Color{220, 248, 255, 255}, 0.5f);
        }
    }
    zones_.erase(std::remove_if(zones_.begin(), zones_.end(), [](const GroundZone& z) { return z.remaining <= 0.0f; }),
                 zones_.end());
    return events;
}

}  // namespace elymon
