#include "core/GameSession.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>

#include "core/MathUtils.h"
#include "systems/AudioSystem.h"
#include "systems/VfxLibrary.h"
#include "systems/ElementVfx.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr Color kGoodText{255, 246, 226, 255};
constexpr Color kGoldText{255, 214, 92, 255};
constexpr Color kWarnText{255, 170, 120, 255};
constexpr Color kWoodText{255, 222, 170, 255};
constexpr Color kStoneText{214, 222, 232, 255};
constexpr Color kExpText{150, 220, 255, 255};

std::string Article(const std::string& word) {
    if (word.empty()) return "a";
    const char c = static_cast<char>(std::tolower(static_cast<unsigned char>(word[0])));
    return (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u') ? "an" : "a";
}
}  // namespace

void GameSession::Init(const GameConfig& config, const EquipmentConfig& equipment, const PetDatabase* pets,
                       World& world, AudioSystem* audio) {
    config_ = config;
    world.SetBuildingsConfig(config.buildings);
    petDb_ = pets;
    audio_ = audio;
    equipment_.Init(equipment);
    resources_.Init(world, config_.resources);
    skills_.Init(petDb_, &config_.pets);
    petController_.Init(config_.pets);
    StartNewRun(world);
}

void GameSession::StartNewRun(World& world, const std::string& starterPetId, const std::string& playerName) {
    PlayerConfig playerConfig = config_.player;
    if (!playerName.empty()) playerConfig.defaultName = playerName;
    player_.Reset(playerConfig, config_.progression, world.SpawnPoint());
    equipment_.Reset();
    MutableItemInfo(ItemId::Apple).stack = std::max(1, config_.items.appleMaxStack);
    GiveStarterItems();
    world.Buildings().clear();
    nextBuildingId_ = 1;
    bags_.clear();
    arrows_.clear();
    bowDraw_ = bowCooldown_ = 0.0f;
    wasDrawing_ = false;
    resources_.Reset(world);
    effects_.Clear();
    SilenceWorld();
    notifications_.Clear();
    combat_.Clear();
    units_.SpawnTrainingGround(world, config_.world.training);
    dead_ = false;
    death_ = DeathReport{};
    deaths_ = 0;
    protection_ = 0.0f;
    lastKiller_ = -1;
    lastPetSupport_ = -1000.0f;
    lastCollision_ = CollisionResult{};
    denyCooldown_ = 0.0f;
    aimingSlot_ = -1;
    appleCooldown_ = 0.0f;
    feederCooldown_ = 0.0f;

    elementPetBuff_ = elementPlayerBuff_ = false;
    waterRegenFx_ = 0.0f;
    // A new game starts from the world's first biome layout with a full rotation interval.
    ResetRotation(world);
    wildlife_.Reset(world, units_);  // Phase 4B: nests of the first layout, all full
    // Exploration starts over: only the camp surroundings are known.
    exploreCols_ = static_cast<int>(std::ceil(world.Bounds().width / kExploreCell));
    exploreRows_ = static_cast<int>(std::ceil(world.Bounds().height / kExploreCell));
    explored_.assign(static_cast<std::size_t>(exploreCols_ * exploreRows_), 0);
    discovered_ = 1u << static_cast<int>(Biome::VerdantForest);
    lastExploreCell_ = -1;
    ++exploreRevision_;
    UpdateExploration(world);
    pet_ = Pet{};
    const PetData* data = (petDb_ != nullptr && !starterPetId.empty()) ? petDb_->Pet(starterPetId) : nullptr;
    if (data != nullptr) {
        pet_.Init(data, config_.pets, 1);  // new pets always start at Level 1
        petController_.PlaceNear(pet_, player_, world);
    }
}

void GameSession::Play(SoundId sound, float volume) {
    if (audio_ != nullptr) audio_->Play(sound, volume);
}

void GameSession::PlaySfx(const std::string& name, Vector2 where, SoundPriority priority, float volume, float minInterval,
                          float pitch) {
    if (audio_ == nullptr) return;
    SoundParams p;
    p.pitch = pitch;
    p.volume = volume;
    p.priority = priority;
    p.minInterval = minInterval;
    p.positional = true;
    p.position = where;
    audio_->Play(name, p);
}

void GameSession::DevPrepareLab(int petLevel, Vector2 where, World& world) {
    if (!pet_.Valid()) return;
    pet_.SetLevel(petLevel);
    for (bool any = true; any;) {  // spend every point on whatever can be ranked, Q/E/F/R in turn
        any = false;
        for (int i = 0; i < kSkillSlotCount; ++i) any = pet_.Upgrade(static_cast<SkillSlot>(i)) || any;
    }
    player_.SetPosition(where);
    petController_.PlaceNear(pet_, player_, world);
    pet_.Heal(pet_.MaxHp());
}

void GameSession::RebuildWildlife(World& world) {
    for (Unit& u : units_.MutableUnits()) {
        if (u.kind != UnitKind::Wild) continue;
        u.alive = false;
        u.slotFree = true;
    }
    wildlife_.Reset(world, units_);
}

int GameSession::DevSpawnWild(const std::string& speciesId, Vector2 at) {
    return wildlife_.Spawn(wildlife_.SpeciesIndex(speciesId), at, units_);
}

void GameSession::DevDamageWild(int unitId, float damage, bool byPlayer) {
    units_.Damage(unitId, damage, WHITE, effects_, false, byPlayer ? DamageSource::Player : DamageSource::Pet);
    HandleWildDeaths();
}

void GameSession::DevClearWildlife() {
    for (Unit& u : units_.MutableUnits()) {
        if (u.kind != UnitKind::Wild) continue;
        u.alive = false;
        u.slotFree = true;
    }
    wildlife_.ClearNests();
}

void GameSession::DevSampleItems() {
    player_.SetLevel(6);
    Inventory& inv = player_.Items();
    inv.Add(ItemId::Wood, 300);
    inv.Add(ItemId::Stone, 120);
    for (ToolKind k : {ToolKind::Sword, ToolKind::Axe, ToolKind::Pickaxe}) equipment_.Craft(k, inv);
    inv.Add(ItemId::Bow, 1);
    inv.Add(ItemId::Arrow, 34);
    inv.Add(ItemId::Apple, 12);
    inv.Add(ItemId::Meat, 5);
    inv.Add(ItemId::Hide, 7);
    inv.Add(ItemId::Fang, 3);
    inv.Add(ItemId::Feather, 4);
    inv.Add(ItemId::Silk, 6);
    inv.Add(ItemId::Chitin, 2);
    inv.Add(ItemId::Shell, 5);
    inv.Add(ItemId::Ember, 3);
    inv.Add(ItemId::ElementalShard, 2);
    inv.gold += 240;
    selectedSlot_ = GetItemInfo(ItemId::Bow).homeSlot;
    RefreshHeld();
}

void GameSession::DevKillPlayer(bool sample) {
    if (dead_) return;
    if (sample) {
        DevGrantResources(60);
        equipment_.Craft(ToolKind::Axe, player_.Items());
        equipment_.Craft(ToolKind::Pickaxe, player_.Items());
        RefreshHeld();
        player_.SetLevel(8);
        player_.AddExperience(140);
        lastKiller_ = wildlife_.SpeciesIndex("wolf");
    }
    player_.TakeDamage(1.0e6f, true);
    Die();
}

void GameSession::DevTeleport(Vector2 where, World& world) {
    Vector2 p = where;
    collision_.ResolveCircle(world, p, player_.Radius(), 8);
    player_.SetPosition(p);
    if (pet_.Valid()) petController_.PlaceNear(pet_, player_, world);
}

void GameSession::DevLabTick() {
    if (!pet_.Valid()) return;
    for (int i = 0; i < kSkillSlotCount; ++i) {
        const SkillSlot slot = static_cast<SkillSlot>(i);
        if (pet_.CooldownRemaining(slot) > 0.0f) pet_.StartCooldown(slot, 0.0f);
    }
    if (pet_.IsKnockedOut()) pet_.Revive();
    if (pet_.Hp() < pet_.MaxHp() * 0.5f) pet_.Heal(pet_.MaxHp());
}

void GameSession::DevVfxDemo(Vector2 where) {
    vfx::FoundationDemo(effects_, where);
    PlaySfx("common/impact_heavy", where, SoundPriority::Skill, 0.8f);
}

