#include "systems/WildlifeSystem.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "entities/Pet.h"
#include "entities/Player.h"
#include "systems/EffectsSystem.h"
#include "world/CollisionSystem.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr float kOutOfSight = 1250.0f;     // farther than this from the player = off screen
constexpr float kNestSpacing = 380.0f;
constexpr float kTrainingClear = 650.0f;
constexpr float kPackCall = 900.0f;
constexpr float kLazyStep = 0.3f;          // seconds between thoughts of a far animal
constexpr float kDyingSeconds = 3.0f;      // a dead animal's slot stays reserved this long
constexpr float kLeaveSeconds = 1.6f;      // fade-out of an animal leaving after a biome shift
constexpr float kSpawnFade = 0.8f;
constexpr Color kBiteText{255, 110, 100, 255};

float Rand(std::mt19937& rng, float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng); }

bool Fighting(const Unit& u) {
    return u.threat != 0 && (u.wildState == WildState::Chase || u.wildState == WildState::Attack);
}
}  // namespace

const char* WildStateName(WildState state) {
    switch (state) {
        case WildState::Idle: return "Idle";
        case WildState::Wander: return "Wander";
        case WildState::Rest: return "Rest";
        case WildState::Flee: return "Flee";
        case WildState::Chase: return "Chase";
        case WildState::Attack: return "Attack";
        case WildState::Return: return "Return";
        case WildState::Leaving: return "Leaving";
    }
    return "?";
}

void WildlifeSystem::Init(const WildlifeDatabase* db) { db_ = db; }

const WildSpecies* WildlifeSystem::Species(int index) const {
    if (db_ == nullptr || index < 0 || index >= static_cast<int>(db_->Species().size())) return nullptr;
    return &db_->Species()[static_cast<std::size_t>(index)];
}

