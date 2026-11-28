#pragma once

#include <algorithm>

#include "core/GameTypes.h"

namespace elymon {

// Everything one hit does to a target: damage plus optional statuses and push.
// Built from skill data (SkillSystem::Payload) so behaviours stay reusable.
struct HitPayload {
    Element element = Element::Neutral;
    float damage = 0.0f;
    float burnDps = 0.0f;
    float burnDuration = 0.0f;
    int burnStacks = 1;
    float infernoDps = 0.0f;       // enhanced burn (Red Fox Ultimate)
    float infernoDuration = 0.0f;
    float poisonDps = 0.0f;
    float poisonDuration = 0.0f;
    int poisonStacks = 1;
    float slowPct = 0.0f;      // 0..1
    float slowDuration = 0.0f;
    float stunDuration = 0.0f; // Shock
    float freezeDuration = 0.0f;
    float petrifyDuration = 0.0f;  // Petrify (stone): hard CC, skills.json "petrifyDuration"
    float knockback = 0.0f;
    float decayHealPct = 0.0f; // 0..1
    float decayDefPct = 0.0f;  // 0..1
    float decayDuration = 0.0f;
    bool brittleIceSound = false; // presentation only: Q/E/R fracture sounds, F keeps its approved bank

    // Adds the statuses of another payload (used for on-hit passives).
    void Merge(const HitPayload& other) {
        brittleIceSound = brittleIceSound || other.brittleIceSound;
        damage += other.damage;
        if (other.burnDps > 0.0f) {
            burnDps = std::max(burnDps, other.burnDps);
            burnDuration = std::max(burnDuration, other.burnDuration);
            burnStacks = std::max(burnStacks, other.burnStacks);
        }
        if (other.poisonDps > 0.0f) {
            poisonDps = std::max(poisonDps, other.poisonDps);
            poisonDuration = std::max(poisonDuration, other.poisonDuration);
            poisonStacks = std::max(poisonStacks, other.poisonStacks);
        }
        if (other.slowPct > 0.0f) {
            slowPct = std::max(slowPct, other.slowPct);
            slowDuration = std::max(slowDuration, other.slowDuration);
        }
        stunDuration = std::max(stunDuration, other.stunDuration);
        freezeDuration = std::max(freezeDuration, other.freezeDuration);
        petrifyDuration = std::max(petrifyDuration, other.petrifyDuration);
        knockback = std::max(knockback, other.knockback);
    }
};

}  // namespace elymon