void GameSession::DevPetrify(int unitId, float seconds) {
    HitPayload h;
    h.element = Element::Poison;
    h.petrifyDuration = seconds;
    if (const Unit* u = units_.Get(unitId)) combat_.ApplyHit(unitId, h, u->position, units_, effects_);
}

void GameSession::DevFreeze(int unitId, float seconds) {
    HitPayload h;
    h.element = Element::Ice;
    h.freezeDuration = seconds;
    if (const Unit* u = units_.Get(unitId)) combat_.ApplyHit(unitId, h, u->position, units_, effects_);
}

void GameSession::UpdateSoundLoops(float dt) {
    for (SoundLoop& l : soundLoops_) {
        l.remaining -= dt;
        if (l.remaining <= 0.0f && audio_ != nullptr) audio_->StopLoop(l.handle, 0.45f);
    }
    soundLoops_.erase(std::remove_if(soundLoops_.begin(), soundLoops_.end(), [](const SoundLoop& l) { return l.remaining <= 0.0f; }),
                      soundLoops_.end());
}

void GameSession::UpdateExploration(const World& world) {
    if (exploreCols_ <= 0) return;
    const Vector2 p = player_.Position();
    const int cx = static_cast<int>(p.x / kExploreCell);
    const int cy = static_cast<int>(p.y / kExploreCell);
    const int cell = cy * exploreCols_ + cx;
    if (cell != lastExploreCell_) {
        lastExploreCell_ = cell;
        const int r = static_cast<int>(std::ceil(kExploreRadius / kExploreCell));
        bool changed = false;
        for (int y = std::max(0, cy - r); y <= std::min(exploreRows_ - 1, cy + r); ++y) {
            for (int x = std::max(0, cx - r); x <= std::min(exploreCols_ - 1, cx + r); ++x) {
                const float dx = (static_cast<float>(x) + 0.5f) * kExploreCell - p.x;
                const float dy = (static_cast<float>(y) + 0.5f) * kExploreCell - p.y;
                std::uint8_t& v = explored_[static_cast<std::size_t>(y * exploreCols_ + x)];
                if (v == 0 && dx * dx + dy * dy < kExploreRadius * kExploreRadius) {
                    v = 1;
                    changed = true;
                }
            }
        }
        if (changed) ++exploreRevision_;
    }
    // First steps into a new biome: a discovery banner and chime.
    const Biome here = world.BiomeAt(p);
    if (!Discovered(here) && world.GetTerrain().BiomeWeight(p, here) > 0.7f) {
        discovered_ |= 1u << static_cast<int>(here);
        notifications_.Push(std::string("Discovered: ") + BiomeDisplayName(here), Color{255, 226, 140, 255}, 4.0f);
        PlaySfx("ui/discover", p, SoundPriority::Ui, 0.8f);
    }
}

// ---------------------------------------------------------------------------------------------
// Phase 4A: Dynamic Biome Rotation. Runs on world time inside Update (so menus, pause and a
// minimized window stop it). The next layout is prepared on a worker thread during the warning
// minute; the shift itself only swaps prepared data, so it never stalls a frame.
// ---------------------------------------------------------------------------------------------
void GameSession::ResetRotation(World& world) {
    if (preparing_.valid()) preparing_.wait();
    preparing_ = {};
    prepared_.clear();
    preparedReady_ = false;
    preparedIndex_ = -1;
    shiftPhase_ = ShiftPhase::Calm;
    shiftProgress_ = 0.0f;
    shiftTimer_ = config_.world.rotation.intervalSeconds;
    if (rotationIndex_ != 0 || world.GetTerrain().Shifting() || !world.Settled() ||
        world.GetTerrain().Assignment() != world.AssignmentFor(0)) {
        rotationIndex_ = 0;
        const BiomeAssignment first = world.AssignmentFor(0);
        world.SetEcology(World::BuildEcology(world.Config(), world.GetTerrain(), world.SpawnPoint(), world.StaticProps(),
                                             world.ProtectedAreas(), first, 0),
                         first);
        resources_.Init(world, config_.resources);
        combat_.Clear();
    }
    rotationIndex_ = 0;
}

void GameSession::StartPreparing(const World& world, int index) {
    if (preparing_.valid() || (preparedReady_ && preparedIndex_ == index)) return;
    pendingAssignment_ = world.AssignmentFor(index);
    preparedIndex_ = index;
    preparedReady_ = false;
    // Everything the builder reads is copied or immutable (terrain grids never change after generation).
    preparing_ = std::async(std::launch::async,
                            [config = world.Config(), terrain = &world.GetTerrain(), spawn = world.SpawnPoint(),
                             statics = world.StaticProps(), areas = world.ProtectedAreas(), assignment = pendingAssignment_, index]() {
                                return World::BuildEcology(config, *terrain, spawn, statics, areas, assignment, index);
                            });
}

