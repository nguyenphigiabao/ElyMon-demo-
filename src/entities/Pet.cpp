#include "entities/Pet.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"

namespace elymon {

using namespace elymon::math;

const char* PetStateName(PetState state) {
    switch (state) {
        case PetState::Idle: return "Idle";
        case PetState::Follow: return "Follow";
        case PetState::MoveToPosition: return "MoveToPosition";
        case PetState::AttackTarget: return "AttackTarget";
        case PetState::Casting: return "Casting";
        case PetState::Return: return "Return";
        case PetState::KnockedOut: return "KnockedOut";
    }
    return "Unknown";
}

namespace {
const std::string kEmpty;
int ExpRequired(const PetRulesConfig& rules, int level) {
    const double v = static_cast<double>(rules.expBase) * std::pow(static_cast<double>(std::max(1, level)),
                                                                     static_cast<double>(rules.expExponent));
    return std::max(1, static_cast<int>(std::lround(v)));
}
}  // namespace

void Pet::Init(const PetData* data, const PetRulesConfig& rules, int level) {
    data_ = data;
    rules_ = rules;
    level_ = std::clamp(level, 1, rules_.maxLevel);
    experience_ = 0;
    ranks_.fill(0);
    cooldowns_.fill(0.0f);
    cooldownTotals_.fill(0.0f);
    status.Clear();
    hp_ = MaxHp();
    state = PetState::Follow;
    resumeState = PetState::Follow;
    velocity = {0.0f, 0.0f};
    targetUnit = -1;
    attackTimer = 0.0f;
    castTimer = 0.0f;
    respawnTimer = 0.0f;
    dashing = false;
    stuckTimer = 0.0f;
    sidestepTimer = 0.0f;
}

// ---------------------------------------------------------------------------
// Stats
// ---------------------------------------------------------------------------
float Pet::BaseStat(float PetStats::*field) const {
    if (data_ == nullptr) return 0.0f;
    const float base = data_->base.*field;
    const float mythical = data_->mythical.*field;
    const int capLevel = std::min(level_, rules_.mythicalLevel);
    const float t = static_cast<float>(capLevel - 1) / static_cast<float>(std::max(1, rules_.mythicalLevel - 1));
    float value = base + (mythical - base) * t;
    const bool grows = field == &PetStats::hp || field == &PetStats::atk || field == &PetStats::def;
    if (grows && level_ > rules_.mythicalLevel) {
        const float extra = static_cast<float>(level_ - rules_.mythicalLevel) /
                            static_cast<float>(std::max(1, rules_.maxLevel - rules_.mythicalLevel));
        value *= 1.0f + rules_.postMythicalBonus * extra;
    }
    return value;
}

float Pet::MaxHp() const { return BaseStat(&PetStats::hp); }
float Pet::Attack() const { return BaseStat(&PetStats::atk); }
float Pet::Defense() const {
    return (BaseStat(&PetStats::def) + status.DefenseBonus()) * status.DefenseMultiplier();
}
float Pet::MoveSpeed() const { return BaseStat(&PetStats::moveSpeed) * status.MoveMultiplier(); }
float Pet::AttackSpeed() const { return BaseStat(&PetStats::attackSpeed) * status.AttackSpeedMultiplier(); }
float Pet::AttackRange() const { return BaseStat(&PetStats::attackRange); }

EvolutionStage Pet::Stage() const {
    if (level_ >= rules_.mythicalLevel) return EvolutionStage::Mythical;
    if (level_ >= rules_.awakenedLevel) return EvolutionStage::Awakened;
    return EvolutionStage::Basic;
}

const char* Pet::StageName() const {
    switch (Stage()) {
        case EvolutionStage::Basic: return "Basic";
        case EvolutionStage::Awakened: return "Awakened";
        case EvolutionStage::Mythical: return "Mythical";
    }
    return "Basic";
}

// ---------------------------------------------------------------------------
// Progression
// ---------------------------------------------------------------------------
int Pet::ExperienceToNextLevel() const { return IsMaxLevel() ? 0 : ExpRequired(rules_, level_); }

int Pet::AddExperience(int amount) {
    if (amount <= 0 || IsMaxLevel()) return 0;
    const float ratio = MaxHp() > 0.0f ? hp_ / MaxHp() : 1.0f;
    int gained = 0;
    experience_ += amount;
    while (!IsMaxLevel() && experience_ >= ExpRequired(rules_, level_)) {
        experience_ -= ExpRequired(rules_, level_);
        ++level_;
        ++gained;
    }
    if (IsMaxLevel()) experience_ = 0;
    if (gained > 0 && !IsKnockedOut()) hp_ = Clamp(ratio * MaxHp(), 1.0f, MaxHp());
    return gained;
}

void Pet::SetLevel(int level) {
    const float ratio = MaxHp() > 0.0f ? hp_ / MaxHp() : 1.0f;
    level_ = std::clamp(level, 1, rules_.maxLevel);
    experience_ = 0;
    if (!IsKnockedOut()) hp_ = Clamp(ratio * MaxHp(), 1.0f, MaxHp());
}

// ---------------------------------------------------------------------------
// Skill points
// ---------------------------------------------------------------------------
int Pet::RestoreProgress(int experience, const std::array<int, kSkillSlotCount>& ranks, float hp, float knockedOutFor) {
    experience_ = IsMaxLevel() ? 0 : std::clamp(experience, 0, std::max(0, ExperienceToNextLevel() - 1));
    ranks_.fill(0);
    int dropped = 0;
    for (int i = 0; i < kSkillSlotCount; ++i) {
        for (int r = 0; r < ranks[static_cast<std::size_t>(i)]; ++r) {
            if (!Upgrade(static_cast<SkillSlot>(i))) ++dropped;
        }
    }
    if (knockedOutFor > 0.0f) {
        KnockOut(knockedOutFor);
    } else {
        hp_ = Clamp(std::isfinite(hp) ? hp : MaxHp(), 1.0f, MaxHp());
    }
    return dropped;
}

int Pet::MaxRank(SkillSlot slot) const { return rules_.MaxRank(static_cast<int>(slot)); }

int Pet::SkillPointsEarned() const {
    int n = 0;
    for (int lv : rules_.skillPointLevels) n += lv <= level_ ? 1 : 0;
    return n;
}

int Pet::AvailableSkillPoints() const {
    int spent = 0;
    for (int r : ranks_) spent += r;
    return std::max(0, SkillPointsEarned() - spent);
}

int Pet::NextRankLevel(SkillSlot slot) const {
    const auto& levels = rules_.rankLevels[static_cast<std::size_t>(slot)];
    const int rank = SkillRank(slot);
    if (rank >= static_cast<int>(levels.size())) return 0;
    return levels[static_cast<std::size_t>(rank)];
}

const std::string& Pet::SkillId(SkillSlot slot) const {
    if (data_ == nullptr) return kEmpty;
    return data_->skills[static_cast<std::size_t>(slot)];
}

UpgradeBlock Pet::CanUpgrade(SkillSlot slot) const {
    // The Ultimate follows the same rules as Q/E/F (level + Skill Point); no evolution needed.
    if (SkillId(slot).empty()) return UpgradeBlock::NoSkill;
    if (SkillRank(slot) >= MaxRank(slot)) return UpgradeBlock::MaxRank;
    if (level_ < NextRankLevel(slot)) return UpgradeBlock::LevelTooLow;
    if (AvailableSkillPoints() <= 0) return UpgradeBlock::NoPoints;
    return UpgradeBlock::None;
}

bool Pet::Upgrade(SkillSlot slot) {
    if (CanUpgrade(slot) != UpgradeBlock::None) return false;
    ++ranks_[static_cast<std::size_t>(slot)];  // the current cooldown is left untouched
    return true;
}

// ---------------------------------------------------------------------------
// Cooldowns and health
// ---------------------------------------------------------------------------
void Pet::StartCooldown(SkillSlot slot, float seconds) {
    const std::size_t i = static_cast<std::size_t>(slot);
    cooldowns_[i] = std::max(0.0f, seconds);
    cooldownTotals_[i] = std::max(0.01f, seconds);
}

void Pet::TickCooldowns(float dt) {
    for (float& c : cooldowns_) c = std::max(0.0f, c - dt);
}

float Pet::Heal(float amount) {
    if (amount <= 0.0f || IsKnockedOut()) return 0.0f;
    const float before = hp_;
    hp_ = std::min(MaxHp(), hp_ + amount * status.HealingMultiplier());
    return hp_ - before;
}

float Pet::TakeDamage(float rawDamage) {
    if (rawDamage <= 0.0f || IsKnockedOut()) return 0.0f;
    const float reduced = rawDamage * 100.0f / (100.0f + std::max(0.0f, Defense()));
    const float afterShield = status.AbsorbDamage(reduced);
    const float before = hp_;
    hp_ = std::max(0.0f, hp_ - afterShield);
    if (hp_ <= 0.0f) KnockOut(rules_.respawnSeconds);
    return before - hp_;
}

void Pet::KnockOut(float respawnSeconds) {
    hp_ = 0.0f;
    state = PetState::KnockedOut;
    respawnTimer = respawnSeconds;
    targetUnit = -1;
    dashing = false;
    velocity = {0.0f, 0.0f};
    castTimer = 0.0f;
    attackAnim = castAnim = 0.0f;
    status.Clear();
}

void Pet::Revive() {
    hp_ = MaxHp();
    respawnTimer = 0.0f;
    state = resumeState = PetState::Follow;
    holdPosition = false;
    stuckTimer = sidestepTimer = 0.0f;
}

}  // namespace elymon
