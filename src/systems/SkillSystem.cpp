#include "systems/SkillSystem.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "core/Config.h"
#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "entities/Player.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"
#include "systems/UnitSystem.h"
#include "systems/VfxLibrary.h"
#include "systems/ElementVfx.h"

namespace elymon {

using namespace elymon::math;

namespace {
ProjectileLook LookFor(Element e, bool basic) {
    switch (e) {
        case Element::Fire: return basic ? ProjectileLook::FlameBolt : ProjectileLook::Fireball;
        case Element::Ice: return basic ? ProjectileLook::Feather : ProjectileLook::Shard;
        case Element::Water: return basic ? ProjectileLook::Bubble : ProjectileLook::WaterJet;
        case Element::Earth: return basic ? ProjectileLook::Stone : ProjectileLook::Boulder;
        case Element::Poison: return basic ? ProjectileLook::Venom : ProjectileLook::PoisonOrb;
        default: return ProjectileLook::Orb;
    }
}

constexpr Color kHealText{120, 240, 130, 255};
constexpr Color kShieldText{130, 200, 255, 255};
constexpr Color kBuffText{255, 236, 140, 255};

// Visual area of a charging Ultimate (same numbers as the gameplay hit test).
vfx::ChargeArea ChargeAreaOf(const Pet& pet, const SkillData& s, int r) {
    vfx::ChargeArea area;
    area.at = pet.position;
    Vector2 dir = Sub(pet.chargeAim, pet.position);
    area.angle = LengthSq(dir) < 1.0f ? pet.facing : std::atan2(dir.y, dir.x);
    area.radius = s.Get("radius", r, 0.0f);
    area.range = s.Get("range", r, 0.0f);
    area.spread = s.Get("angle", r, 0.0f) * kDegToRad;
    if(s.id=="tidal_surge" || s.id=="earthen_rupture") area.angle=std::atan2(pet.chargeDirection.y,pet.chargeDirection.x);
    if(s.id=="thunderstorm") area.at=pet.chargeAim;
    if (s.id == "inferno") {
        area.angle = std::atan2(pet.chargeDirection.y, pet.chargeDirection.x);
        area.radius = s.Get("projectileRadius", r, 28.0f) * 1.5f;
    }
    return area;
}
}  // namespace

void SkillSystem::Init(const PetDatabase* database, const PetRulesConfig* rules) {
    db_ = database;
    rules_ = rules;
}

const SkillData* SkillSystem::Skill(const Pet& pet, SkillSlot slot) const {
    if (db_ == nullptr || !pet.Valid()) return nullptr;
    const std::string& id = pet.SkillId(slot);
    return id.empty() ? nullptr : db_->Skill(id);
}

const SkillData* SkillSystem::BasicAttack(const Pet& pet) const {
    return (db_ != nullptr && pet.Valid()) ? db_->Skill(pet.Data()->basicAttack) : nullptr;
}

const SkillData* SkillSystem::Passive(const Pet& pet) const {
    return (db_ != nullptr && pet.Valid()) ? db_->Skill(pet.Data()->passive) : nullptr;
}

HitPayload SkillSystem::Payload(const SkillData& s, int r, const Pet& pet) const {
    HitPayload h;
    h.element = s.element;
    h.brittleIceSound = s.id == "ice_shard" || s.id == "frost_wind" || s.id == "glacial_bloom";
    const float atk = pet.Attack();
    h.damage = s.Get("damage", r) + s.Get("attackScaling", r) * atk;
    if (s.Has("burnDps")) {
        h.burnDps = s.Get("burnDps", r) + s.Get("burnAttackScaling", r) * atk;
        h.burnDuration = s.Get("burnDuration", r, 3.0f);
        h.burnStacks = static_cast<int>(s.Get("maxStacks", r, 1.0f));
    }
    if (s.Has("infernoDps")) {
        h.infernoDps = s.Get("infernoDps", r);
        h.infernoDuration = s.Get("infernoDuration", r, 4.0f);
    }
    if (s.Has("poisonDps")) {
        h.poisonDps = s.Get("poisonDps", r) + s.Get("poisonAttackScaling", r) * atk;
        h.poisonDuration = s.Get("poisonDuration", r, 4.0f);
        h.poisonStacks = static_cast<int>(s.Get("maxStacks", r, 3.0f));
    }
    if (s.Has("slowPct")) {
        h.slowPct = s.Get("slowPct", r) / 100.0f;
        h.slowDuration = s.Get("slowDuration", r, 1.5f);
    }
    h.stunDuration = s.Get("stunDuration", r);
    if (s.behavior != SkillBehavior::GroundZone) h.freezeDuration = s.Get("freezeDuration", r);
    h.petrifyDuration = s.Get("petrifyDuration", r);
    h.knockback = s.Get("knockback", r);
    if (s.Has("healingReductionPct") || s.Has("defenseReductionPct")) {
        h.decayHealPct = s.Get("healingReductionPct", r) / 100.0f;
        h.decayDefPct = s.Get("defenseReductionPct", r) / 100.0f;
        h.decayDuration = s.Get("duration", r, 5.0f);
    }
    return h;
}

HitPayload SkillSystem::BasicPayload(const Pet& pet) const {
    HitPayload h;
    const SkillData* basic = BasicAttack(pet);
    h.element = basic != nullptr ? basic->element : Element::Neutral;
    h.damage = pet.Attack();
    const SkillData* passive = Passive(pet);
    if (passive != nullptr && passive->passive == PassiveEffect::OnHitStatus) {
        HitPayload extra = Payload(*passive, 0, pet);
        extra.damage = 0.0f;
        h.Merge(extra);
    }
    return h;
}

Vector2 SkillSystem::GroundPoint(const Pet& pet, const SkillData& skill, int r, Vector2 aim) const {
    const float range = skill.Get("range", r, 300.0f);
    const Vector2 to = Sub(aim, pet.position);
    const float dist = Length(to);
    if (dist <= range) return aim;
    return Add(pet.position, Scale(to, range / dist));
}

int SkillSystem::UnitTarget(const Pet& pet, const SkillData& skill, int r, Vector2 aim, const UnitSystem& units) const {
    const float range = skill.Get("range", r, 300.0f);
    // Prefer the enemy under / near the cursor, as long as it is in range of the pet.
    const int nearCursor = units.NearestTo(aim, 160.0f);
    if (const Unit* u = units.Get(nearCursor)) {
        if (Distance(u->position, pet.position) <= range + u->radius) return nearCursor;
    }
    if (pet.targetUnit >= 0 && units.IsAlive(pet.targetUnit)) {
        const Unit* u = units.Get(pet.targetUnit);
        if (Distance(u->position, pet.position) <= range + u->radius) return pet.targetUnit;
    }
    return units.NearestTo(pet.position, range);
}

CastResult SkillSystem::CanCast(const Pet& pet, SkillSlot slot) const {
    if (!pet.Valid()) return CastResult::NoSkill;
    if (pet.IsKnockedOut()) return CastResult::KnockedOut;
    if (Skill(pet, slot) == nullptr) return CastResult::NoSkill;
    if (pet.SkillRank(slot) <= 0) return CastResult::NotLearned;
    if (pet.Charging()) return CastResult::Charging;
    if (pet.CooldownRemaining(slot) > 0.0f) return CastResult::OnCooldown;
    if (!pet.status.CanCast() || pet.dashing) return CastResult::CannotAct;
    return CastResult::Cast;
}

CastResult SkillSystem::Cast(Pet& pet, SkillSlot slot, Vector2 aim, Player& player, UnitSystem& units,
                             CombatSystem& combat, EffectsSystem& effects) const {
    const CastResult check = CanCast(pet, slot);
    if (check != CastResult::Cast) return check;
    const SkillData& s = *Skill(pet, slot);
    const int r = pet.SkillRank(slot) - 1;
    Vector2 dir = Sub(aim, pet.position);
    if (LengthSq(dir) < 1.0f) dir = FromAngle(pet.facing);
    const float angle = std::atan2(dir.y, dir.x);

    // Ultimates with a charge: cooldown starts now, the effect fires in UpdateCharge.
    const float charge = s.Get("chargeTime", r);
    if (charge > 0.0f) {
        pet.chargeSlot = static_cast<int>(slot);
        pet.chargeRemaining = charge;
        pet.chargeTotal = charge;
        pet.chargeAim = aim;
        if(s.id=="thunderstorm") pet.chargeAim=GroundPoint(pet,s,r,aim);
        pet.chargeDirection = FromAngle(angle);
        pet.chargeFx = 0.0f;
        pet.StartCooldown(slot, s.Get("cooldown", r, 60.0f));
        pet.facing = angle;
        pet.castAnim = 1.0f;
        pet.castTimer = charge + (rules_ != nullptr ? rules_->castTime : 0.0f);  // stands still while charging
        vfx::UltimateChargeStart(effects, s.id, ChargeAreaOf(pet, s, r));
        return CastResult::Cast;
    }

    const CastResult result = Execute(pet, s, r, aim, player, units, combat, effects);
    if (result != CastResult::Cast) return result;
    pet.StartCooldown(slot, s.Get("cooldown", r, 8.0f));
    pet.facing = angle;
    pet.castAnim = 1.0f;
    if (!pet.dashing && rules_ != nullptr) pet.castTimer = rules_->castTime;
    return CastResult::Cast;
}

ChargeEvent SkillSystem::UpdateCharge(Pet& pet, float dt, Player& player, UnitSystem& units, CombatSystem& combat,
                                      EffectsSystem& effects) const {
    if (!pet.Charging()) return ChargeEvent::None;
    const SkillSlot slot = static_cast<SkillSlot>(pet.chargeSlot);
    const SkillData* s = Skill(pet, slot);
    auto cancel = [&](float cooldown) {
        pet.chargeSlot = -1;
        pet.chargeRemaining = 0.0f;
        pet.castTimer = 0.0f;
        pet.StartCooldown(slot, cooldown);
        if (s != nullptr && s->id == "glacial_bloom") {
            effects.Sound("ice/fracture_thaw", pet.position, 2, 0.4f);
        } else if(s != nullptr && (s->element==Element::Water || s->element==Element::Earth || s->element==Element::Lightning)) {
            vfx::ElementBuff(effects,s->element,pet.position,pet.Radius(),true);
        } else {
            vfx::ChargeFizzle(effects, pet.position, s != nullptr && s->element == Element::Poison);
        }
        return ChargeEvent::Cancelled;
    };
    if (s == nullptr) {
        pet.chargeSlot = -1;
        return ChargeEvent::None;
    }
    if (pet.IsKnockedOut()) return cancel(0.0f);
    if (!pet.status.CanCast()) return cancel(kChargeCancelCooldown);  // Freeze / Shock / Petrify / Silence

    const int r = std::max(0, pet.SkillRank(slot) - 1);
    pet.chargeRemaining -= dt;
    const float progress = 1.0f - std::max(0.0f, pet.chargeRemaining) / std::max(0.01f, pet.chargeTotal);
    vfx::UltimateCharge(effects, s->id, ChargeAreaOf(pet, *s, r), progress, dt, pet.chargeFx);
    if (pet.chargeRemaining > 0.0f) return ChargeEvent::None;

    pet.chargeSlot = -1;
    pet.chargeRemaining = 0.0f;
    Execute(pet, *s, r, pet.chargeAim, player, units, combat, effects);
    pet.castAnim = 1.0f;
    return ChargeEvent::Fired;
}

bool SkillSystem::HasOwnEffects(const SkillData& s) {
    // Elements with VFX v2 presets and their own sounds: all six starters (D3-D5). Other elements
    // (future pets) fall back to the Phase 3 Burst / Ring / Cone / Bolt effects in Execute().
    return s.element == Element::Fire || s.element == Element::Poison || s.element == Element::Ice ||
           s.element == Element::Water || s.element == Element::Earth || s.element == Element::Lightning;
}

CastResult SkillSystem::Execute(Pet& pet, const SkillData& s, int r, Vector2 aim, Player& player, UnitSystem& units,
                                CombatSystem& combat, EffectsSystem& effects) const {
    const bool fire = HasOwnEffects(s) && s.element == Element::Fire;
    const bool venom = HasOwnEffects(s) && s.element == Element::Poison;
    const bool ice = s.element == Element::Ice;
    const bool water=s.element==Element::Water, earth=s.element==Element::Earth, electric=s.element==Element::Lightning;
    const Color color = CombatSystem::ElementColor(s.element);
    const Color accent = CombatSystem::ElementAccent(s.element);

    Vector2 dir = Sub(aim, pet.position);
    if (LengthSq(dir) < 1.0f) dir = FromAngle(pet.facing);
    dir = Normalize(dir);
    if (s.id == "inferno" || s.id=="tidal_surge" || s.id=="earthen_rupture") dir = pet.chargeDirection;
    const float angle = std::atan2(dir.y, dir.x);

    BurstStyle burst;
    burst.colorA = color;
    burst.colorB = accent;

    switch (s.behavior) {
        case SkillBehavior::Projectile: {
            Projectile p;
            p.look = LookFor(s.element, false);
            p.element = s.element;
            p.position = Add(pet.position, Scale(dir, pet.Radius()));
            p.speed = s.Get("speed", r, 600.0f);
            p.velocity = Scale(dir, p.speed);
            p.radius = s.Get("projectileRadius", r, 14.0f);
            p.range = s.Get("range", r, 450.0f);
            p.pierce = s.Get("pierce", r) > 0.0f;
            p.explodeRadius = s.Get("explodeRadius", r);
            p.payload = Payload(s, r, pet);
            if (s.id == "inferno") {
                p.look = ProjectileLook::InfernoOrb;
                p.groundDuration = s.Get("duration", r, 7.0f);
                p.groundDps = s.Get("tickDamage", r);
                p.groundTickInterval = s.Get("tickInterval", r, 0.5f);
            }
            if(s.id=="tidal_surge") {
                p.look=ProjectileLook::TidalWave; p.position=pet.position;
                const float heal=s.Get("heal",r)+s.Get("healScaling",r)*pet.Attack();
                if(Distance(player.Position(),pet.position)<=s.Get("healRadius",r,450)) {
                    player.Heal(heal);vfx::WaterHeal(effects,player.Position(),player.Radius());
                }
                pet.Heal(heal);vfx::WaterHeal(effects,pet.position,pet.Radius());
            }
            combat.Fire(p);
            if (s.id == "inferno") {
                vfx::InfernoLaunch(effects, p.position, angle);
            } else if(s.id=="tidal_surge") {
                vfx::TidalLaunch(effects,p.position,angle);
            } else if(water || earth) {
                vfx::ElementCast(effects,s.element,p.position,angle,false);
            } else if (fire) {
                vfx::FireballCast(effects, p.position, angle);
            } else if (venom) {
                vfx::PoisonOrbCast(effects, p.position, angle);
            } else if (ice) {
                vfx::IceCast(effects, p.position, angle, true);
            } else {
                burst.speedMax = 120.0f;
                effects.Burst(p.position, 8, burst);
            }
            break;
        }
        case SkillBehavior::Cone: {
            const float range = s.Get("range", r, 200.0f);
            const float spread = s.Get("angle", r, 60.0f) * kDegToRad;
            combat.HitCone(pet.position, angle, spread, range, Payload(s, r, pet), units, effects);
            if(earth){vfx::EarthSlam(effects,pet.position,range,angle,spread);break;}
            if (fire) {
                vfx::FlameWave(effects, Add(pet.position, Scale(dir, pet.Radius() * 0.8f)), angle, spread, range);
                break;
            }
            if (venom) {  // Cobra Ultimate: Petrifying Venom fan
                vfx::PetrifyingVenom(effects, Add(pet.position, Scale(dir, pet.Radius() * 0.8f)), angle, spread, range);
                break;
            }
            if (ice) {
                vfx::FrostWind(effects, pet.position, angle, spread, range);
                break;
            }
            effects.Cone(pet.position, angle, spread, range, color, 0.35f);
            burst.direction = angle;
            burst.spread = spread;
            burst.speedMin = range * 1.2f;
            burst.speedMax = range * 2.6f;
            burst.sizeMin = 3.0f;
            burst.sizeMax = 7.0f;
            burst.life = 0.45f;
            effects.Burst(pet.position, 26, burst);
            break;
        }
        case SkillBehavior::Dash: {
            const float maxDist = s.Get("dashDistance", r, 250.0f);
            const float toCursor = Distance(aim, pet.position);
            pet.dashing = true;
            pet.dashDirection = dir;
            pet.dashRemaining = std::clamp(toCursor, std::min(90.0f, maxDist), maxDist);
            pet.dashPayload = Payload(s, r, pet);
            pet.dashPathWidth = s.Get("pathWidth", r, 44.0f);
            pet.dashTrailDps = s.Get("trailDps", r);
            pet.dashTrailDuration = s.Get("trailDuration", r);
            pet.dashTrailAccum = 0.0f;
            pet.dashHits.clear();
            pet.dashFx = 0.0f;
            pet.facing = angle;
            if (fire) {
                vfx::BlazingDashStart(effects, pet.position, angle);
            } else if (electric) {
                vfx::ElementCast(effects, Element::Lightning, pet.position, angle, false);
            } else {
                effects.Burst(pet.position, 12, burst);
            }
            break;
        }
        case SkillBehavior::Nova: {
            if (s.id == "glacial_bloom") {
                // Self-area: follow the Owl through charge, then leave the field where it erupts.
                const Vector2 center = pet.position;
                const float radius = s.Get("radius", r);
                HitPayload hit = Payload(s, r, pet);
                hit.slowPct = hit.slowDuration = 0.0f;
                combat.HitCircle(center, radius, hit, units, effects);
                GroundZone z;
                z.element = Element::Ice; z.position = center; z.radius = radius;
                z.mistDelay = s.Get("freezeDuration", r);
                z.duration = z.mistDelay + s.Get("duration", r);
                z.remaining = z.duration;
                z.tickInterval = s.Get("tickInterval", r, 0.5f);
                z.tickTimer = z.mistDelay;
                z.tick.element = Element::Ice;
                z.tick.brittleIceSound = true;
                z.tick.slowPct = s.Get("slowPct", r) / 100.0f;
                z.tick.slowDuration = s.Get("slowDuration", r, 0.6f);
                z.visual = 3;
                combat.AddZone(z);
                vfx::GlacialBloom(effects, center, radius, z.duration);
                break;
            }
            // Ultimate (Red Fox Inferno): burst on everything inside, then the ground keeps burning.
            const float radius = s.Get("radius", r, 200.0f);
            combat.HitCircle(pet.position, radius, Payload(s, r, pet), units, effects);
            GroundZone z;
            z.element = s.element;
            z.position = pet.position;
            z.radius = radius;
            z.duration = s.Get("duration", r, 3.0f);
            z.remaining = z.duration;
            z.tickInterval = s.Get("tickInterval", r, 0.5f);
            z.tickTimer = z.tickInterval;  // the burst already hit this frame
            z.tick.element = s.element;
            z.tick.damage = s.Get("tickDamage", r) * z.tickInterval;
            z.visual = 2;
            combat.AddZone(z);
            vfx::InfernoBurst(effects, pet.position, radius);
            break;
        }
        case SkillBehavior::GroundZone: {
            if(s.id=="thunderstorm") {
                GroundZone storm;storm.element=Element::Lightning;storm.position=pet.chargeAim;
                storm.radius=s.Get("radius",r);storm.duration=storm.remaining=s.Get("duration",r);
                storm.strikes=static_cast<int>(s.Get("strikes",r));storm.tick=Payload(s,r,pet);
                storm.tickInterval=storm.duration/std::max(1,storm.strikes-1);storm.visual=5;
                combat.AddZone(storm);break;
            }
            GroundZone z;
            z.element = s.element;
            z.position = GroundPoint(pet, s, r, aim);
            z.radius = s.Get("radius", r, 100.0f);
            z.duration = s.Get("duration", r, 4.0f);
            z.remaining = z.duration;
            z.tickInterval = s.Get("tickInterval", r, 0.5f);
            z.tickTimer = 0.0f;
            z.tick = Payload(s, r, pet);
            z.tick.damage = s.Get("tickDamage", r) * z.tickInterval;
            z.endFreeze = s.Get("freezeDuration", r);
            combat.AddZone(z);
            if (venom) {
                vfx::ToxicPoolStart(effects, z.position, z.radius, z.duration);
            } else if (ice) {
                vfx::FrozenFieldStart(effects, z.position, z.radius, z.duration);
            } else {
                effects.Ring(z.position, z.radius, color, 0.4f);
            }
            break;
        }
        case SkillBehavior::SelfPulse: {
            const float radius = s.Get("radius", r, 150.0f);
            combat.HitCircle(pet.position, radius, Payload(s, r, pet), units, effects);
            if(earth){vfx::EarthSlam(effects,pet.position,radius);break;}
            effects.Ring(pet.position, radius, color, 0.5f);
            effects.Ring(pet.position, radius * 0.7f, accent, 0.4f);
            burst.squares = true;
            burst.speedMin = radius * 1.5f;
            burst.speedMax = radius * 3.0f;
            burst.sizeMin = 3.0f;
            burst.sizeMax = 7.0f;
            burst.life = 0.55f;
            effects.Burst(pet.position, 30, burst);
            break;
        }
        case SkillBehavior::HealAllies: {
            const float amount = s.Get("heal", r) + s.Get("attackScaling", r) * pet.Attack();
            const float radius = s.Get("radius", r, 400.0f);
            if (Distance(player.Position(), pet.position) <= radius) {
                const float healed = player.Heal(amount);
                effects.Text({player.Position().x, player.Position().y - 46.0f},
                             "+" + std::to_string(static_cast<int>(healed + 0.5f)) + " HP", kHealText, 24.0f, 1.1f);
                if(water)vfx::WaterHeal(effects,player.Position(),player.Radius());
                else effects.Ring(player.Position(), 70.0f, kHealText, 0.5f);
            }
            const float petHealed = pet.Heal(amount);
            effects.Text({pet.position.x, pet.position.y - 40.0f},
                         "+" + std::to_string(static_cast<int>(petHealed + 0.5f)) + " HP", kHealText, 20.0f, 1.0f);
            if(water){vfx::WaterHeal(effects,pet.position,pet.Radius());vfx::WaterHealWave(effects,pet.position,radius);break;}
            effects.Ring(pet.position, radius, color, 0.6f);
            burst.colorB = kHealText;
            effects.Burst(pet.position, 20, burst);
            break;
        }
        case SkillBehavior::ShieldAllies: {
            const float amount = s.Get("shield", r);
            const float duration = s.Get("duration", r, 4.0f);
            const float heal = s.Get("heal", r) + s.Get("healScaling", r) * pet.Attack();
            if (heal > 0) { pet.Heal(heal); vfx::WaterHeal(effects, pet.position, pet.Radius()); }
            if (Distance(player.Position(), pet.position) <= s.Get("radius", r, 450.0f)) {
                if (heal > 0) { player.Heal(heal); vfx::WaterHeal(effects, player.Position(), player.Radius()); }
                player.Status().Apply(StatusType::Shield, duration, amount);
                effects.Text({player.Position().x, player.Position().y - 46.0f},
                             "Shield " + std::to_string(static_cast<int>(amount)), kShieldText, 22.0f, 1.1f);
                if(water)vfx::ElementBuff(effects,Element::Water,player.Position(),player.Radius());
                else effects.Ring(player.Position(), 60.0f, kShieldText, 0.5f);
            }
            pet.status.Apply(StatusType::Shield, duration, amount * s.Get("petShieldRatio", r, 0.5f));
            if(water){vfx::ElementBuff(effects,Element::Water,pet.position,pet.Radius());break;}
            effects.Burst(pet.position, 14, burst);
            break;
        }
        case SkillBehavior::SelfBuff: {
            const float duration = s.Get("duration", r, 4.0f);
            if (s.id == "earth_armor" && Distance(player.Position(), pet.position) <= s.Get("radius", r, 450)) {
                player.Status().Apply(StatusType::Shield, duration, s.Get("shield", r));
                player.Status().Apply(StatusType::Fortify, duration, s.Get("defenseBonus", r));
                vfx::ElementBuff(effects, Element::Earth, player.Position(), player.Radius());
            }
            if (s.Has("shield")) pet.status.Apply(StatusType::Shield, duration, s.Get("shield", r));
            if (s.Has("defenseBonus")) pet.status.Apply(StatusType::Fortify, duration, s.Get("defenseBonus", r));
            if (s.Has("attackSpeedPct")) pet.status.Apply(StatusType::Overcharge, duration, s.Get("attackSpeedPct", r) / 100.0f);
            if (s.Has("moveSpeedPct")) pet.status.Apply(StatusType::Haste, duration, s.Get("moveSpeedPct", r) / 100.0f);
            effects.Text({pet.position.x, pet.position.y - 40.0f}, s.name + "!", kBuffText, 20.0f, 1.0f);
            if(earth || electric){vfx::ElementBuff(effects,s.element,pet.position,pet.Radius());break;}
            effects.Ring(pet.position, 70.0f, color, 0.45f);
            effects.Burst(pet.position, 16, burst);
            break;
        }
        case SkillBehavior::ChainLightning: {
            const int first = UnitTarget(pet, s, r, aim, units);
            if (first < 0) return CastResult::NoTarget;
            HitPayload h = Payload(s, r, pet);
            const int bounces = static_cast<int>(s.Get("bounces", r, 2.0f));
            const float bounceRange = s.Get("bounceRange", r, 220.0f);
            const float falloff = s.Get("falloff", r, 0.8f);
            std::vector<int> hit;
            Vector2 from = pet.position;
            int current = first;
            for (int i = 0; i <= bounces && current >= 0; ++i) {
                const Vector2 to = units.Get(current)->position;
                vfx::ElectricStrike(effects,from,to);
                combat.ApplyHit(current, h, from, units, effects);
                hit.push_back(current);
                from = to;
                h.damage *= falloff;
                current = units.NearestTo(from, bounceRange, hit);
            }
            pet.targetUnit = pet.targetUnit < 0 ? first : pet.targetUnit;
            break;
        }
        case SkillBehavior::TargetDebuff: {
            const int target = UnitTarget(pet, s, r, aim, units);
            if (target < 0) return CastResult::NoTarget;
            const Vector2 to = units.Get(target)->position;
            const float targetRadius = units.Get(target)->radius;
            combat.ApplyHit(target, Payload(s, r, pet), pet.position, units, effects);
            if (venom) {
                const Vector2 toTarget = Normalize(Sub(to, pet.position));
                vfx::VenomCurse(effects, Add(pet.position, Scale(toTarget, pet.Radius() * 0.8f)), to, targetRadius);
                break;
            }
            effects.Bolt(pet.position, to, color, 4.0f, 0.35f);
            effects.Ring(to, 60.0f, color, 0.5f);
            burst.speedMax = 120.0f;
            effects.Burst(to, 18, burst);
            break;
        }
        default: return CastResult::NoSkill;
    }
    pet.facing = angle;
    return CastResult::Cast;
}

void SkillSystem::PerformBasicAttack(Pet& pet, int unitId, UnitSystem& units, CombatSystem& combat,
                                     EffectsSystem& effects) const {
    const SkillData* basic = BasicAttack(pet);
    const Unit* target = units.Get(unitId);
    if (basic == nullptr || target == nullptr || !target->alive) return;
    const HitPayload payload = BasicPayload(pet);
    const Vector2 dir = Normalize(Sub(target->position, pet.position));
    pet.facing = std::atan2(dir.y, dir.x);
    pet.attackAnim = 1.0f;

    if (basic->behavior == SkillBehavior::BasicMelee) {
        combat.ApplyHit(unitId, payload, pet.position, units, effects);
        if(basic->element==Element::Lightning){vfx::ElectricStrike(effects,pet.position,target->position,false,true);return;}
        const Color c = CombatSystem::ElementColor(basic->element);
        effects.Cone(pet.position, pet.facing, 1.2f, pet.Radius() + basic->Get("strikeRadius", 0, 30.0f) + 20.0f, c, 0.18f);
        effects.Bolt(Add(target->position, {-14.0f, -10.0f}), Add(target->position, {12.0f, 12.0f}),
                     CombatSystem::ElementAccent(basic->element), 2.5f, 0.15f);
        return;
    }
    Projectile p;
    p.look = LookFor(basic->element, true);
    p.element = basic->element;
    p.position = Add(pet.position, Scale(dir, pet.Radius() * 0.8f));
    p.speed = basic->Get("speed", 0, 550.0f);
    p.velocity = Scale(dir, p.speed);
    p.radius = basic->Get("projectileRadius", 0, 9.0f);
    p.range = pet.AttackRange() * 3.0f + 200.0f;
    p.homingUnit = unitId;
    p.payload = payload;
    if (basic->element == Element::Fire && HasOwnEffects(*basic)) vfx::FlameShotCast(effects, p.position, pet.facing);
    if (basic->element == Element::Poison && HasOwnEffects(*basic)) vfx::VenomShotCast(effects, p.position, pet.facing);
    if (basic->element == Element::Ice) vfx::IceCast(effects, p.position, pet.facing, false);
    if(basic->element==Element::Water || basic->element==Element::Earth)vfx::ElementCast(effects,basic->element,p.position,pet.facing,true);
    combat.Fire(p);
}

void SkillSystem::UpdatePassiveAura(const Pet& pet, Player& player) const {
    const SkillData* passive = Passive(pet);
    if (passive == nullptr || pet.IsKnockedOut()) return;
    const float radius = passive->Get("auraRadius", 0, 300.0f);
    if (Distance(pet.position, player.Position()) > radius) return;
    const float lv = static_cast<float>(pet.Level() - 1);
    switch (passive->passive) {
        case PassiveEffect::PlayerRegen:
            if (!player.IsFullHealth()) {
                player.Status().Apply(StatusType::Regeneration, 0.6f,
                                      passive->Get("regenPerSecond", 0) + passive->Get("regenPerLevel", 0) * lv);
            }
            break;
        case PassiveEffect::PlayerDefense:
            // Do not refresh the stronger timed Earth Armor buff indefinitely with the passive aura.
            if (const auto* fortify = player.Status().Find(StatusType::Fortify)) {
                if (fortify->strength > passive->Get("defenseBonus", 0) + passive->Get("defensePerLevel", 0) * lv) break;
            }
            player.Status().Apply(StatusType::Fortify, 0.6f,
                                  passive->Get("defenseBonus", 0) + passive->Get("defensePerLevel", 0) * lv);
            break;
        case PassiveEffect::PlayerHaste:
            player.Status().Apply(StatusType::Haste, 0.6f, passive->Get("hastePct", 0) / 100.0f);
            break;
        default: break;
    }
}

}  // namespace elymon