bool GameSession::CollectPrepared(bool wait) {
    if (preparedReady_) return true;
    if (!preparing_.valid()) return false;
    if (!wait && preparing_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
    prepared_ = preparing_.get();
    preparedReady_ = true;
    return true;
}

std::vector<ClearCircle> GameSession::Occupied(const World& world) const {
    std::vector<ClearCircle> out{{player_.Position(), player_.Radius() + 8.0f}};
    for (const Building& b : world.Buildings()) out.push_back({b.position, world.BuildingSpecOf(b.kind).radius + world.BuildingRules().placement.protectedPadding});
    if (pet_.Valid() && !pet_.IsKnockedOut()) out.push_back({pet_.position, pet_.Radius() + 8.0f});
    for (const Unit& u : units_.Units()) {
        if (u.alive) out.push_back({u.position, u.radius + 8.0f});
    }
    return out;
}

void GameSession::ApplyRemap(World& world, const std::vector<int>& remap) {
    resources_.Rebuild(world, remap);
    combat_.RemapProps(remap);
}

void GameSession::BeginShift(World& world) {
    CollectPrepared(true);  // normally ready long before; waits only if the warning was skipped
    // Buildings can be placed after the worker captured its protected areas.
    if (!world.Buildings().empty()) {
        prepared_.erase(std::remove_if(prepared_.begin(), prepared_.end(), [&](const WorldProp& prop) {
            if (prop.colliderRadius <= 0) return false;
            for (const Building& b : world.Buildings())
                if (Distance(prop.position, b.position) < world.BuildingSpecOf(b.kind).radius + world.BuildingRules().placement.protectedPadding + prop.colliderRadius) return true;
            return false;
        }), prepared_.end());
    }
    world.BeginShift(std::move(prepared_), pendingAssignment_);
    prepared_.clear();
    preparedReady_ = false;
    preparedIndex_ = -1;
    resources_.Rebuild(world, {});  // new resource props get their nodes (ids of old props unchanged)
    shiftPhase_ = ShiftPhase::Shifting;
    shiftProgress_ = 0.0f;
    ++rotationIndex_;
    PlaySfx("ui/shift", player_.Position(), SoundPriority::Ui, 0.9f);
}

void GameSession::UpdateRotation(float dt, World& world) {
    const BiomeRotationConfig& rc = config_.world.rotation;
    auto busy = [this](int id) { return resources_.Busy(id); };
    if (shiftPhase_ == ShiftPhase::Shifting) {
        shiftProgress_ = frozenShift_ >= 0.0f ? frozenShift_ : shiftProgress_ + dt / std::max(0.1f, rc.transitionSeconds);
        world.UpdateShift(shiftProgress_, Occupied(world), player_.Position(), busy);
        if (shiftProgress_ >= 1.0f) {
            ApplyRemap(world, world.EndShift());
            shiftPhase_ = ShiftPhase::Calm;
            shiftTimer_ = rc.intervalSeconds;
            const Biome here = world.BiomeAt(player_.Position());
            notifications_.Push(std::string("Entering ") + BiomeDisplayName(here), Color{170, 230, 255, 255}, 4.0f);
            // A biome reached by a shift counts as discovered too.
            if (!Discovered(here)) discovered_ |= 1u << static_cast<int>(here);
            // Phase 4B: animals of biomes that left a region go away safely, the new ones settle in.
            wildlife_.OnShiftEnd(world, units_, player_.Position());
        }
        return;
    }
    // After a shift: reveal new obstacles once their spot is free, drop lingering old nodes when done.
    if (!world.Settled()) {
        settleTimer_ -= dt;
        if (settleTimer_ <= 0.0f) {
            settleTimer_ = 0.5f;
            const std::vector<int> remap = world.SettleShift(Occupied(world), player_.Position(), busy);
            if (!remap.empty()) ApplyRemap(world, remap);
        }
    }
    if (!rc.enabled || rotationPaused_) return;
    shiftTimer_ -= dt;
    if (shiftPhase_ == ShiftPhase::Calm && shiftTimer_ <= rc.warningSeconds) {
        shiftPhase_ = ShiftPhase::Warning;
        StartPreparing(world, rotationIndex_ + 1);
        notifications_.Push("The world is about to shift!", Color{255, 196, 110, 255}, 5.0f);
        PlaySfx("ui/shift_warning", player_.Position(), SoundPriority::Ui, 0.85f);
    }
    if (shiftPhase_ == ShiftPhase::Warning) {
        CollectPrepared(false);
        if (shiftTimer_ <= 0.0f) BeginShift(world);
    }
}

void GameSession::DevForceShift(World& world) {
    if (shiftPhase_ == ShiftPhase::Shifting) return;
    StartPreparing(world, rotationIndex_ + 1);
    shiftTimer_ = 0.0f;
    shiftPhase_ = ShiftPhase::Warning;
    BeginShift(world);
}

void GameSession::DevJumpRotation(World& world, int index) {
    if (preparing_.valid()) preparing_.wait();
    preparing_ = {};
    preparedReady_ = false;
    preparedIndex_ = -1;
    index = std::max(0, index);
    const BiomeAssignment a = world.AssignmentFor(index);
    world.SetEcology(World::BuildEcology(world.Config(), world.GetTerrain(), world.SpawnPoint(), world.StaticProps(),
                                         world.ProtectedAreas(), a, index),
                     a);
    resources_.Init(world, config_.resources);
    combat_.Clear();
    rotationIndex_ = index;
    shiftPhase_ = ShiftPhase::Calm;
    shiftTimer_ = config_.world.rotation.intervalSeconds;
    RebuildWildlife(world);
}

void GameSession::SilenceWorld() {
    if (audio_ != nullptr) audio_->StopWorld();
    soundLoops_.clear();
}

void GameSession::Deny(const std::string& message, float cooldown) {
    // The same hint is not repeated every frame while a key is held.
    if (denyCooldown_ > 0.0f && message == lastDeny_) return;
    notifications_.Push(message, kWarnText, 2.5f);
    Play(SoundId::Deny, 0.5f);
    lastDeny_ = message;
    denyCooldown_ = cooldown;
}

void GameSession::Update(float dt, const FrameInput& input, World& world) {
    if (dead_) return;  // the Death Screen holds the world still until Respawn
    protection_ = std::max(0.0f, protection_ - dt);
    if (input.selectItem >= 0 && input.selectItem < kHotbarSlotCount) SelectSlot(input.selectItem);

    player_.Update(dt, input.move, input.aimWorld);
    Vector2 position = player_.Position();
    lastCollision_ = collision_.ResolveCircle(world, position, player_.Radius());
    player_.SetPosition(position);
    UpdateExploration(world);
    UpdateRotation(dt, world);

    if (input.cancelBowDraw) {
        bowDraw_ = 0;
        wasDrawing_ = false;
    }
    // Tools: hold the left mouse button to keep swinging.
    if (IsTool(equipment_.SelectedItem()) && input.useHeld && !player_.IsSwinging()) {
        const ToolStats stats = SelectedToolStats();
        const float rate = std::max(0.1f, stats.swingsPerSecond * player_.AttackSpeed());
        player_.StartSwing(1.0f / rate, stats.impactTime);
        Play(SoundId::Swing, 0.35f);
    }
    if (player_.ConsumeImpact()) PerformImpact(world);
    HandleItems(input);
    UpdateBow(dt, input);
    UpdateArrows(dt, world);
    UpdateBags(dt);

    if (pet_.Valid()) {
        aimPoint_ = input.aimWorld;
        HandlePetInput(input);
        if (petController_.Update(pet_, dt, world, collision_, player_, units_, combat_, skills_, effects_)) {
            notifications_.Push(pet_.Data()->name + " is ready to fight again!", kGoodText, 3.0f);
        }
        // Ultimate charge: fires after its wind-up, or is cancelled by hard CC / knock-out.
        if (skills_.UpdateCharge(pet_, dt, player_, units_, combat_, effects_) == ChargeEvent::Cancelled &&
            !pet_.IsKnockedOut()) {
            Deny(pet_.Data()->name + "'s Ultimate was interrupted.", 1.0f);
        }
    }
    if (wildlife_.Enabled()) {
        WildlifeSystem::Context wc;
        wc.world = &world;
        wc.collision = &collision_;
        wc.units = &units_;
        wc.effects = &effects_;
        wc.player = &player_;
        wc.pet = pet_.Valid() ? &pet_ : nullptr;
        wc.playerProtected = protection_ > 0.0f;
        const bool petUp = pet_.Valid() && !pet_.IsKnockedOut();
        const WildlifeSystem::Report report = wildlife_.Update(dt, wc);
        if (report.lastAttacker >= 0) lastKiller_ = report.lastAttacker;
        if (petUp && pet_.IsKnockedOut()) {
            notifications_.Push(pet_.Data()->name + " was knocked out!", kWarnText, 3.0f);
        }
    }
    UpdateBuildings(dt, world);
    units_.Update(dt, world, collision_, player_, effects_);
    const CombatEvents events = combat_.Update(dt, world, units_, pet_.Valid() ? &pet_ : nullptr, effects_);
    for (int i = 0; i < events.applesDelivered; ++i) FeedPet();
    // Phase 4B: the pet supporting the player (heal, shield, buff) counts towards kill assists.
    {
        const StatusEffects& st = player_.Status();
        if (pet_.Valid() && (st.Has(StatusType::Shield) || st.Has(StatusType::Regeneration) || st.Has(StatusType::Fortify) ||
                             st.Has(StatusType::Haste) || st.Has(StatusType::Overcharge))) {
            lastPetSupport_ = units_.Clock();
        }
    }
    HandleWildDeaths();
    if (player_.IsDead() && !dead_) {
        Die();
        effects_.Update(dt);
        return;
    }

    resources_.Update(dt, world, player_.Position(), player_.Radius());
    if (pet_.Valid()) {
        const Element e = pet_.Data()->element;
        if (e == Element::Water || e == Element::Earth || e == Element::Lightning) {
            const bool buff = pet_.status.Has(StatusType::Shield) || pet_.status.Has(StatusType::Overcharge) || pet_.status.Has(StatusType::Fortify);
            // Only the timed skill buff (a shield) has an end cue on the player. The passive aura
            // (Fortify / Haste / Regeneration) comes and goes with distance and stays silent;
            // the skill that grants the shield already plays its own start effect.
            const bool ally = player_.Status().Has(StatusType::Shield);
            if (elementPetBuff_ && !buff && !pet_.IsKnockedOut()) {
                vfx::ElementBuff(effects_, e, pet_.position, pet_.Radius(), true);
            }
            if (elementPlayerBuff_ && !ally) vfx::ElementBuff(effects_, e, player_.Position(), player_.Radius(), true);
            elementPetBuff_ = buff; elementPlayerBuff_ = ally;
            waterRegenFx_ -= dt;
            if (e == Element::Water && player_.Status().Has(StatusType::Regeneration) && waterRegenFx_ <= 0.0f) {
                vfx::WaterHeal(effects_, player_.Position(), player_.Radius(), true);
                waterRegenFx_ = 1.4f;
            }
        }
    }
    effects_.Update(dt);
    // Sounds queued next to the visuals this frame go to the mixer (positional).
    const std::vector<SoundCue> cues = effects_.TakeSounds();
    if (soundTap_ != nullptr) soundTap_->push_back(cues);
    for (const SoundCue& cue : cues) {
        if (cue.loopSeconds > 0.0f) {
            if (audio_ == nullptr) continue;
            SoundParams p;
            p.volume = cue.volume;
            p.priority = static_cast<SoundPriority>(cue.priority);
            p.positional = true;
            p.position = cue.position;
            const int handle = audio_->StartLoop(cue.name, p, 0.25f);
            if (handle != 0) soundLoops_.push_back(SoundLoop{handle, cue.loopSeconds});
            continue;
        }
        PlaySfx(cue.name, cue.position, static_cast<SoundPriority>(cue.priority), cue.volume, cue.minInterval, cue.pitch);
    }
    UpdateSoundLoops(dt);
    notifications_.Update(dt);
    denyCooldown_ = std::max(0.0f, denyCooldown_ - dt);
    appleCooldown_ = std::max(0.0f, appleCooldown_ - dt);
    feederCooldown_ = std::max(0.0f, feederCooldown_ - dt);
    eatAnim_ = std::max(0.0f, eatAnim_ - dt * 2.5f);
    feederAnim_ = std::max(0.0f, feederAnim_ - dt * 3.0f);
}

void GameSession::HandleItems(const FrameInput& input) {
    if (!input.usePressed) return;
    Inventory& items = player_.Items();
    const ItemsConfig& cfg = config_.items;

    if (equipment_.SelectedItem() == HeldItem::Food) return EatFood(ItemId::Meat, cfg.meatHeal);
    if (equipment_.SelectedItem() == HeldItem::Apple) {
        if (appleCooldown_ > 0.0f) return;
        if (!items.Has(ItemId::Apple)) return Deny("You have no Apples. Chop trees to find some.");
        if (player_.IsFullHealth()) return Deny("You are already at full health.");
        items.Remove(ItemId::Apple, 1);
        RefreshHeld();
        appleCooldown_ = cfg.appleCooldown;
        eatAnim_ = 1.0f;
        const float healed = player_.Heal(static_cast<float>(cfg.appleHeal));
        const Vector2 p = player_.Position();
        effects_.Text({p.x, p.y - 46.0f}, "+" + std::to_string(static_cast<int>(healed + 0.5f)) + " HP",
                      Color{120, 240, 130, 255}, 24.0f, 1.0f);
        BurstStyle crumbs;
        crumbs.colorA = Color{232, 60, 70, 255};
        crumbs.colorB = Color{255, 236, 200, 255};
        crumbs.speedMin = 30.0f;
        crumbs.speedMax = 110.0f;
        crumbs.life = 0.5f;
        effects_.Burst(Add(p, Scale(FromAngle(player_.Facing()), player_.Radius())), 8, crumbs);
        BurstStyle heal;
        heal.colorA = Color{120, 240, 130, 255};
        heal.colorB = Color{220, 255, 220, 255};
        heal.speedMin = 20.0f;
        heal.speedMax = 70.0f;
        heal.life = 0.8f;
        effects_.Burst(p, 10, heal);
        Play(SoundId::Craft, 0.5f);
        return;
    }

    if (equipment_.SelectedItem() == HeldItem::Feeder) {
        if (feederCooldown_ > 0.0f) return;
        if (!items.Has(ItemId::Apple)) return Deny("The Apple Crossbow needs Apples. Chop trees to find some.");
        const bool petReady = pet_.Valid() && !pet_.IsKnockedOut() &&
                              Distance(pet_.position, player_.Position()) <= cfg.feederRange;
        if (!petReady) return Deny("No pet in range to feed.");  // no Apple is used
        items.Remove(ItemId::Apple, 1);
        feederCooldown_ = cfg.feederCooldown;
        feederAnim_ = 1.0f;
        Projectile apple;
        apple.look = ProjectileLook::Apple;
        apple.element = Element::Neutral;
        const Vector2 dir = Normalize(Sub(pet_.position, player_.Position()));
        apple.position = Add(player_.Position(), Scale(dir, player_.Radius() + 20.0f));
        apple.speed = cfg.feederProjectileSpeed;
        apple.velocity = Scale(dir, apple.speed);
        apple.radius = 10.0f;
        apple.range = cfg.feederRange * 2.0f;
        apple.homingPet = true;
        combat_.Fire(apple);
        Play(SoundId::Swing, 0.5f);
    }
}

void GameSession::FeedPet() {
    if (!pet_.Valid() || pet_.IsKnockedOut()) return;
    const ItemsConfig& cfg = config_.items;
    const float healed = pet_.Heal(static_cast<float>(cfg.feedHeal));
    const Vector2 p = pet_.position;
    effects_.Text({p.x, p.y - 44.0f}, "+" + std::to_string(static_cast<int>(healed + 0.5f)) + " HP",
                  Color{120, 240, 130, 255}, 20.0f, 1.0f);
    effects_.Text({p.x, p.y - 70.0f}, "+" + std::to_string(cfg.feedExp) + " FEEDING EXP", kExpText, 22.0f, 1.3f);
    BurstStyle hearts;
    hearts.colorA = Color{255, 110, 140, 255};
    hearts.colorB = Color{255, 200, 210, 255};
    hearts.speedMin = 30.0f;
    hearts.speedMax = 120.0f;
    hearts.sizeMin = 3.0f;
    hearts.sizeMax = 6.0f;
    hearts.life = 0.8f;
    effects_.Burst(p, 14, hearts);
    effects_.Ring(p, 50.0f, Color{120, 240, 130, 255}, 0.4f);
    Play(SoundId::Craft, 0.6f);
    const int pointsBefore = pet_.AvailableSkillPoints();
    const int gained = pet_.AddExperience(cfg.feedExp);  // EXP even at full health
    if (gained > 0) OnPetLevelsGained(gained, pointsBefore);
}

void GameSession::HandlePetInput(const FrameInput& input) {
    // Ctrl + Q/E/F/R spends a Skill Point and never casts.
    for (int i = 0; i < kSkillSlotCount; ++i) {
        const SkillSlot slot = static_cast<SkillSlot>(i);
        if (input.skillPressed[static_cast<std::size_t>(i)] && input.ctrlDown) {
            UpgradeSkill(slot);
            continue;
        }
        if (input.ctrlDown) continue;
        if (input.skillPressed[static_cast<std::size_t>(i)]) {
            const CastResult check = skills_.CanCast(pet_, slot);
            if (check != CastResult::Cast) {
                const SkillData* skill = skills_.Skill(pet_, slot);
                const std::string name = skill != nullptr ? skill->name : std::string(SkillSlotKey(slot));
                if (skill == nullptr) {
                    Deny(pet_.Data()->name + "'s " + (slot == SkillSlot::R ? "Ultimate" : "skill") +
                         " is not available yet.");
                } else if (check == CastResult::NotLearned) {
                    Deny(name + " is not learned yet. Spend a Skill Point with Ctrl+" + SkillSlotKey(slot) + ".");
                } else if (check == CastResult::OnCooldown) {
                    Deny(name + " is on cooldown.", 0.6f);
                } else if (check == CastResult::KnockedOut) {
                    Deny(pet_.Data()->name + " is knocked out.");
                } else if (check == CastResult::Charging) {
                    Deny(pet_.Data()->name + " is charging its Ultimate.", 0.6f);
                }
                continue;
            }
            if (input.castMode == CastMode::Instant) {
                TryCast(slot, input.aimWorld);
            } else {
                aimingSlot_ = i;
            }
        }
        if (input.skillReleased[static_cast<std::size_t>(i)] && aimingSlot_ == i) {
            aimingSlot_ = -1;
            TryCast(slot, input.aimWorld);
        }
    }

    // Right click: cancels aiming, otherwise commands the pet.
    if (input.commandPressed) {
        if (aimingSlot_ >= 0) {
            aimingSlot_ = -1;
        } else if (!pet_.IsKnockedOut()) {
            const int unit = units_.UnitAt(input.aimWorld, 26.0f);
            if (unit >= 0) {
                petController_.CommandAttack(pet_, unit);
            } else {
                petController_.CommandMove(pet_, input.aimWorld);
            }
        }
    }
    if (input.recallPressed) {
        aimingSlot_ = -1;
        petController_.CommandRecall(pet_);
    }
}

void GameSession::TryCast(SkillSlot slot, Vector2 aim) {
    const CastResult result = skills_.Cast(pet_, slot, aim, player_, units_, combat_, effects_);
    if (result == CastResult::NoTarget) {
        Deny("No target in range.", 0.8f);
    } else if (result == CastResult::Cast) {
        // Skills with their own effects play their sounds from the VFX presets.
        const SkillData* skill = skills_.Skill(pet_, slot);
        if (skill == nullptr || !SkillSystem::HasOwnEffects(*skill)) Play(SoundId::Swing, 0.6f);
    }
}

bool GameSession::UpgradeSkill(SkillSlot slot) {
    if (!pet_.Valid()) return false;
    const SkillData* skill = skills_.Skill(pet_, slot);
    const std::string name = skill != nullptr ? skill->name : std::string(SkillSlotKey(slot));
    switch (pet_.CanUpgrade(slot)) {
        case UpgradeBlock::None: break;
        case UpgradeBlock::NoPoints: Deny("No Skill Points available."); return false;
        case UpgradeBlock::MaxRank: Deny(name + " is already at max rank."); return false;
        case UpgradeBlock::LevelTooLow:
            Deny(name + " Rank " + std::to_string(pet_.SkillRank(slot) + 1) + " needs pet Level " +
                 std::to_string(pet_.NextRankLevel(slot)) + ".");
            return false;
        case UpgradeBlock::NoSkill:
            Deny(pet_.Data()->name + "'s " + (slot == SkillSlot::R ? "Ultimate" : "skill") + " is not available yet.");
            return false;
    }
    pet_.Upgrade(slot);
    const int rank = pet_.SkillRank(slot);
    notifications_.Push(rank == 1 ? "Learned " + name + "!" : name + " upgraded to Rank " + std::to_string(rank) + "!",
                        kExpText, 2.5f);
    effects_.Ring(pet_.position, 60.0f, CombatSystem::ElementColor(pet_.Data()->element), 0.45f);
    Play(SoundId::TierUp, 0.5f);
    return true;
}

void GameSession::OnPetLevelsGained(int gained, int previousPoints) {
    (void)gained;
    const Vector2 p = pet_.position;
    pet_.levelUpGlow = 1.0f;
    effects_.Ring(p, 100.0f, CombatSystem::ElementColor(pet_.Data()->element), 0.7f);
    effects_.Text({p.x, p.y - 92.0f}, "PET LEVEL UP!", kGoldText, 26.0f, 1.5f);
    std::string text = pet_.Data()->name + " reached Level " + std::to_string(pet_.Level()) + "!";
    const int newPoints = pet_.AvailableSkillPoints() - previousPoints;
    if (newPoints > 0) text += " +" + std::to_string(newPoints) + " Skill Point";
    if (newPoints > 1) text += "s";
    notifications_.Push(text, kGoldText, 3.5f);
    Play(SoundId::LevelUp, 0.7f);
}

void GameSession::PerformImpact(World& world) {
    const ToolStats stats = SelectedToolStats();
    const Vector2 forward = FromAngle(player_.Facing());
    const Vector2 hitCenter = Add(player_.Position(), Scale(forward, player_.Radius() + stats.reach));
    if (HitWildAnimal(hitCenter, stats)) return;  // Phase 4B: animals before resources
    const int target = resources_.FindTarget(world, hitCenter, stats.hitRadius);
    if (target < 0) return;  // swinging at the air

    const GatherResult hit = resources_.Gather(world, target, stats, hitCenter);
    if (!hit.hitNode) return;

    const bool stone = hit.type == ResourceType::Stone;
    if (hit.needsBetterTool) {
        BurstStyle sparks;
        sparks.colorA = Color{200, 204, 210, 255};
        sparks.colorB = Color{255, 255, 255, 255};
        sparks.speedMin = 40.0f;
        sparks.speedMax = 120.0f;
        sparks.sizeMin = 1.5f;
        sparks.sizeMax = 3.0f;
        sparks.life = 0.3f;
        effects_.Burst(hit.contactPoint, 5, sparks);
        Play(SoundId::Deny, 0.5f);
        if (denyCooldown_ <= 0.0f) {
            const bool hasPickaxe = equipment_.Owns(ToolKind::Pickaxe);
            notifications_.Push(hasPickaxe ? "Switch to your Pickaxe (3) to mine stone."
                                           : "You need a Pickaxe to mine stone. Press C to craft one.",
                                kWarnText, 2.5f);
            denyCooldown_ = 1.5f;
        }
        return;
    }

    // Particles: wood chips (+ leaves from trees) or stone chips.
    BurstStyle chips;
    chips.squares = true;
    chips.direction = std::atan2(player_.Position().y - hit.contactPoint.y, player_.Position().x - hit.contactPoint.x);
    chips.spread = 2.4f;
    chips.colorA = stone ? Color{120, 126, 136, 255} : Color{124, 84, 50, 255};
    chips.colorB = stone ? Color{196, 201, 208, 255} : Color{214, 166, 108, 255};
    effects_.Burst(hit.contactPoint, 9, chips);
    if (hit.kind == PropKind::Tree) {
        BurstStyle leaves;
        leaves.colorA = Color{126, 194, 58, 255};
        leaves.colorB = Color{176, 223, 102, 255};
        leaves.speedMin = 30.0f;
        leaves.speedMax = 110.0f;
        leaves.sizeMin = 3.0f;
        leaves.sizeMax = 6.0f;
        leaves.life = 0.9f;
        effects_.Burst(hit.nodePosition, 6, leaves);
    }

    Inventory& items = player_.Items();
    GiveItem(ResourceItem(hit.type), hit.amount, hit.nodePosition, false);
    effects_.Text({hit.nodePosition.x, hit.nodePosition.y - 30.0f},
                  "+" + std::to_string(hit.amount) + " " + ResourceName(hit.type), stone ? kStoneText : kWoodText);
    Play(stone ? SoundId::GatherStone : SoundId::GatherWood, 0.8f);

    // Design Update 1: 20% chance of an Apple for every successful hit on a tree.
    if (hit.kind == PropKind::Tree && hit.amount > 0) {
        std::uniform_real_distribution<float> roll(0.0f, 1.0f);
        if (roll(rng_) < config_.items.appleDropChance && items.Count(ItemId::Apple) < config_.items.appleMaxStack) {
            GiveItem(ItemId::Apple, 1, hit.nodePosition, false);
            effects_.Text({hit.nodePosition.x, hit.nodePosition.y - 56.0f}, "+1 Apple", Color{255, 120, 120, 255}, 22.0f,
                          1.2f);
            BurstStyle leafy;
            leafy.colorA = Color{232, 60, 70, 255};
            leafy.colorB = Color{126, 194, 58, 255};
            leafy.speedMin = 30.0f;
            leafy.speedMax = 90.0f;
            leafy.life = 0.6f;
            effects_.Burst(hit.nodePosition, 6, leafy);
        }
    }

    if (hit.depleted) {
        items.gold += hit.gold;
        BurstStyle dust;
        dust.colorA = stone ? Color{150, 156, 166, 255} : Color{110, 160, 70, 255};
        dust.colorB = stone ? Color{210, 214, 220, 255} : Color{170, 214, 110, 255};
        dust.speedMin = 60.0f;
        dust.speedMax = 200.0f;
        dust.sizeMin = 4.0f;
        dust.sizeMax = 8.0f;
        dust.life = 0.7f;
        effects_.Burst(hit.nodePosition, 22, dust);
        if (hit.gold > 0) {
            effects_.Text({hit.nodePosition.x, hit.nodePosition.y - 6.0f}, "+" + std::to_string(hit.gold) + " Gold",
                          kGoldText, 22.0f, 1.3f);
        }
    }

    const int previousTier = CurrentTier();
    const int gained = player_.AddExperience(hit.experience);
    if (gained > 0) OnLevelsGained(gained, previousTier);
}

// ---------------------------------------------------------------------------------------------
// Phase 4B: fighting wild animals, rewards, death and respawn
// ---------------------------------------------------------------------------------------------
bool GameSession::HitWildAnimal(Vector2 hitCenter, const ToolStats& stats) {
    int best = -1;
    float bestDist = 1e9f;
    for (const Unit& u : units_.Units()) {
        if (u.kind != UnitKind::Wild || !u.alive || u.wildState == WildState::Leaving) continue;
        const float d = Distance(u.position, hitCenter) - u.radius;
        if (d <= stats.hitRadius && d < bestDist) {
            bestDist = d;
            best = u.id;
        }
    }
    if (best < 0) return false;
    Unit* u = units_.Get(best);
    const float damage = stats.damage + player_.AttackBonus();
    const Vector2 dir = Normalize(Sub(u->position, player_.Position()));
    units_.Damage(best, damage, Color{255, 236, 200, 255}, effects_, false, DamageSource::Player);
    if (u->alive) u->knockVelocity = Add(u->knockVelocity, Scale(dir, 260.0f * Clamp(24.0f / u->radius, 0.5f, 1.4f)));
    BurstStyle tufts;
    tufts.colorA = Color{255, 244, 222, 255};
    tufts.colorB = Color{196, 170, 130, 255};
    tufts.direction = std::atan2(dir.y, dir.x);
    tufts.spread = 1.4f;
    tufts.speedMin = 60.0f;
    tufts.speedMax = 170.0f;
    tufts.sizeMin = 2.0f;
    tufts.sizeMax = 4.5f;
    tufts.life = 0.4f;
    effects_.Burst(Add(u->position, Scale(dir, -u->radius * 0.6f)), 8, tufts);
    PlaySfx("wild/hit", u->position, SoundPriority::Impact, 0.85f, 0.04f);
    return true;
}

void GameSession::HandleWildDeaths() {
    for (const UnitSystem::Death& d : units_.TakeDeaths()) {
        wildlife_.OnDeath(d, units_);
        RewardKill(d);
    }
}

void GameSession::RewardKill(const UnitSystem::Death& death) {
    const WildSpecies* s = wildlife_.Species(death.species);
    if (s == nullptr) return;
    const Vector2 p = death.position;
    Inventory& items = player_.Items();
    PlaySfx("wild/die", p, SoundPriority::Impact, 0.8f, 0.0f, s->pitch);
    // Gold and the rare Elemental Shard.
    if (s->gold > 0) {
        items.gold += s->gold;
        effects_.Text({p.x, p.y - 8.0f}, "+" + std::to_string(s->gold) + " Gold", kGoldText, 22.0f, 1.3f);
        PlaySfx("ui/coin", p, SoundPriority::Ui, 0.6f, 0.08f);
    }
    if (s->shardChance > 0.0f && std::uniform_real_distribution<float>(0.0f, 1.0f)(rng_) < s->shardChance) {
        GiveItem(ItemId::ElementalShard, 1, p, false);
        effects_.Text({p.x, p.y - 58.0f}, "+1 Elemental Shard", Color{170, 220, 255, 255}, 22.0f, 1.6f);
    }
    // Phase 4C-1: animal drops (meat, hide, fangs, silk...).
    float dropY = p.y - 82.0f;
    for (const WildDrop& drop : s->drops) {
        if (std::uniform_real_distribution<float>(0.0f, 1.0f)(rng_) >= drop.chance) continue;
        const int n = std::uniform_int_distribution<int>(drop.min, drop.max)(rng_);
        if (n <= 0) continue;
        GiveItem(drop.item, n, p, false);
        effects_.Text({p.x, dropY}, "+" + std::to_string(n) + " " + GetItemInfo(drop.item).name, Color{236, 214, 176, 255}, 20.0f, 1.5f);
        dropY -= 22.0f;
    }
    // Player EXP for every animal the team defeats.
    const WildlifeRules rules = wildlife_.Database() != nullptr ? wildlife_.Database()->Rules() : WildlifeRules{};
    const int playerExp = static_cast<int>(std::lround(static_cast<float>(s->exp) * rules.playerKillExp));
    effects_.Text({p.x, p.y - 34.0f}, "+" + std::to_string(playerExp) + " EXP", kExpText, 22.0f, 1.3f);
    const int previousTier = CurrentTier();
    const int gained = player_.AddExperience(playerExp);
    if (gained > 0) OnLevelsGained(gained, previousTier);
    // Pet EXP: rules.petKillExp for its own kill, rules.petAssistExp as an assist (damage, crowd control or support within the
    // assist window). Never both for one animal.
    if (!pet_.Valid() || pet_.IsKnockedOut()) return;
    const float window = wildlife_.Database() != nullptr ? wildlife_.Database()->Rules().assistWindow : 10.0f;
    const bool petKill = death.killer == DamageSource::Pet;
    const bool assist = !petKill && (death.petHelped || units_.Clock() - lastPetSupport_ <= window);
    if (!petKill && !assist) return;
    const int amount = static_cast<int>(std::lround(static_cast<float>(s->exp) * (petKill ? rules.petKillExp : rules.petAssistExp)));
    const Vector2 q = pet_.position;
    effects_.Text({q.x, q.y - 70.0f}, "+" + std::to_string(amount) + (petKill ? " EXP" : " ASSIST EXP"), kExpText, 20.0f, 1.3f);
    const int points = pet_.AvailableSkillPoints();
    const int petGained = pet_.AddExperience(amount);
    if (petGained > 0) OnPetLevelsGained(petGained, points);
}

void GameSession::Die() {
    // The penalty is applied exactly once, here (PHASE_4_PLAN 14.1): Level 1 / EXP 0, the whole
    // inventory and hotbar, crafted tools, Gold 0. Pets, the world and the rotation timer stay.
    dead_ = true;
    ++deaths_;
    death_ = DeathReport{};
    death_.level = player_.Level();
    death_.experience = player_.Experience();
    death_.items = player_.Items();
    for (ToolKind kind : {ToolKind::Sword, ToolKind::Axe, ToolKind::Pickaxe}) {
        if (equipment_.Owns(kind)) death_.tools.push_back(equipment_.ToolName(kind, player_.Level()));
    }
    const WildSpecies* killer = wildlife_.Species(lastKiller_);
    death_.killer = killer != nullptr ? killer->name : "the wild";
    if (pet_.Valid()) {
        death_.petName = pet_.Data()->name;
        death_.petLevel = pet_.Level();
        death_.petKnockedOut = pet_.IsKnockedOut();
    }
    for (int b = 0; b < static_cast<int>(Biome::Count); ++b) death_.discoveredBiomes += Discovered(static_cast<Biome>(b)) ? 1 : 0;

    player_.SetLevel(1);
    player_.TakeDamage(1.0e6f, true);  // SetLevel keeps at least 1 HP: the HUD behind the Death Screen shows 0
    player_.Items() = Inventory{};
    equipment_.Reset();
    GiveStarterItems();  // the Apple Crossbow is a starter item (kept, PHASE_4_PLAN 14.1)
    arrows_.clear();
    bowDraw_ = 0.0f;
    aimingSlot_ = -1;
    appleCooldown_ = feederCooldown_ = 0.0f;
    wildlife_.ForgetPlayer(units_);
    const Vector2 p = player_.Position();
    BurstStyle wisp;
    wisp.colorA = Color{236, 232, 255, 255};
    wisp.colorB = Color{170, 160, 210, 255};
    wisp.speedMin = 30.0f;
    wisp.speedMax = 110.0f;
    wisp.sizeMin = 4.0f;
    wisp.sizeMax = 9.0f;
    wisp.life = 1.2f;
    effects_.Burst(p, 22, wisp);
}

void GameSession::Respawn(World& world) {
    if (!dead_) return;
    dead_ = false;
    player_.Revive();
    Vector2 at = world.SpawnPoint();
    collision_.ResolveCircle(world, at, player_.Radius(), 8);
    player_.SetPosition(at);
    // The pet comes along with the HP and knock-out timer it had (no free heal).
    if (pet_.Valid()) petController_.PlaceNear(pet_, player_, world);
    protection_ = wildlife_.Database() != nullptr ? wildlife_.Database()->Rules().respawnProtection : 5.0f;
    wildlife_.ForgetPlayer(units_);
    effects_.Ring(at, 110.0f, Color{255, 240, 200, 255}, 0.8f);
    BurstStyle glow;
    glow.colorA = Color{255, 244, 210, 255};
    glow.colorB = Color{255, 214, 120, 255};
    glow.speedMin = 40.0f;
    glow.speedMax = 140.0f;
    glow.life = 0.9f;
    effects_.Burst(at, 18, glow);
    notifications_.Push("You wake up at the camp.", kGoodText, 3.5f);
}

void GameSession::OnLevelsGained(int gained, int previousTier) {
    (void)gained;
    const Vector2 p = player_.Position();
    effects_.Ring(p, 130.0f, Color{255, 214, 92, 255}, 0.7f);
    effects_.Ring(p, 90.0f, Color{255, 246, 200, 255}, 0.5f);
    BurstStyle sparkle;
    sparkle.colorA = Color{255, 214, 92, 255};
    sparkle.colorB = Color{255, 250, 220, 255};
    sparkle.speedMin = 80.0f;
    sparkle.speedMax = 240.0f;
    sparkle.sizeMin = 2.5f;
    sparkle.sizeMax = 5.0f;
    sparkle.life = 0.9f;
    effects_.Burst(p, 28, sparkle);
    effects_.Text({p.x, p.y - 60.0f}, "LEVEL UP!", kGoldText, 34.0f, 1.6f);
    notifications_.Push("Level Up! You reached Level " + std::to_string(player_.Level()) + ".", kGoldText, 3.5f);
    Play(SoundId::LevelUp, 0.9f);

    const int tier = CurrentTier();
    if (tier != previousTier && equipment_.HasAnyCraftedTool()) {
        notifications_.Push("Your tools were upgraded to " + equipment_.Tier(tier).name + "!", kExpText, 4.0f);
        effects_.Ring(p, 170.0f, equipment_.Tier(tier).color, 0.9f);
        Play(SoundId::TierUp, 0.8f);
    }
}

CraftResult GameSession::Craft(ToolKind kind) {
    const CraftResult result = equipment_.Craft(kind, player_.Items());
    const std::string name = equipment_.ToolName(kind, player_.Level());
    switch (result) {
        case CraftResult::Crafted:
            SelectTool(kind);
            notifications_.Push("Crafted " + Article(name) + " " + name + "!", kGoodText, 3.0f);
            effects_.Ring(player_.Position(), 90.0f, equipment_.Tier(CurrentTier()).color, 0.5f);
            Play(SoundId::Craft);
            break;
        case CraftResult::NotEnoughWood:
            notifications_.Push("Not enough Wood: " + name + " needs " +
                                    std::to_string(equipment_.Config().Tool(kind).recipeWood) + ".",
                                kWarnText, 2.5f);
            Play(SoundId::Deny, 0.6f);
            break;
        case CraftResult::AlreadyOwned:
            notifications_.Push("You already have " + Article(name) + " " + name + ".", kWarnText, 2.0f);
            break;
        case CraftResult::NoSpace:
            Deny("Inventory full.");
            break;
        default: break;
    }
    return result;
}

// ---------------------------------------------------------------------------------------------
// Phase 4C-1: hotbar, inventory, loot bags, food, Bow and Arrows
// ---------------------------------------------------------------------------------------------
void GameSession::GiveStarterItems() {
    player_.Items().Add(ItemId::AppleCrossbow, 1);  // home slot 6 (key 6), as before
    selectedSlot_ = 3;                              // empty slot = bare hands
    equipment_.SyncOwnership(player_.Items());
    RefreshHeld();
}

void GameSession::RefreshHeld() {
    const ItemStack& s = player_.Items().Slot(selectedSlot_);
    equipment_.SyncOwnership(player_.Items());
    // An empty Apple home slot still means "Apple in hand" (eating says there are none), like before.
    HeldItem held = s.Empty() ? HeldItem::Hands : HeldOf(s.id);
    if (s.Empty() && selectedSlot_ == GetItemInfo(ItemId::Apple).homeSlot) held = HeldItem::Apple;
    equipment_.SetHeld(held);
    if (held != HeldItem::Bow) bowDraw_ = 0.0f;
}

bool GameSession::SelectSlot(int slot) {
    if (slot < 0 || slot >= kHotbarSlotCount) return false;
    const ItemStack& s = player_.Items().Slot(slot);
    // Locked hints (Q7): the home slot of a tool that was never crafted.
    if (s.Empty()) {
        for (ToolKind kind : {ToolKind::Sword, ToolKind::Axe, ToolKind::Pickaxe}) {
            if (GetItemInfo(ToolItem(kind)).homeSlot == slot && !equipment_.Owns(kind)) {
                const std::string tool = equipment_.Config().Tool(kind).name;
                Deny("You don't have " + Article(tool) + " " + tool + " yet. Press C to craft one.");
                return false;
            }
        }
    }
    selectedSlot_ = slot;
    RefreshHeld();
    const HeldItem held = equipment_.SelectedItem();
    if ((held == HeldItem::Apple || held == HeldItem::Feeder) && !player_.Items().Has(ItemId::Apple)) {
        notifications_.Push(held == HeldItem::Apple ? "No Apples yet. Chop trees to find some."
                                                    : "Apple Crossbow: needs Apples to feed your pet.",
                            kWarnText, 2.0f);
    }
    if (held == HeldItem::Bow && !player_.Items().Has(ItemId::Arrow)) {
        notifications_.Push("No Arrows. Craft them with Wood and Stone (C).", kWarnText, 2.0f);
    }
    return true;
}

bool GameSession::SelectTool(ToolKind kind) {
    const ItemId id = ToolItem(kind);
    for (int i = 0; i < kHotbarSlotCount; ++i) {
        if (player_.Items().Slot(i).id == id) return SelectSlot(i);
    }
    return SelectSlot(GetItemInfo(id).homeSlot);
}

void GameSession::InventoryMove(int from, int to) {
    player_.Items().Move(from, to);
    RefreshHeld();
}

void GameSession::InventoryQuickMove(int from) {
    player_.Items().QuickMove(from);
    RefreshHeld();
}

void GameSession::InventorySplit(int from) {
    player_.Items().Split(from);
    RefreshHeld();
}

void GameSession::InventorySort() {
    player_.Items().SortBackpack();
    RefreshHeld();
}

void GameSession::GiveItem(ItemId item, int amount, Vector2 where, bool showText) {
    if (item == ItemId::None || amount <= 0) return;
    const int left = player_.Items().Add(item, amount);
    if (showText && amount - left > 0) {
        effects_.Text({where.x, where.y - 30.0f}, "+" + std::to_string(amount - left) + " " + GetItemInfo(item).name, kGoodText);
    }
    RefreshHeld();
    if (left <= 0) return;
    // Q6: nothing is lost silently. What does not fit drops as a bag (joins a bag lying close by).
    LootBag* bag = nullptr;
    for (LootBag& b : bags_) {
        if (Distance(b.position, where) < 90.0f) bag = &b;
    }
    if (bag == nullptr) {
        bags_.push_back(LootBag{});
        bag = &bags_.back();
        bag->position = where;
    }
    bag->life = config_.items.bagLifetime;
    bag->pickupDelay = 1.0f;
    bool merged = false;
    for (ItemStack& st : bag->items) {
        if (st.id == item) {
            st.count += left;
            merged = true;
            break;
        }
    }
    if (!merged) bag->items.push_back(ItemStack{item, left});
    if (fullDenyTimer_ <= 0.0f) {
        notifications_.Push("Inventory full: dropped a bag on the ground.", kWarnText, 2.5f);
        Play(SoundId::Deny, 0.5f);
        fullDenyTimer_ = 3.0f;
    }
}

void GameSession::UpdateBags(float dt) {
    fullDenyTimer_ = std::max(0.0f, fullDenyTimer_ - dt);
    for (LootBag& b : bags_) {
        b.life -= dt;
        b.bob += dt;
        b.pickupDelay -= dt;
        if (b.pickupDelay > 0.0f || Distance(b.position, player_.Position()) > player_.Radius() + 46.0f) continue;
        bool took = false;
        for (ItemStack& st : b.items) {
            const int left = player_.Items().Add(st.id, st.count);
            took = took || left < st.count;
            st.count = left;
        }
        b.items.erase(std::remove_if(b.items.begin(), b.items.end(), [](const ItemStack& st) { return st.count <= 0; }), b.items.end());
        if (took) {
            Play(SoundId::Craft, 0.4f);
            RefreshHeld();
        }
        if (!b.items.empty()) b.pickupDelay = 2.0f;  // still full: try again later, without spam
    }
    bags_.erase(std::remove_if(bags_.begin(), bags_.end(), [](const LootBag& b) { return b.life <= 0.0f || b.items.empty(); }),
                bags_.end());
}

void GameSession::EatFood(ItemId food, int heal) {
    if (appleCooldown_ > 0.0f) return;
    Inventory& items = player_.Items();
    if (!items.Has(food)) return Deny("You have no " + GetItemInfo(food).name + ".");
    if (player_.IsFullHealth()) return Deny("You are already at full health.");
    items.Remove(food, 1);
    appleCooldown_ = config_.items.appleCooldown;
    eatAnim_ = 1.0f;
    const float healed = player_.Heal(static_cast<float>(heal));
    const Vector2 p = player_.Position();
    effects_.Text({p.x, p.y - 46.0f}, "+" + std::to_string(static_cast<int>(healed + 0.5f)) + " HP", Color{120, 240, 130, 255}, 24.0f, 1.0f);
    BurstStyle crumbs;
    crumbs.colorA = Color{196, 92, 70, 255};
    crumbs.colorB = Color{255, 214, 170, 255};
    crumbs.speedMin = 30.0f;
    crumbs.speedMax = 110.0f;
    crumbs.life = 0.5f;
    effects_.Burst(Add(p, Scale(FromAngle(player_.Facing()), player_.Radius())), 8, crumbs);
    Play(SoundId::Craft, 0.5f);
    RefreshHeld();
}

void GameSession::UpdateBow(float dt, const FrameInput& input) {
    bowCooldown_ = std::max(0.0f, bowCooldown_ - dt);
    const bool holding = equipment_.SelectedItem() == HeldItem::Bow;
    const ItemsConfig& cfg = config_.items;
    if (!holding) {
        bowDraw_ = 0.0f;
        wasDrawing_ = false;
        return;
    }
    // Hold to draw (a creak at the start), release to shoot. No Arrows: a hint instead.
    if (input.useHeld && bowCooldown_ <= 0.0f) {
        if (!player_.Items().Has(ItemId::Arrow)) {
            if (input.usePressed) Deny("No Arrows. Craft them with Wood and Stone (C).");
            return;
        }
        if (!wasDrawing_) PlaySfx("bow/draw", player_.Position(), SoundPriority::Basic, 0.6f, 0.2f);
        wasDrawing_ = true;
        bowDraw_ = std::min(1.0f, bowDraw_ + dt / std::max(0.05f, cfg.bowDrawTime));
        return;
    }
    if (!wasDrawing_) return;
    wasDrawing_ = false;
    const float power = bowDraw_;
    bowDraw_ = 0.0f;
    if (power < 0.08f || player_.Items().Remove(ItemId::Arrow, 1) <= 0) return;
    ArrowShot a;
    const Vector2 dir = Normalize(Sub(input.aimWorld, player_.Position()));
    a.position = Add(player_.Position(), Scale(dir, player_.Radius() + 18.0f));
    a.velocity = Scale(dir, cfg.arrowSpeed * (0.7f + 0.3f * power));
    a.range = cfg.bowRange * (0.6f + 0.4f * power);
    a.damage = Lerp(cfg.bowMinDamage, cfg.bowMaxDamage, power) + player_.AttackBonus();
    arrows_.push_back(a);
    bowCooldown_ = cfg.bowCooldown;
    feederAnim_ = 1.0f;  // the same recoil pose drives the bow release
    PlaySfx("bow/shoot", player_.Position(), SoundPriority::Basic, 0.7f + 0.3f * power);
    RefreshHeld();
}

void GameSession::UpdateArrows(float dt, World& world) {
    std::vector<int> nearby;
    for (ArrowShot& a : arrows_) {
        if (a.stuck >= 0.0f) {
            a.stuck += dt;
            continue;
        }
        const Vector2 step = Scale(a.velocity, dt);
        a.position = Add(a.position, step);
        a.travelled += Length(step);
        // Animals and training targets.
        int hit = -1;
        for (const Unit& u : units_.Units()) {
            if (!u.alive || (u.kind == UnitKind::Wild && (u.dormant || u.wildState == WildState::Leaving))) continue;
            if (Distance(u.position, a.position) < u.radius + 8.0f) {
                hit = u.id;
                break;
            }
        }
        if (hit >= 0) {
            Unit* u = units_.Get(hit);
            units_.Damage(hit, a.damage, Color{255, 236, 200, 255}, effects_, false, DamageSource::Player);
            if (u != nullptr && u->alive) u->knockVelocity = Add(u->knockVelocity, Scale(Normalize(a.velocity), 120.0f));
            PlaySfx("bow/hit", a.position, SoundPriority::Impact, 0.8f, 0.04f);
            a.stuck = 10.0f;  // gone at once
            continue;
        }
        // Trees, rocks and the world border stop it (it stays stuck for a moment).
        bool blocked = world.GetTerrain().Edge(a.position) < 0.0f;
        if (!blocked) {
            world.QueryColliders(a.position, 6.0f, nearby);
            for (int id : nearby) {
                const WorldProp& p = world.Props()[static_cast<std::size_t>(id)];
                if (p.active && p.colliderRadius > 0.0f && Distance(p.position, a.position) < p.colliderRadius + 4.0f) blocked = true;
            }
        }
        if (blocked || a.travelled >= a.range) {
            a.stuck = 0.0f;
            if (blocked) PlaySfx("bow/hit", a.position, SoundPriority::Basic, 0.5f, 0.04f);
        }
    }
    arrows_.erase(std::remove_if(arrows_.begin(), arrows_.end(), [](const ArrowShot& a) { return a.stuck > 1.5f; }), arrows_.end());
}

bool GameSession::CanCraftItem(ItemId item) const {
    const Inventory& inv = player_.Items();
    const ItemsConfig& cfg = config_.items;
    if (item == ItemId::Bow) {
        return player_.Level() >= cfg.bowMinLevel && !inv.Has(ItemId::Bow) && inv.Count(ItemId::Wood) >= cfg.bowWood &&
               inv.Count(ItemId::Stone) >= cfg.bowStone;
    }
    if (item == ItemId::Arrow) return inv.Count(ItemId::Wood) >= cfg.arrowWood && inv.Count(ItemId::Stone) >= cfg.arrowStone;
    return false;
}

CraftResult GameSession::CraftItem(ItemId item) {
    Inventory& inv = player_.Items();
    const ItemsConfig& cfg = config_.items;
    const bool bow = item == ItemId::Bow;
    if (!bow && item != ItemId::Arrow) return CraftResult::NotCraftable;
    const int wood = bow ? cfg.bowWood : cfg.arrowWood;
    const int stone = bow ? cfg.bowStone : cfg.arrowStone;
    const int yield = bow ? 1 : cfg.arrowYield;
    CraftResult result = CraftResult::Crafted;
    if (bow && inv.Has(ItemId::Bow)) result = CraftResult::AlreadyOwned;
    else if (bow && player_.Level() < cfg.bowMinLevel) result = CraftResult::LevelTooLow;
    else if (inv.Count(ItemId::Wood) < wood) result = CraftResult::NotEnoughWood;
    else if (inv.Count(ItemId::Stone) < stone) result = CraftResult::NotEnoughStone;
    else if (inv.SpaceFor(item) < yield) result = CraftResult::NoSpace;
    const std::string name = GetItemInfo(item).name;
    switch (result) {
        case CraftResult::Crafted:
            inv.Remove(ItemId::Wood, wood);
            inv.Remove(ItemId::Stone, stone);
            inv.Add(item, yield);
            notifications_.Push(bow ? "Crafted a Bow!" : "Crafted " + std::to_string(yield) + " Arrows!", kGoodText, 3.0f);
            effects_.Ring(player_.Position(), 90.0f, Color{214, 170, 110, 255}, 0.5f);
            Play(SoundId::Craft);
            RefreshHeld();
            break;
        case CraftResult::AlreadyOwned: Deny("You already have a Bow."); break;
        case CraftResult::LevelTooLow: Deny("The Bow unlocks at Level " + std::to_string(cfg.bowMinLevel) + "."); break;
        case CraftResult::NotEnoughWood: Deny("Not enough Wood: " + name + " needs " + std::to_string(wood) + "."); break;
        case CraftResult::NotEnoughStone: Deny("Not enough Stone: " + name + " needs " + std::to_string(stone) + "."); break;
        case CraftResult::NoSpace: Deny("Inventory full."); break;
        default: break;
    }
    return result;
}

void GameSession::DevGrantResources(int amount) {
    Inventory& items = player_.Items();
    items.Add(ItemId::Wood, amount);
    items.Add(ItemId::Stone, amount);
    items.gold += amount * 5;
    items.Add(ItemId::Apple, std::min(config_.items.appleMaxStack - items.Count(ItemId::Apple), amount / 4));
    RefreshHeld();
    notifications_.Push("[Dev] +" + std::to_string(amount) + " Wood and Stone, +" + std::to_string(amount / 4) + " Apples",
                        kExpText, 2.0f);
}

void GameSession::DevAddPetLevels(int levels) {
    if (!pet_.Valid()) return;
    const int points = pet_.AvailableSkillPoints();
    const int before = pet_.Level();
    pet_.SetLevel(before + levels);
    if (pet_.Level() > before) OnPetLevelsGained(pet_.Level() - before, points);
}

void GameSession::DevAddLevels(int levels, World& world) {
    (void)world;
    const int previousTier = CurrentTier();
    const int before = player_.Level();
    player_.SetLevel(before + levels);
    if (player_.Level() > before) OnLevelsGained(player_.Level() - before, previousTier);
}

}  // namespace elymon