int WildlifeSystem::SpeciesIndex(const std::string& id) const {
    if (db_ == nullptr) return -1;
    for (std::size_t i = 0; i < db_->Species().size(); ++i) {
        if (db_->Species()[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

int WildlifeSystem::AliveCount(const UnitSystem& units) const {
    int n = 0;
    for (const Unit& u : units.Units()) n += (u.kind == UnitKind::Wild && u.alive) ? 1 : 0;
    return n;
}

// ---------------------------------------------------------------------------------------------
// Nests
// ---------------------------------------------------------------------------------------------
bool WildlifeSystem::NestSpot(const World& world, int region, const WildSpecies& s, Vector2& out) {
    const Terrain& t = world.GetTerrain();
    const Rectangle b = t.RegionBounds(region);
    const WildlifeRules& rules = db_->Rules();
    const float campClear = s.behavior == WildBehavior::Aggressive ? rules.aggressiveCampDistance : rules.campSafeRadius;
    for (int attempt = 0; attempt < 60; ++attempt) {
        const Vector2 p{Rand(rng_, b.x, b.x + b.width), Rand(rng_, b.y, b.y + b.height)};
        if (t.RegionWeight(p, region) < 0.85f) continue;
        if (t.Free(p) < s.radius * 2.0f + 40.0f || t.Edge(p) < 260.0f) continue;
        if (Distance(p, camp_) < campClear + 120.0f) continue;
        if (world.HasTrainingGround() && Distance(p, training_) < kTrainingClear) continue;
        bool crowded = false;
        for (const Nest& n : nests_) {
            if (!n.retired && Distance(n.center, p) < kNestSpacing) crowded = true;
        }
        if (crowded) continue;
        out = p;
        return true;
    }
    return false;
}

bool WildlifeSystem::MemberSpot(const World& world, const Nest& nest, const WildSpecies& s, Vector2& out) {
    const Terrain& t = world.GetTerrain();
    for (int attempt = 0; attempt < 16; ++attempt) {
        const float a = Rand(rng_, 0.0f, kTau);
        const float r = Rand(rng_, 0.0f, 150.0f);
        const Vector2 p{nest.center.x + std::cos(a) * r, nest.center.y + std::sin(a) * r};
        if (t.Free(p) > s.radius + 12.0f) {
            out = p;
            return true;
        }
    }
    out = nest.center;
    return t.Free(nest.center) > s.radius;
}

void WildlifeSystem::BuildNests(const World& world, const BiomeAssignment& assignment, bool keepExisting) {
    if (!keepExisting) nests_.clear();
    const Terrain& t = world.GetTerrain();
    float meanArea = 0.0f;
    for (int r = 0; r < kRegionCount; ++r) meanArea += t.RegionArea(r) / static_cast<float>(kRegionCount);
    const auto& species = db_->Species();
    for (int r = 0; r < kRegionCount; ++r) {
        const Biome biome = assignment[static_cast<std::size_t>(r)];
        const float scale = meanArea > 0.0f ? Clamp(t.RegionArea(r) / meanArea, 0.6f, 1.4f) : 1.0f;
        for (std::size_t si = 0; si < species.size(); ++si) {
            const WildSpecies& s = species[si];
            if (!s.enabled || s.biome != biome) continue;
            // Nests of this species already living in this region (kept across a shift) count.
            int existing = 0;
            for (const Nest& n : nests_) existing += (!n.retired && n.region == r && n.species == static_cast<int>(si)) ? 1 : 0;
            const int count = std::max(1, static_cast<int>(std::lround(static_cast<float>(s.perRegion) * scale)));
            for (int i = existing; i < count; ++i) {
                Nest n;
                n.species = static_cast<int>(si);
                n.region = r;
                if (!NestSpot(world, r, s, n.center)) continue;
                n.size = s.packMin + static_cast<int>(Roll() * static_cast<float>(s.packMax - s.packMin + 1));
                n.size = std::clamp(n.size, s.packMin, s.packMax);
                nests_.push_back(n);
            }
        }
    }
}

void WildlifeSystem::Reset(const World& world, UnitSystem& units) {
    nests_.clear();
    activeCount_ = 0;
    if (!Enabled()) return;
    units.SetAssistWindow(db_->Rules().assistWindow);
    camp_ = world.SpawnPoint();
    training_ = world.TrainingCenter();
    rng_.seed(world.GetTerrain().Seed() ^ 0x4B1D0u);
    BuildNests(world, world.GetTerrain().Assignment(), false);
    // A new run starts with every nest full (nothing pops in on the first frame).
    for (std::size_t ni = 0; ni < nests_.size(); ++ni) {
        Nest& n = nests_[ni];
        const WildSpecies& s = *Species(n.species);
        for (int i = 0; i < n.size; ++i) {
            Vector2 p;
            if (!MemberSpot(world, n, s, p)) continue;
            const int id = Spawn(n.species, p, units, static_cast<int>(ni));
            if (Unit* u = units.Get(id)) u->fade = 1.0f;
            n.members.push_back(id);
        }
    }
    TraceLog(LOG_INFO, "WILDLIFE: %d nests, %d animals for this layout", static_cast<int>(nests_.size()), AliveCount(units));
}

int WildlifeSystem::Spawn(int species, Vector2 at, UnitSystem& units, int nest) {
    const WildSpecies* s = Species(species);
    if (s == nullptr) return -1;
    Unit u;
    u.kind = UnitKind::Wild;
    u.species = species;
    u.nest = nest;
    u.position = at;
    u.home = nest >= 0 ? nests_[static_cast<std::size_t>(nest)].center : at;
    u.goal = at;
    u.radius = s->radius;
    u.hp = u.maxHp = s->hp;
    u.defense = s->defense;
    u.moveSpeed = s->speed;
    u.territory = s->territory;
    u.region = nest >= 0 ? nests_[static_cast<std::size_t>(nest)].region : 0;
    u.facing = Rand(rng_, -kPi, kPi);
    u.wildState = WildState::Idle;
    u.stateTimer = Rand(rng_, 0.5f, 3.0f);
    u.fade = 0.0f;
    u.voiceTimer = Rand(rng_, 6.0f, 20.0f);
    u.animTime = Rand(rng_, 0.0f, 10.0f);
    return units.AddUnit(u);
}

void WildlifeSystem::OnDeath(const UnitSystem::Death& death, UnitSystem& units) {
    Unit* u = units.Get(death.id);
    if (u == nullptr || u->kind != UnitKind::Wild) return;
    u->respawnTimer = kDyingSeconds;  // slot reserved for a moment (homing shots, pet targets)
    u->wildState = WildState::Idle;
    if (u->nest < 0 || u->nest >= static_cast<int>(nests_.size())) return;
    Nest& n = nests_[static_cast<std::size_t>(u->nest)];
    n.members.erase(std::remove(n.members.begin(), n.members.end(), death.id), n.members.end());
    if (const WildSpecies* s = Species(n.species); s != nullptr && !n.retired) n.respawns.push_back(s->respawn);
}

void WildlifeSystem::OnShiftEnd(const World& world, UnitSystem& units, Vector2 player) {
    if (!Enabled()) return;
    const BiomeAssignment& a = world.GetTerrain().Assignment();
    for (Nest& n : nests_) {
        const WildSpecies* s = Species(n.species);
        if (n.retired || s == nullptr || a[static_cast<std::size_t>(n.region)] == s->biome) continue;
        n.retired = true;
        n.respawns.clear();
        for (int id : n.members) {
            Unit* u = units.Get(id);
            if (u == nullptr || !u->alive) continue;
            if (Fighting(*u)) continue;  // finishes its fight first, then leaves (see Think)
            if (Distance(u->position, player) > kOutOfSight) {
                u->alive = false;        // out of sight: simply gone
                u->slotFree = true;
            } else {
                Leave(*u);
            }
        }
    }
    // Drop retired nests that are empty (keeps indices of the others stable by compacting at once).
    std::vector<int> remap(nests_.size(), -1);
    std::vector<Nest> kept;
    for (std::size_t i = 0; i < nests_.size(); ++i) {
        bool anyone = false;
        for (int id : nests_[i].members) {
            const Unit* u = units.Get(id);
            anyone = anyone || (u != nullptr && u->alive);
        }
        if (nests_[i].retired && !anyone) continue;
        remap[i] = static_cast<int>(kept.size());
        kept.push_back(std::move(nests_[i]));
    }
    nests_ = std::move(kept);
    for (Unit& u : units.MutableUnits()) {
        if (u.kind == UnitKind::Wild && u.nest >= 0) u.nest = u.nest < static_cast<int>(remap.size()) ? remap[static_cast<std::size_t>(u.nest)] : -1;
    }
    // New nests for the biomes that arrived: they fill up out of sight over the next half minute.
    const std::size_t before = nests_.size();
    BuildNests(world, a, true);
    for (std::size_t i = before; i < nests_.size(); ++i) {
        for (int k = 0; k < nests_[i].size; ++k) nests_[i].respawns.push_back(Rand(rng_, 2.0f, 30.0f));
    }
}

void WildlifeSystem::ForgetPlayer(UnitSystem& units) {
    for (Unit& u : units.MutableUnits()) {
        if (u.kind != UnitKind::Wild || !u.alive) continue;
        if (u.threat == 1 || u.wildState == WildState::Flee) {
            u.threat = 0;
            u.windup = 0.0f;
            u.dash = 0.0f;
            if (u.wildState != WildState::Leaving) {
                u.wildState = WildState::Return;
                u.stateTimer = 3.0f;
            }
        }
    }
}

void WildlifeSystem::Leave(Unit& u) {
    u.wildState = WildState::Leaving;
    u.stateTimer = kLeaveSeconds;
    u.threat = 0;
    u.windup = 0.0f;
    u.dash = 0.0f;
}

void WildlifeSystem::Voice(const Unit& u, const WildSpecies& s, const char* name, EffectsSystem& fx, float volume,
                           float minInterval) const {
    fx.SoundPitched(name, u.position, s.pitch, 2, volume, minInterval);
}

// ---------------------------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------------------------
WildlifeSystem::Report WildlifeSystem::Update(float dt, const Context& ctx) {
    Report report;
    activeCount_ = 0;
    if (!Enabled() || ctx.units == nullptr) return report;
    UnitSystem& units = *ctx.units;
    const WildlifeRules& rules = db_->Rules();
    const Vector2 player = ctx.player->Position();

    // Respawns: a missing member comes back once its timer ran out, out of the player's sight.
    for (std::size_t ni = 0; ni < nests_.size(); ++ni) {
        Nest& n = nests_[ni];
        if (n.retired || n.respawns.empty()) continue;
        const WildSpecies* s = Species(n.species);
        for (float& t : n.respawns) t -= dt;
        const float d = Distance(n.center, player);
        if (n.respawns.front() > 0.0f || d < std::max(rules.spawnMinDistance, kOutOfSight)) continue;
        if (static_cast<int>(n.members.size()) >= n.size) {
            n.respawns.erase(n.respawns.begin());
            continue;
        }
        Vector2 p;
        if (!MemberSpot(*ctx.world, n, *s, p)) continue;
        n.respawns.erase(n.respawns.begin());
        n.members.push_back(Spawn(n.species, p, units, static_cast<int>(ni)));
    }

    for (Unit& u : units.MutableUnits()) {
        if (u.kind != UnitKind::Wild || u.slotFree) continue;
        if (!u.alive) {
            u.respawnTimer -= dt;
            if (u.respawnTimer <= 0.0f) u.slotFree = true;
            continue;
        }
        const WildSpecies* s = Species(u.species);
        if (s == nullptr) continue;
        const float d = Distance(u.position, player);
        // Level of detail: full AI near the player, a few thoughts a second farther out, asleep beyond.
        if (d > rules.lazyRange) {
            if (!u.dormant) {
                u.dormant = true;
                u.threat = 0;
                u.windup = u.dash = 0.0f;
                u.velocity = {0.0f, 0.0f};
                if (u.wildState == WildState::Leaving) {
                    u.alive = false;
                    u.slotFree = true;
                }
                u.wildState = WildState::Idle;
                u.hp = u.maxHp;
                u.status.Clear();
            }
            continue;
        }
        if (u.dormant && d > rules.lazyRange - 200.0f) continue;
        u.dormant = false;
        if (d > rules.activeRange && !Fighting(u)) {
            u.lazyAcc += dt;
            if (u.lazyAcc < kLazyStep) continue;
            const float step = u.lazyAcc;
            u.lazyAcc = 0.0f;
            UpdateAnimal(u, *s, step, ctx, report);
            continue;
        }
        ++activeCount_;
        UpdateAnimal(u, *s, dt, ctx, report);
    }
    return report;
}

void WildlifeSystem::UpdateAnimal(Unit& u, const WildSpecies& s, float dt, const Context& ctx, Report& report) {
    EffectsSystem& fx = *ctx.effects;
    u.animTime += dt;
    u.attackCooldown = std::max(0.0f, u.attackCooldown - dt);
    u.stateTimer -= dt;
    if (u.wildState != WildState::Leaving) u.fade = std::min(1.0f, u.fade + dt / kSpawnFade);

    if (u.wildState == WildState::Leaving) {
        // Walks away from the player and fades; a soft puff when it is gone.
        const Vector2 away = Normalize(Sub(u.position, ctx.player->Position()));
        Move(u, s, away, s.speed * 1.3f, dt, ctx, false);
        u.fade = Clamp(u.stateTimer / kLeaveSeconds, 0.0f, 1.0f);
        if (u.stateTimer <= 0.0f) {
            BurstStyle puff;
            puff.colorA = Color{240, 236, 226, 255};
            puff.colorB = Color{206, 214, 220, 255};
            puff.speedMin = 20.0f;
            puff.speedMax = 70.0f;
            puff.life = 0.6f;
            fx.Burst(u.position, 8, puff);
            u.alive = false;
            u.slotFree = true;
        }
        return;
    }

    // Provoked: the AI notices a new hit (pet damage / crowd control or a player swing).
    const float newest = std::max(u.lastPetTouch, u.lastPlayerHit);
    if (newest > u.seenHit) {
        u.seenHit = newest;
        const int attacker = u.lastPlayerHit >= u.lastPetTouch ? 1 : 2;
        const bool canFight = s.attack != WildAttack::None && s.damage > 0.0f;
        Voice(u, s, "wild/hurt", fx, 0.75f, 0.25f);
        if (s.behavior == WildBehavior::Passive) {
            // A shy biter (Wild Fox) snaps back once when cornered, then runs.
            const Vector2 from = attacker == 1 ? ctx.player->Position() : (ctx.pet != nullptr ? ctx.pet->position : u.position);
            if (canFight && Distance(from, u.position) < 150.0f && u.wildState != WildState::Flee && Roll() < 0.5f) {
                StartChase(u, attacker, ctx, false);
                u.stateTimer = 2.5f;
            } else {
                u.wildState = WildState::Flee;
                u.threat = attacker;
                u.stateTimer = 3.0f;
                u.alert = 1.0f;
            }
        } else if (canFight && !(attacker == 1 && ctx.playerProtected)) {
            if (!Fighting(u)) Voice(u, s, "wild/growl", fx, 0.8f, 0.6f);
            StartChase(u, attacker, ctx, true);
        }
    }

    if (!u.status.CanMove()) {
        u.velocity = {0.0f, 0.0f};
        if (!u.status.CanAct()) {
            u.windup = 0.0f;
            u.dash = 0.0f;
        }
        return;
    }

    // Charging: a straight dash that hits once.
    if (u.dash > 0.0f) {
        u.dash -= dt;
        const float speed = s.runSpeed * 2.6f;
        u.velocity = Scale(u.dashDir, speed);
        u.position = Add(u.position, Scale(u.velocity, dt));
        u.facing = std::atan2(u.dashDir.y, u.dashDir.x);
        if (Roll() < dt * 40.0f) {  // dust kicked up behind the charge
            BurstStyle dust;
            dust.colorA = Color{196, 176, 140, 255};
            dust.colorB = Color{232, 220, 196, 255};
            dust.direction = std::atan2(-u.dashDir.y, -u.dashDir.x);
            dust.spread = 1.0f;
            dust.speedMin = 30.0f;
            dust.speedMax = 90.0f;
            dust.sizeMin = 4.0f;
            dust.sizeMax = 8.0f;
            dust.life = 0.5f;
            fx.Burst(Sub(u.position, Scale(u.dashDir, u.radius)), 2, dust);
        }
        if (!u.dashHit) {
            const Vector2 pp = ctx.player->Position();
            if (!ctx.playerDead && Distance(pp, u.position) < u.radius + ctx.player->Radius() + 6.0f) {
                u.dashHit = true;
                HitTarget(u, s, 1, s.damage, ctx, report);
            } else if (ctx.pet != nullptr && !ctx.pet->IsKnockedOut() &&
                       Distance(ctx.pet->position, u.position) < u.radius + ctx.pet->Radius() + 6.0f) {
                u.dashHit = true;
                HitTarget(u, s, 2, s.damage, ctx, report);
            }
        }
        if (ctx.world->GetTerrain().Free(Add(u.position, Scale(u.dashDir, u.radius + 10.0f))) < 0.0f) u.dash = 0.0f;
        if (u.dash <= 0.0f) {
            u.dash = 0.0f;
            u.attackCooldown = s.attackInterval;
            u.wildState = WildState::Chase;
        }
        return;
    }

    Think(u, s, dt, ctx);

    // Wind-up finished: the attack lands (or misses if the target slipped away).
    if (u.wildState == WildState::Attack) {
        u.velocity = Scale(u.velocity, std::exp(-10.0f * dt));
        const bool onPet = u.threat == 2 && ctx.pet != nullptr && !ctx.pet->IsKnockedOut();
        const Vector2 target = onPet ? ctx.pet->position : ctx.player->Position();
        const float targetRadius = onPet ? ctx.pet->Radius() : ctx.player->Radius();
        if (s.attack != WildAttack::Charge || Distance(target, u.position) < 150.0f) {
            const Vector2 to = Sub(target, u.position);
            if (LengthSq(to) > 1.0f) u.facing = std::atan2(to.y, to.x);
        }
        u.windup -= dt;
        if (u.windup <= 0.0f) {
            u.windup = 0.0f;
            const float dist = Distance(target, u.position) - targetRadius - u.radius;
            if (s.attack == WildAttack::Charge && Distance(target, u.position) >= 150.0f) {
                u.dash = Clamp((s.attackRange + 120.0f) / (s.runSpeed * 2.6f), 0.25f, 0.7f);
                u.dashHit = false;
                Voice(u, s, "wild/charge", fx, 0.85f);
                return;
            }
            u.attackAnim = 1.0f;
            Voice(u, s, "wild/bite", fx, 0.8f);
            if (dist <= std::max(s.attackRange, 26.0f) * 1.5f && !(u.threat == 1 && ctx.playerDead)) {
                HitTarget(u, s, onPet ? 2 : 1, s.damage, ctx, report);
            }
            u.attackCooldown = s.attackInterval;
            u.wildState = WildState::Chase;
        }
    }

    // Idle calls now and then (quiet, never spammy).
    u.voiceTimer -= dt;
    if (u.voiceTimer <= 0.0f) {
        u.voiceTimer = Rand(rng_, 10.0f, 26.0f);
        if (Distance(u.position, ctx.player->Position()) < 1300.0f && u.wildState != WildState::Rest) {
            Voice(u, s, "wild/call", fx, 0.35f, 2.0f);
        }
    }
}

void WildlifeSystem::StartChase(Unit& u, int threat, const Context& ctx, bool callPack) {
    if (u.wildState != WildState::Chase && u.wildState != WildState::Attack) u.alert = 1.0f;
    u.threat = threat;
    u.wildState = WildState::Chase;
    u.stateTimer = 8.0f;  // gives up if it cannot reach the target for this long
    u.threatTimer = 0.0f;
    if (!callPack || u.nest < 0 || u.nest >= static_cast<int>(nests_.size())) return;
    for (int id : nests_[static_cast<std::size_t>(u.nest)].members) {
        Unit* mate = ctx.units->Get(id);
        if (mate == nullptr || mate == &u || !mate->alive || mate->wildState == WildState::Leaving) continue;
        if (Fighting(*mate) || Distance(mate->position, u.position) > kPackCall) continue;
        StartChase(*mate, threat, ctx, false);
    }
}

void WildlifeSystem::Think(Unit& u, const WildSpecies& s, float dt, const Context& ctx) {
    const WildlifeRules& rules = db_->Rules();
    const Vector2 player = ctx.player->Position();
    const float dPlayer = Distance(u.position, player);
    const bool petHere = ctx.pet != nullptr && ctx.pet->Valid() && !ctx.pet->IsKnockedOut();
    const float dPet = petHere ? Distance(u.position, ctx.pet->position) : 1e9f;
    const bool playerInCamp = Distance(player, camp_) < rules.campSafeRadius;
    const bool canFight = s.attack != WildAttack::None && s.damage > 0.0f;

    // Retired nest (biome moved away): once the fight is over, the animal leaves.
    if (u.nest >= 0 && u.nest < static_cast<int>(nests_.size()) && nests_[static_cast<std::size_t>(u.nest)].retired && !Fighting(u)) {
        if (dPlayer > kOutOfSight) {
            u.alive = false;
            u.slotFree = true;
        } else {
            Leave(u);
        }
        return;
    }
    if (u.nest < 0 && u.wildState == WildState::Return && Distance(u.position, u.home) < 60.0f) u.wildState = WildState::Idle;

    // --- Calm animals notice the player (and the pet) ---
    if (u.wildState == WildState::Idle || u.wildState == WildState::Wander || u.wildState == WildState::Rest) {
        if (s.behavior == WildBehavior::Passive) {
            const float approach = LengthSq(ctx.player->Velocity()) > 60.0f * 60.0f ? 1.0f : 0.55f;
            int from = 0;
            if (!ctx.playerDead && dPlayer < s.detect * approach) from = 1;
            if (petHere && dPet < s.detect * 0.75f && dPet < dPlayer) from = 2;
            if (from != 0) {
                u.wildState = WildState::Flee;
                u.threat = from;
                u.stateTimer = 2.0f;
                u.alert = 1.0f;
                Voice(u, s, "wild/alert", *ctx.effects, 0.7f, 0.5f);
            }
        } else if (s.behavior == WildBehavior::Aggressive && canFight) {
            const bool seePlayer = !ctx.playerDead && !ctx.playerProtected && !playerInCamp && dPlayer < s.detect;
            const bool seePet = petHere && dPet < s.detect * 0.8f && Distance(ctx.pet->position, camp_) > rules.campSafeRadius;
            if (seePlayer || seePet) {
                Voice(u, s, "wild/growl", *ctx.effects, 0.85f, 0.6f);
                StartChase(u, (seePet && (!seePlayer || dPet < dPlayer)) ? 2 : 1, ctx, true);
            }
        }
    }

    switch (u.wildState) {
        case WildState::Idle:
        case WildState::Rest:
            u.velocity = Scale(u.velocity, std::exp(-8.0f * dt));
            u.position = Add(u.position, Scale(u.velocity, dt));
            if (u.stateTimer <= 0.0f) {
                const float r = Roll();
                if (r < 0.6f) {
                    // Wander to a free spot inside the territory.
                    for (int attempt = 0; attempt < 6; ++attempt) {
                        const float a = Rand(rng_, 0.0f, kTau);
                        const float dist = Rand(rng_, 0.2f, 1.0f) * u.territory;
                        const Vector2 g{u.home.x + std::cos(a) * dist, u.home.y + std::sin(a) * dist};
                        if (ctx.world->GetTerrain().Free(g) > u.radius + 20.0f) {
                            u.goal = g;
                            break;
                        }
                    }
                    u.wildState = WildState::Wander;
                    u.stateTimer = 12.0f;
                } else if (r < 0.85f || s.behavior != WildBehavior::Passive) {
                    u.wildState = WildState::Idle;
                    u.stateTimer = Rand(rng_, 1.5f, 4.5f);
                } else {
                    u.wildState = WildState::Rest;
                    u.stateTimer = Rand(rng_, 5.0f, 10.0f);
                }
            }
            break;
        case WildState::Wander: {
            const Vector2 to = Sub(u.goal, u.position);
            if (LengthSq(to) < 24.0f * 24.0f || u.stateTimer <= 0.0f) {
                u.wildState = WildState::Idle;
                u.stateTimer = Rand(rng_, 1.0f, 4.0f);
                break;
            }
            Move(u, s, Normalize(to), s.speed, dt, ctx, s.behavior == WildBehavior::Aggressive);
            break;
        }
        case WildState::Flee: {
            const Vector2 from = (u.threat == 2 && petHere) ? ctx.pet->position : player;
            const float d = Distance(u.position, from);
            // A sprint first, then a tired trot: a determined hunter (or a pet) can catch up.
            u.tired += dt;
            const float speed = u.tired < 3.5f ? s.runSpeed : std::max(s.speed * 1.3f, s.runSpeed * 0.62f);
            Move(u, s, Normalize(Sub(u.position, from)), speed, dt, ctx, false);
            if (u.stateTimer <= 0.0f && d > s.detect * 1.6f) {
                u.wildState = WildState::Idle;
                u.threat = 0;
                u.stateTimer = Rand(rng_, 1.0f, 3.0f);
            }
            break;
        }
        case WildState::Chase: {
            u.tired = 0.0f;
            const bool onPet = u.threat == 2 && petHere;
            if (u.threat == 2 && !petHere) u.threat = 1;  // the pet went down: back to the player
            const Vector2 target = onPet ? ctx.pet->position : player;
            const float targetRadius = onPet ? ctx.pet->Radius() : ctx.player->Radius();
            const float d = Distance(u.position, target);
            const float gap = d - targetRadius - u.radius;
            // Gives up: the target is gone / protected / in the camp, too far ahead, or the animal
            // strayed past its leash.
            const bool loseTarget = (u.threat == 1 && (ctx.playerDead || ctx.playerProtected)) ||
                                    (s.behavior == WildBehavior::Aggressive && u.threat == 1 && playerInCamp) ||
                                    gap > std::max(s.detect * 2.5f, 600.0f) || Distance(u.position, u.home) > s.leash ||
                                    u.stateTimer <= 0.0f;
            if (loseTarget) {
                u.wildState = s.behavior == WildBehavior::Passive ? WildState::Flee : WildState::Return;
                u.threat = s.behavior == WildBehavior::Passive ? u.threat : 0;
                u.stateTimer = 3.0f;
                break;
            }
            if (gap < 200.0f) u.stateTimer = 8.0f;  // still in touch with the target
            const bool charge = s.attack == WildAttack::Charge;
            const bool inReach = charge ? (d >= 150.0f ? gap <= s.attackRange : gap <= 30.0f) : gap <= std::max(s.attackRange, 26.0f);
            if (inReach && u.attackCooldown <= 0.0f) {
                u.wildState = WildState::Attack;
                u.windup = charge && d >= 150.0f ? 0.6f : 0.35f;
                u.dashDir = Normalize(Sub(target, u.position));
                u.attackAnim = 0.0f;
                break;
            }
            if (gap > 6.0f) Move(u, s, Normalize(Sub(target, u.position)), s.runSpeed, dt, ctx, s.behavior == WildBehavior::Aggressive);
            else u.velocity = Scale(u.velocity, std::exp(-10.0f * dt));
            // A shy biter's brave moment ends quickly.
            if (s.behavior == WildBehavior::Passive && u.attackCooldown > 0.0f) {
                u.wildState = WildState::Flee;
                u.stateTimer = 3.0f;
            }
            break;
        }
        case WildState::Attack:
            if (u.windup <= 0.0f) u.wildState = WildState::Chase;
            if (s.attack == WildAttack::Charge && u.windup > 0.0f) {
                // Locks on while pawing the ground: the telegraph shows where it will run.
                const bool onPet = u.threat == 2 && petHere;
                const Vector2 target = onPet ? ctx.pet->position : player;
                if (u.windup > 0.2f) u.dashDir = Normalize(Sub(target, u.position));
            }
            break;
        case WildState::Return: {
            u.threat = 0;
            u.hp = std::min(u.maxHp, u.hp + u.maxHp * rules.returnHealPerSecond * dt);
            const Vector2 to = Sub(u.home, u.position);
            if (LengthSq(to) < 120.0f * 120.0f) {
                u.wildState = WildState::Idle;
                u.stateTimer = Rand(rng_, 1.0f, 3.0f);
                break;
            }
            Move(u, s, Normalize(to), s.speed * 1.5f, dt, ctx, s.behavior == WildBehavior::Aggressive);
            break;
        }
        case WildState::Leaving: break;
    }
    if (u.wildState != WildState::Flee) u.tired = std::max(0.0f, u.tired - dt * 0.5f);
}

void WildlifeSystem::Move(Unit& u, const WildSpecies& s, Vector2 desired, float speed, float dt, const Context& ctx,
                          bool avoidCamp) {
    (void)s;
    const Terrain& t = ctx.world->GetTerrain();
    const float base = std::atan2(desired.y, desired.x);
    // Steering: try the wanted direction and a fan around it; keep away from water, lava, the border
    // and (aggressive animals) the camp.
    static constexpr float kOffsets[7] = {0.0f, 0.45f, -0.45f, 0.95f, -0.95f, 1.6f, -1.6f};
    float best = -1e9f;
    Vector2 dir = desired;
    for (float off : kOffsets) {
        const Vector2 d = FromAngle(base + off);
        const Vector2 probe = Add(u.position, Scale(d, u.radius + 46.0f));
        const float free = t.Free(probe);
        float score = std::cos(off) * 1.2f + Clamp((free - u.radius) / 60.0f, -3.0f, 0.4f);
        if (avoidCamp && Distance(probe, camp_) < db_->Rules().campSafeRadius) score -= 3.0f;
        if (score > best) {
            best = score;
            dir = d;
        }
    }
    const Vector2 want = Scale(dir, speed * u.status.MoveMultiplier());
    u.velocity = Lerp(u.velocity, want, ExpSmoothing(8.0f, dt));
    u.position = Add(u.position, Scale(u.velocity, dt));
    if (LengthSq(u.velocity) > 25.0f) {
        const float target = std::atan2(u.velocity.y, u.velocity.x);
        u.facing = LerpAngle(u.facing, target, ExpSmoothing(10.0f, dt));
    }
}

void WildlifeSystem::HitTarget(Unit& u, const WildSpecies& s, int threat, float damage, const Context& ctx, Report& report) {
    EffectsSystem& fx = *ctx.effects;
    if (threat == 2 && ctx.pet != nullptr && !ctx.pet->IsKnockedOut()) {
        const float shieldBefore = ctx.pet->status.ShieldAmount();
        const float taken = ctx.pet->TakeDamage(damage);
        const float absorbed = shieldBefore - ctx.pet->status.ShieldAmount();
        const Vector2 p{ctx.pet->position.x, ctx.pet->position.y - 40.0f};
        if (absorbed > 0.5f) fx.Text(p, "-" + std::to_string(static_cast<int>(absorbed + 0.5f)) + " Shield",
                                     StatusColor(StatusType::Shield), 18.0f, 0.8f);
        if (taken > 0.0f) fx.Text(p, "-" + std::to_string(static_cast<int>(taken + 0.5f)), kBiteText, 20.0f, 0.8f);
        report.petDamage += taken;
    } else if (threat == 1 && !ctx.playerDead) {
        const float shieldBefore = ctx.player->Status().ShieldAmount();
        const float taken = ctx.player->TakeDamage(damage, true);
        const float absorbed = shieldBefore - ctx.player->Status().ShieldAmount();
        const Vector2 p{ctx.player->Position().x, ctx.player->Position().y - 44.0f};
        if (absorbed > 0.5f) fx.Text(p, "-" + std::to_string(static_cast<int>(absorbed + 0.5f)) + " Shield",
                                     StatusColor(StatusType::Shield), 18.0f, 0.8f);
        if (taken > 0.0f) fx.Text(p, "-" + std::to_string(static_cast<int>(taken + 0.5f)), kBiteText, 24.0f, 0.9f);
        report.playerDamage += taken;
        report.lastAttacker = u.species;
        if (taken > 0.0f) fx.Shake(0.18f);
    } else {
        return;
    }
    // Small claw / tusk marks where it landed.
    const Vector2 at = threat == 2 && ctx.pet != nullptr ? ctx.pet->position : ctx.player->Position();
    BurstStyle marks;
    marks.colorA = Color{255, 236, 210, 255};
    marks.colorB = Color{220, 90, 80, 255};
    marks.speedMin = 60.0f;
    marks.speedMax = 160.0f;
    marks.sizeMin = 2.0f;
    marks.sizeMax = 4.0f;
    marks.life = 0.35f;
    marks.direction = std::atan2(at.y - u.position.y, at.x - u.position.x);
    marks.spread = 1.2f;
    fx.Burst(at, 7, marks);
    fx.Sound("wild/hit", at, 3, 0.8f, 0.05f);
    (void)s;
}

}  // namespace elymon
