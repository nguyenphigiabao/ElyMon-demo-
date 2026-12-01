#include "combat/StatusEffects.h"

#include <algorithm>

namespace elymon {

const char* StatusName(StatusType type) {
    switch (type) {
        case StatusType::Burn: return "Burn";
        case StatusType::Inferno: return "Inferno";
        case StatusType::Chill: return "Chill";
        case StatusType::Freeze: return "Freeze";
        case StatusType::Shock: return "Shock";
        case StatusType::Root: return "Root";
        case StatusType::Silence: return "Silence";
        case StatusType::Poison: return "Poison";
        case StatusType::Decay: return "Decay";
        case StatusType::Regeneration: return "Regeneration";
        case StatusType::Fortify: return "Fortify";
        case StatusType::Shield: return "Shield";
        case StatusType::Knockback: return "Knockback";
        case StatusType::Haste: return "Haste";
        case StatusType::Overcharge: return "Overcharge";
        case StatusType::Petrify: return "Petrify";
        case StatusType::Count: break;
    }
    return "Unknown";
}

Color StatusColor(StatusType type) {
    switch (type) {
        case StatusType::Burn: return Color{255, 128, 48, 255};
        case StatusType::Inferno: return Color{255, 70, 30, 255};
        case StatusType::Chill: return Color{132, 224, 255, 255};
        case StatusType::Freeze: return Color{190, 240, 255, 255};
        case StatusType::Shock: return Color{255, 226, 70, 255};
        case StatusType::Root: return Color{150, 110, 60, 255};
        case StatusType::Silence: return Color{200, 200, 210, 255};
        case StatusType::Poison: return Color{150, 220, 60, 255};
        case StatusType::Decay: return Color{150, 90, 200, 255};
        case StatusType::Regeneration: return Color{110, 230, 120, 255};
        case StatusType::Fortify: return Color{200, 160, 100, 255};
        case StatusType::Shield: return Color{120, 190, 255, 255};
        case StatusType::Knockback: return Color{230, 230, 230, 255};
        case StatusType::Haste: return Color{120, 255, 200, 255};
        case StatusType::Overcharge: return Color{255, 236, 120, 255};
        case StatusType::Petrify: return Color{176, 170, 150, 255};
        case StatusType::Count: break;
    }
    return Color{255, 255, 255, 255};
}

bool IsHardCrowdControl(StatusType type) {
    return type == StatusType::Freeze || type == StatusType::Shock || type == StatusType::Root ||
           type == StatusType::Silence || type == StatusType::Petrify;
}

bool IsDebuff(StatusType type) {
    switch (type) {
        case StatusType::Regeneration:
        case StatusType::Fortify:
        case StatusType::Shield:
        case StatusType::Haste:
        case StatusType::Overcharge: return false;
        default: return true;
    }
}

StatusRules& StatusEffects::Rules() {
    static StatusRules rules;
    return rules;
}

StatusEffect* StatusEffects::FindMutable(StatusType type) {
    for (StatusEffect& e : effects_) {
        if (e.type == type) return &e;
    }
    return nullptr;
}

const StatusEffect* StatusEffects::Find(StatusType type) const {
    for (const StatusEffect& e : effects_) {
        if (e.type == type) return &e;
    }
    return nullptr;
}

bool StatusEffects::Has(StatusType type) const { return Find(type) != nullptr; }

void StatusEffects::Apply(StatusType type, float duration, float strength, float strength2, int maxStacks,
                          bool isBoss) {
    const StatusRules& rules = Rules();
    if (duration <= 0.0f || type == StatusType::Count) return;
    if (IsHardCrowdControl(type) && isBoss) duration *= (1.0f - rules.bossHardCcReduction);
    if (type == StatusType::Freeze && !isBoss) duration = std::min(duration, rules.freezeMaxNormal);
    if (type == StatusType::Petrify && !isBoss) duration = std::min(duration, rules.petrifyMaxNormal);
    duration = std::min(duration, rules.maxDuration);
    strength = std::max(0.0f, strength);
    strength2 = std::max(0.0f, strength2);
    if (type == StatusType::Chill) strength = std::min(strength, rules.maxSlow);

    StatusEffect* existing = FindMutable(type);
    if (existing == nullptr) {
        effects_.push_back(StatusEffect{type, duration, duration, strength, strength2, 1});
        return;
    }
    const bool stacking = type == StatusType::Burn || type == StatusType::Poison || type == StatusType::Inferno;
    if (stacking) {
        existing->stacks = std::min(std::max(1, maxStacks), existing->stacks + 1);
        existing->strength = std::max(existing->strength, strength);
        existing->remaining = std::max(existing->remaining, duration);
        existing->duration = std::max(existing->duration, duration);
    } else if (type == StatusType::Shield) {
        // A new shield replaces a weaker one; shields never add up without limit.
        existing->strength = std::max(existing->strength, strength);
        existing->remaining = std::max(existing->remaining, duration);
        existing->duration = existing->remaining;
    } else {
        existing->strength = std::max(existing->strength, strength);
        existing->strength2 = std::max(existing->strength2, strength2);
        existing->remaining = std::max(existing->remaining, duration);
        existing->duration = std::max(existing->duration, existing->remaining);
    }
}

void StatusEffects::Remove(StatusType type) {
    effects_.erase(std::remove_if(effects_.begin(), effects_.end(), [type](const StatusEffect& e) { return e.type == type; }),
                   effects_.end());
}

void StatusEffects::Clear() {
    effects_.clear();
    tickTimer_ = 0.0f;
    pendingDamage_ = 0.0f;
    pendingHeal_ = 0.0f;
}

StatusTick StatusEffects::Update(float dt) {
    for (StatusEffect& e : effects_) {
        const float active = std::min(dt, e.remaining);
        switch (e.type) {
            case StatusType::Burn:
            case StatusType::Inferno:
            case StatusType::Poison:
                pendingDamage_ += e.strength * static_cast<float>(e.stacks) * active;
                pendingSource_ = e.type;
                break;
            case StatusType::Regeneration: pendingHeal_ += e.strength * active; break;
            default: break;
        }
        e.remaining -= dt;
    }
    effects_.erase(std::remove_if(effects_.begin(), effects_.end(),
                                  [](const StatusEffect& e) { return e.remaining <= 0.0f || (e.type == StatusType::Shield && e.strength <= 0.0f); }),
                   effects_.end());

    StatusTick tick;
    tickTimer_ += dt;
    if (tickTimer_ >= Rules().tickInterval) {
        tickTimer_ = 0.0f;
        if (pendingDamage_ > 0.0f || pendingHeal_ > 0.0f) {
            tick.damage = pendingDamage_;
            tick.heal = pendingHeal_ * HealingMultiplier();
            tick.mainSource = pendingSource_;
            tick.ready = true;
        }
        pendingDamage_ = 0.0f;
        pendingHeal_ = 0.0f;
    }
    return tick;
}

float StatusEffects::AbsorbDamage(float damage) {
    StatusEffect* shield = FindMutable(StatusType::Shield);
    if (shield == nullptr || damage <= 0.0f) return damage;
    const float absorbed = std::min(shield->strength, damage);
    shield->strength -= absorbed;
    if (shield->strength <= 0.001f) Remove(StatusType::Shield);  // a broken shield disappears
    return damage - absorbed;
}

float StatusEffects::ShieldAmount() const {
    const StatusEffect* shield = Find(StatusType::Shield);
    return shield != nullptr ? shield->strength : 0.0f;
}

bool StatusEffects::CanMove() const {
    return !Has(StatusType::Freeze) && !Has(StatusType::Petrify) && !Has(StatusType::Shock) && !Has(StatusType::Root);
}

bool StatusEffects::CanAct() const {
    return !Has(StatusType::Freeze) && !Has(StatusType::Petrify) && !Has(StatusType::Shock);
}

bool StatusEffects::CanCast() const { return CanAct() && !Has(StatusType::Silence); }

float StatusEffects::MoveMultiplier() const {
    if (!CanMove()) return 0.0f;
    float m = 1.0f;
    if (const StatusEffect* chill = Find(StatusType::Chill)) m *= 1.0f - chill->strength;
    if (const StatusEffect* haste = Find(StatusType::Haste)) m *= 1.0f + haste->strength;
    return std::max(0.0f, m);
}

float StatusEffects::AttackSpeedMultiplier() const {
    float m = 1.0f;
    if (const StatusEffect* oc = Find(StatusType::Overcharge)) m *= 1.0f + oc->strength;
    return m;
}

float StatusEffects::DefenseBonus() const {
    const StatusEffect* f = Find(StatusType::Fortify);
    return f != nullptr ? f->strength : 0.0f;
}

float StatusEffects::DefenseMultiplier() const {
    const StatusEffect* d = Find(StatusType::Decay);
    return d != nullptr ? std::max(0.0f, 1.0f - d->strength2) : 1.0f;
}

float StatusEffects::HealingMultiplier() const {
    const StatusEffect* d = Find(StatusType::Decay);
    return d != nullptr ? std::max(0.0f, 1.0f - d->strength) : 1.0f;
}

}  // namespace elymon
