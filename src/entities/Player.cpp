#include "entities/Player.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"

namespace elymon {

using namespace elymon::math;

void Player::Reset(const PlayerConfig& config, const ProgressionConfig& progression, Vector2 spawn) {
    progression_ = progression;
    name_ = config.defaultName;
    radius_ = config.radius;
    moveSpeed_ = config.moveSpeed;
    acceleration_ = config.acceleration;
    baseMaxHp_ = config.baseMaxHp;

    level_ = std::clamp(config.startLevel, 1, progression_.maxLevel);
    experience_ = 0;
    hp_ = MaxHp();
    inventory_ = Inventory{};
    status_.Clear();

    position_ = spawn;
    velocity_ = {0.0f, 0.0f};
    facing_ = 0.0f;
    swingTime_ = 0.0f;
    swingDuration_ = 0.0f;
    impactPending_ = false;
    swingCount_ = 0;
    animTime_ = 0.0f;
    walkPhase_ = 0.0f;
    moveBlend_ = 0.0f;
}

void Player::Update(float dt, Vector2 moveInput, Vector2 aimWorld) {
    // Smoothly accelerate towards the desired velocity (frame-rate independent).
    const Vector2 desired = Scale(moveInput, MoveSpeed());
    velocity_ = Lerp(velocity_, desired, ExpSmoothing(acceleration_, dt));
    if (LengthSq(moveInput) <= 0.0f && LengthSq(velocity_) < 4.0f) velocity_ = {0.0f, 0.0f};

    position_ = Add(position_, Scale(velocity_, dt));

    const Vector2 toAim = Sub(aimWorld, position_);
    if (LengthSq(toAim) > 4.0f) facing_ = std::atan2(toAim.y, toAim.x);

    const float speed = Length(velocity_);
    const float speedRatio = moveSpeed_ > 0.0f ? speed / moveSpeed_ : 0.0f;
    const StatusTick tick = status_.Update(dt);
    if (tick.ready && tick.heal > 0.0f) hp_ = std::min(MaxHp(), hp_ + tick.heal);
    moveBlend_ = Approach(moveBlend_, speedRatio > 0.15f ? 1.0f : 0.0f, dt * 6.0f);
    walkPhase_ = std::fmod(walkPhase_ + speed * dt * 0.045f, kTau);
    animTime_ += dt;

    if (swingDuration_ > 0.0f) {
        swingTime_ += dt;
        if (swingTime_ >= swingDuration_) {
            swingTime_ = 0.0f;
            swingDuration_ = 0.0f;
        }
    }
}

// ---------------------------------------------------------------------------
// Progression
// ---------------------------------------------------------------------------
float Player::MaxHp() const {
    return baseMaxHp_ + progression_.hpPerLevel * static_cast<float>(level_ - 1);
}

float Player::AttackBonus() const {
    return progression_.baseAttack + progression_.attackPerLevel * static_cast<float>(level_ - 1);
}

float Player::Defense() const {
    const float base = progression_.baseDefense + progression_.defensePerLevel * static_cast<float>(level_ - 1);
    return (base + status_.DefenseBonus()) * status_.DefenseMultiplier();
}

float Player::Heal(float amount) {
    if (amount <= 0.0f) return 0.0f;
    const float before = hp_;
    hp_ = std::min(MaxHp(), hp_ + amount * status_.HealingMultiplier());
    return hp_ - before;
}

float Player::TakeDamage(float rawDamage, bool lethal) {
    if (rawDamage <= 0.0f || hp_ <= 0.0f) return 0.0f;
    const float reduced = rawDamage * 100.0f / (100.0f + std::max(0.0f, Defense()));
    const float afterShield = status_.AbsorbDamage(reduced);
    const float before = hp_;
    hp_ = std::max(lethal ? 0.0f : std::min(1.0f, hp_), hp_ - afterShield);
    if (hp_ < 0.5f && lethal) hp_ = 0.0f;
    return before - hp_;
}

void Player::Revive() {
    status_.Clear();
    hp_ = MaxHp();
    velocity_ = {0.0f, 0.0f};
    swingTime_ = 0.0f;
    swingDuration_ = 0.0f;
    impactPending_ = false;
}

float Player::AttackSpeed() const { return progression_.baseAttackSpeed; }

int Player::ExperienceToNextLevel() const {
    if (IsMaxLevel()) return 0;
    return ExpRequiredForLevel(progression_, level_);
}

int Player::AddExperience(int amount) {
    if (amount <= 0 || IsMaxLevel()) return 0;
    const float previousMaxHp = MaxHp();
    int gained = 0;
    experience_ += amount;
    while (!IsMaxLevel() && experience_ >= ExpRequiredForLevel(progression_, level_)) {
        experience_ -= ExpRequiredForLevel(progression_, level_);
        ++level_;
        ++gained;
    }
    if (IsMaxLevel()) experience_ = 0;
    if (gained > 0) ApplyLevelStats(previousMaxHp);
    return gained;
}

void Player::SetLevel(int level) {
    const float previousMaxHp = MaxHp();
    level_ = std::clamp(level, 1, progression_.maxLevel);
    experience_ = 0;
    ApplyLevelStats(previousMaxHp);
}

void Player::RestoreProgress(int level, int experience, float hp, bool dead) {
    SetLevel(level);
    experience_ = IsMaxLevel() ? 0 : std::clamp(experience, 0, std::max(0, ExperienceToNextLevel() - 1));
    hp_ = dead ? 0.0f : Clamp(std::isfinite(hp) ? hp : MaxHp(), 1.0f, MaxHp());
}

void Player::ApplyLevelStats(float previousMaxHp) {
    // Keep the same share of health when Max HP changes (never drop below 1 or above max).
    const float ratio = previousMaxHp > 0.0f ? hp_ / previousMaxHp : 1.0f;
    hp_ = Clamp(ratio * MaxHp(), 1.0f, MaxHp());
}

// ---------------------------------------------------------------------------
// Swing
// ---------------------------------------------------------------------------
float Player::SwingProgress() const {
    if (swingDuration_ <= 0.0f) return 0.0f;
    return Clamp(swingTime_ / swingDuration_, 0.0f, 1.0f);
}

void Player::StartSwing(float duration, float impactTime) {
    swingDuration_ = std::max(0.05f, duration);
    swingTime_ = 0.0f;
    swingImpact_ = Clamp(impactTime, 0.0f, 1.0f);
    impactPending_ = true;
    ++swingCount_;
}

bool Player::ConsumeImpact() {
    if (!impactPending_) return false;
    // A swing that already finished during a long frame still delivers its hit.
    if (swingDuration_ > 0.0f && SwingProgress() < swingImpact_) return false;
    impactPending_ = false;
    return true;
}

}  // namespace elymon
