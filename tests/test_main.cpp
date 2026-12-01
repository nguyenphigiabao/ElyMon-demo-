// Unit tests for the window-independent parts of the engine.
// Run with: ctest --preset debug   (or execute elymon_tests directly)

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <random>
#include <string>
#include <vector>

#include "core/Config.h"
#include "core/GameSession.h"
#include "core/GameSettings.h"
#include "core/GameStateManager.h"
#include "core/InputManager.h"
#include "core/MathUtils.h"
#include "core/Paths.h"
#include "core/SaveManager.h"
#include "systems/AudioSystem.h"
#include "systems/CombatSystem.h"
#include "systems/EffectsSystem.h"
#include "systems/UnitSystem.h"
#include "combat/StatusEffects.h"
#include "data/PetDatabase.h"
#include "data/WildlifeDatabase.h"
#include "entities/Pet.h"
#include "world/CollisionSystem.h"
#include "world/SpatialGrid.h"
#include "entities/Player.h"
#include "systems/EquipmentSystem.h"
#include "systems/ResourceSystem.h"
#include "systems/AmbientAudio.h"
#include "systems/SkillAudio.h"
#include "systems/WildlifeAudio.h"
#include "world/World.h"

namespace {

int g_failures = 0;
int g_checks = 0;

void Check(bool condition, const std::string& what) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::printf("  FAIL: %s\n", what.c_str());
    }
}

using namespace elymon;
using namespace elymon::math;

void TestHexColor() {
    std::printf("[HexColor]\n");
    Color c{};
    Check(ParseHexColor("#4B7C35", c) && c.r == 0x4B && c.g == 0x7C && c.b == 0x35 && c.a == 255, "parse #RRGGBB");
    Check(ParseHexColor("#10203040", c) && c.a == 0x40, "parse #RRGGBBAA");
    Check(!ParseHexColor("4B7C35", c), "reject missing #");
    Check(!ParseHexColor("#12345", c), "reject wrong length");
    Check(!ParseHexColor("#GG0000", c), "reject non-hex digits");
}

void TestMoveInput() {
    std::printf("[MoveInput]\n");
    const Vector2 diag = InputManager::NormalizeMoveInput(true, false, false, true);
    Check(std::fabs(Length(diag) - 1.0f) < 1e-5f, "diagonal movement is normalized to length 1");
    const Vector2 up = InputManager::NormalizeMoveInput(true, false, false, false);
    Check(up.x == 0.0f && up.y == -1.0f, "W moves up (-Y)");
    const Vector2 none = InputManager::NormalizeMoveInput(true, true, true, true);
    Check(none.x == 0.0f && none.y == 0.0f, "opposite keys cancel out");
}

void TestStateStack() {
    std::printf("[GameStateManager]\n");
    GameStateManager s;
    Check(s.Current() == GameState::MainMenu, "starts at the main menu");
    s.Reset(GameState::Playing);
    s.Push(GameState::Paused);
    s.Push(GameState::Settings);
    Check(s.Current() == GameState::Settings && s.Contains(GameState::Playing), "overlays stack on gameplay");
    s.Pop();
    s.Pop();
    s.Pop();
    Check(s.Current() == GameState::Playing && s.Depth() == 1, "never pops the last state");
}

void TestSpatialGrid() {
    std::printf("[SpatialGrid]\n");
    SpatialGrid grid;
    grid.Init(1000.0f, 1000.0f, 100.0f);
    grid.Insert(1, {50.0f, 50.0f});
    grid.Insert(2, {950.0f, 950.0f});
    grid.Insert(3, {-20.0f, 2000.0f});  // outside: clamped into an edge cell
    std::vector<int> out;
    grid.Query({0.0f, 0.0f, 120.0f, 120.0f}, out);
    Check(out.size() == 1 && out[0] == 1, "query returns only the nearby id");
    out.clear();
    grid.Query({5000.0f, 5000.0f, 10.0f, 10.0f}, out);
    Check(out.empty(), "query outside the world returns nothing");
}

WorldConfig SmallTestWorld() {
    WorldConfig cfg;  // defaults mirror data/balance.json
    return cfg;
}

void TestWorldGeneration() {
    std::printf("[World]\n");
    const WorldConfig cfg = SmallTestWorld();
    World a;
    World b;
    a.Generate(cfg);
    b.Generate(cfg);

    Check(a.Props().size() == b.Props().size(), "same seed gives the same number of props");
    bool identical = a.Props().size() == b.Props().size();
    for (std::size_t i = 0; identical && i < a.Props().size(); ++i) {
        identical = a.Props()[i].position.x == b.Props()[i].position.x &&
                    a.Props()[i].position.y == b.Props()[i].position.y;
    }
    Check(identical, "same seed gives identical positions");

    const GreenForestConfig& f = cfg.greenForest;
    Check(a.CountOf(PropKind::Tree) >= f.trees.count * 9 / 10, "at least 90% of trees placed");
    Check(a.CountOf(PropKind::Rock) >= f.rocks.count * 9 / 10, "at least 90% of rocks placed");
    Check(a.CountOf(PropKind::Bush) >= f.bushes.count * 9 / 10, "at least 90% of bushes placed");
    std::printf("  trees=%d rocks=%d bushes=%d total=%zu\n", a.CountOf(PropKind::Tree), a.CountOf(PropKind::Rock),
                a.CountOf(PropKind::Bush), a.Props().size());

    // No solid prop overlaps another, every prop is inside the world, spawn is clear.
    std::vector<const WorldProp*> solids;
    bool inside = true;
    bool spawnClear = true;
    for (const WorldProp& p : a.Props()) {
        if (p.position.x < 0.0f || p.position.y < 0.0f || p.position.x > cfg.width || p.position.y > cfg.height) {
            inside = false;
        }
        if (IsSolidPlacement(p.kind)) {
            solids.push_back(&p);
            // Spawn logs are placed inside the clearing on purpose; everything else stays out.
            if (p.kind != PropKind::Log && Distance(p.position, a.SpawnPoint()) < cfg.spawnClearRadius + p.radius - 0.01f) {
                spawnClear = false;
            }
        }
    }
    int overlaps = 0;
    for (std::size_t i = 0; i < solids.size(); ++i) {
        for (std::size_t j = i + 1; j < solids.size(); ++j) {
            const float minDist = solids[i]->radius + solids[j]->radius + cfg.propPadding;
            if (DistanceSq(solids[i]->position, solids[j]->position) < minDist * minDist - 0.01f) ++overlaps;
        }
    }
    Check(inside, "all props are inside the world bounds");
    Check(spawnClear, "the spawn area is free of trees, rocks and bushes");
    int spawnLogs = 0;
    for (const WorldProp& p : a.Props()) {
        if (p.kind == PropKind::Log && Distance(p.position, a.SpawnPoint()) < cfg.spawnClearRadius) ++spawnLogs;
    }
    Check(spawnLogs >= cfg.greenForest.spawnLogs - 1, "logs are waiting near the spawn for bare-hand gathering");
    Check(a.CountOf(PropKind::Log) >= f.logs.count * 9 / 10, "at least 90% of logs placed");
    Check(overlaps == 0, "no tree / rock / bush overlaps another (" + std::to_string(overlaps) + " found)");
}

void TestCollision() {
    std::printf("[Collision]\n");
    const WorldConfig cfg = SmallTestWorld();
    World world;
    world.Generate(cfg);
    CollisionSystem collision;
    const float radius = 34.0f;

    // Push out of a specific tree trunk.
    const WorldProp* tree = nullptr;
    for (const WorldProp& p : world.Props()) {
        if (p.kind == PropKind::Tree) {
            tree = &p;
            break;
        }
    }
    Check(tree != nullptr, "world contains a tree");
    if (tree != nullptr) {
        Vector2 pos{tree->position.x + 3.0f, tree->position.y};
        collision.ResolveCircle(world, pos, radius);
        Check(Distance(pos, tree->position) >= radius + tree->colliderRadius - 0.01f, "player is pushed out of a trunk");
    }

    // Boundary clamp.
    Vector2 edge{-500.0f, cfg.height + 500.0f};
    collision.ResolveCircle(world, edge, radius);
    Check(edge.x >= radius && edge.y <= cfg.height - radius, "player is kept inside the world boundary");

    // Simulated walking: random directions for many frames, never inside a collider.
    std::mt19937 rng(7);
    std::uniform_real_distribution<float> angle(0.0f, kTau);
    Vector2 pos = world.SpawnPoint();
    Vector2 dir = FromAngle(angle(rng));
    float worstPenetration = 0.0f;
    for (int frame = 0; frame < 60 * 120; ++frame) {
        if (frame % 45 == 0) dir = FromAngle(angle(rng));
        pos = Add(pos, Scale(dir, 280.0f / 60.0f));
        collision.ResolveCircle(world, pos, radius);
        std::vector<int> near;
        world.QueryColliders(pos, radius, near);
        for (int id : near) {
            const WorldProp& p = world.Props()[static_cast<std::size_t>(id)];
            const float pen = radius + p.colliderRadius - Distance(pos, p.position);
            worstPenetration = std::max(worstPenetration, pen);
        }
    }
    std::printf("  worst penetration over 2 simulated minutes: %.3f units\n", worstPenetration);
    Check(worstPenetration < 1.0f, "walking never sinks into trees or rocks");
}

void TestConfigValidation() {
    std::printf("[Config]\n");
    GameConfig cfg;
    cfg.player.moveSpeed = -50.0f;
    cfg.world.greenForest.trees.count = -3;
    cfg.world.greenForest.rocks.maxRadius = 1.0f;
    ValidateGameConfig(cfg);
    Check(cfg.player.moveSpeed >= 0.0f, "negative speed is clamped");
    Check(cfg.world.greenForest.trees.count == 0, "negative count is clamped");
    Check(cfg.world.greenForest.rocks.maxRadius >= cfg.world.greenForest.rocks.minRadius, "radius range is ordered");
}


// ---------------------------------------------------------------------------
// Phase 2
// ---------------------------------------------------------------------------
void TestExperience() {
    std::printf("[Experience]\n");
    const ProgressionConfig prog;
    Check(ExpRequiredForLevel(prog, 1) == 100, "Level 1 needs 100 EXP");
    Check(ExpRequiredForLevel(prog, 2) == 283, "Level 2 needs round(100*2^1.5) = 283 EXP");
    Check(ExpRequiredForLevel(prog, 10) == 3162, "Level 10 needs 3162 EXP");

    Player p;
    p.Reset(PlayerConfig{}, prog, {0.0f, 0.0f});
    Check(p.Level() == 1 && p.Experience() == 0 && p.Items().Count(ItemId::Wood) == 0, "starts at Level 1 with empty hands");
    const float hp1 = p.MaxHp();
    Check(p.AddExperience(99) == 0 && p.Level() == 1, "99 EXP is not enough");
    Check(p.AddExperience(1) == 1 && p.Level() == 2 && p.Experience() == 0, "100 EXP reaches Level 2");
    Check(p.MaxHp() > hp1 && p.Defense() > prog.baseDefense && p.AttackBonus() > prog.baseAttack,
          "levelling raises HP, Defense and Attack");
    Check(p.Hp() == p.MaxHp(), "a full-health player stays at full health after levelling");
    const int gained = p.AddExperience(50000000);
    Check(p.Level() == 50 && gained == 48 && p.Experience() == 0 && p.IsMaxLevel(), "levels stop at the cap of 50");
    Check(p.AddExperience(1000) == 0 && p.Level() == 50, "no EXP gain past the cap");
}

void TestEquipment() {
    std::printf("[Equipment]\n");
    EquipmentSystem eq;
    eq.Init(EquipmentConfig::Defaults());
    Check(eq.TierIndexForLevel(1) == 0 && eq.TierIndexForLevel(9) == 0, "Levels 1-9: Wooden");
    Check(eq.TierIndexForLevel(10) == 1 && eq.TierIndexForLevel(19) == 1, "Levels 10-19: Stone");
    Check(eq.TierIndexForLevel(20) == 2 && eq.TierIndexForLevel(29) == 2, "Levels 20-29: Iron");
    Check(eq.TierIndexForLevel(30) == 3 && eq.TierIndexForLevel(49) == 3, "Levels 30-49: Golden");
    Check(eq.TierIndexForLevel(50) == 4, "Level 50: Diamond");

    Check(eq.Owns(ToolKind::Hands) && !eq.HasAnyCraftedTool(), "only bare hands at the start");
    Check(!eq.Select(ToolKind::Axe) && eq.Selected() == ToolKind::Hands, "cannot equip a tool that was not crafted");
    Check(!eq.Owns(ToolKind::Sword), "reaching a level never grants a free tool");

    Inventory inv;
    inv.Set(ItemId::Wood, 29);
    Check(eq.Craft(ToolKind::Axe, inv) == CraftResult::NotEnoughWood && inv.Count(ItemId::Wood) == 29, "29 Wood cannot craft an Axe");
    inv.Set(ItemId::Wood, 30);
    Check(eq.Craft(ToolKind::Axe, inv) == CraftResult::Crafted && inv.Count(ItemId::Wood) == 0, "30 Wood crafts a Wooden Axe");
    Check(eq.Owns(ToolKind::Axe) && eq.Selected() == ToolKind::Axe, "the crafted Axe is equipped");
    inv.Set(ItemId::Wood, 100);
    Check(eq.Craft(ToolKind::Axe, inv) == CraftResult::AlreadyOwned && inv.Count(ItemId::Wood) == 100, "no duplicate crafting");
    Check(eq.Craft(ToolKind::Hands, inv) == CraftResult::NotCraftable, "bare hands are not craftable");
    Check(eq.Craft(ToolKind::Sword, inv) == CraftResult::Crafted && inv.Count(ItemId::Wood) == 80, "Sword costs 20 Wood");
    Check(eq.Craft(ToolKind::Pickaxe, inv) == CraftResult::Crafted && inv.Count(ItemId::Wood) == 55, "Pickaxe costs 25 Wood");

    Check(eq.ToolName(ToolKind::Axe, 25) == "Iron Axe", "Axe becomes an Iron Axe at Level 25");
    Check(static_cast<int>(eq.Stats(ToolKind::Axe, 25).woodGathering) == 8, "Iron Axe gathers 8 Wood");
    Check(static_cast<int>(eq.Stats(ToolKind::Sword, 50).damage) == 100, "Diamond Sword deals 100");
    Check(static_cast<int>(eq.Stats(ToolKind::Pickaxe, 1).stoneGathering) == 2, "Wooden Pickaxe gathers 2 Stone");
    const ToolStats hands = eq.Stats(ToolKind::Hands, 50);
    Check(static_cast<int>(hands.damage) == 5 && static_cast<int>(hands.woodGathering) == 1 &&
              static_cast<int>(hands.stoneGathering) == 0,
          "bare hands: 5 damage, 1 Wood, no Stone");
}

const WorldProp* FindProp(const World& w, PropKind kind) {
    for (const WorldProp& p : w.Props()) {
        if (p.kind == kind) return &p;
    }
    return nullptr;
}

void TestGathering() {
    std::printf("[Gathering]\n");
    World world;
    world.Generate(WorldConfig{});
    ResourcesConfig rc;
    ResourceSystem res;
    res.Init(world, rc);
    const int resourceProps = static_cast<int>(std::count_if(world.Props().begin(), world.Props().end(), IsResourceProp));
    Check(static_cast<int>(res.Nodes().size()) == resourceProps &&
              resourceProps > world.CountOf(PropKind::Tree) + world.CountOf(PropKind::Log) + world.CountOf(PropKind::Rock),
          "every tree, log and rock is a resource node (biome trees / rocks too, R3)");

    EquipmentSystem eq;
    eq.Init(EquipmentConfig::Defaults());
    const ToolStats hands = eq.Stats(ToolKind::Hands, 1);
    const ToolStats pick = eq.Stats(ToolKind::Pickaxe, 1);

    // Rock + bare hands: no stone, durability untouched.
    const WorldProp* rock = FindProp(world, PropKind::Rock);
    const int rockId = static_cast<int>(rock - world.Props().data());
    const int rockNode = res.FindTarget(world, rock->position, 10.0f);
    Check(rockNode >= 0, "a rock can be targeted");
    GatherResult r = res.Gather(world, rockNode, hands, rock->position);
    Check(r.needsBetterTool && r.amount == 0 && res.NodeForProp(rockId)->durability == rc.rock.maxDurability,
          "bare hands cannot mine stone");
    r = res.Gather(world, rockNode, pick, rock->position);
    Check(r.amount == 2 && r.type == ResourceType::Stone && r.experience == 10, "Wooden Pickaxe: +2 Stone, +10 EXP");

    // Log: hit until used up, then it disappears and comes back later.
    const WorldProp* log = FindProp(world, PropKind::Log);
    const int logId = static_cast<int>(log - world.Props().data());
    const int logNode = res.FindTarget(world, log->position, 10.0f);
    int wood = 0;
    int gold = 0;
    for (int i = 0; i < rc.log.maxDurability; ++i) {
        const GatherResult g = res.Gather(world, logNode, hands, log->position);
        wood += g.amount;
        gold += g.gold;
    }
    Check(wood == rc.log.maxDurability && gold == rc.log.goldOnDeplete, "a log gives Wood each hit and Gold when used up");
    Check(!world.Props()[static_cast<std::size_t>(logId)].active && res.NodeForProp(logId)->depleted,
          "a used-up log disappears");
    CollisionSystem col;
    Check(!col.Overlaps(world, log->position, 10.0f), "a used-up log no longer blocks movement");
    Check(res.FindTarget(world, log->position, 10.0f) != logNode, "a used-up log cannot be hit");

    // Standing on the spot delays the respawn.
    res.Update(rc.log.respawnSeconds + 1.0f, world, log->position, 34.0f);
    Check(!world.Props()[static_cast<std::size_t>(logId)].active, "no respawn on top of the player");
    res.Update(1.0f, world, {log->position.x + 2000.0f, log->position.y}, 34.0f);
    Check(world.Props()[static_cast<std::size_t>(logId)].active &&
              res.NodeForProp(logId)->durability == rc.log.maxDurability,
          "the log respawns at full durability once the spot is clear");
}

void TestSessionLoop() {
    std::printf("[Session]\n");
    GameConfig cfg;
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), nullptr, world, nullptr);

    // Stand next to a spawn log, face it and hold the mouse button.
    const WorldProp* log = nullptr;
    for (const WorldProp& p : world.Props()) {
        if (p.kind == PropKind::Log && Distance(p.position, world.SpawnPoint()) < cfg.world.spawnClearRadius) {
            log = &p;
            break;
        }
    }
    Check(log != nullptr, "a spawn log exists");
    if (log == nullptr) return;
    const Vector2 dir = Normalize(Sub(world.SpawnPoint(), log->position));
    session.GetPlayer().SetPosition(Add(log->position, Scale(dir, log->colliderRadius + session.GetPlayer().Radius() + 4.0f)));

    GameSession::FrameInput in;
    in.aimWorld = log->position;
    in.useHeld = true;
    for (int frame = 0; frame < 60 * 4; ++frame) session.Update(1.0f / 60.0f, in, world);

    const Inventory& items = session.GetPlayer().Items();
    Check(items.Count(ItemId::Wood) == cfg.resources.log.maxDurability, "punching a log for 4 s collects all of its Wood (" +
                                                             std::to_string(items.Count(ItemId::Wood)) + ")");
    Check(items.gold == cfg.resources.log.goldOnDeplete, "using up the log pays Gold");
    Check(session.GetPlayer().Experience() == items.Count(ItemId::Wood) * 3, "Wood gives 3 EXP each");
    Check(!log->active, "the log is gone after it was used up");

    // Crafting through the session.
    session.GetPlayer().Items().Set(ItemId::Wood, 30);
    Check(session.Craft(ToolKind::Axe) == CraftResult::Crafted && session.Equipment().Selected() == ToolKind::Axe,
          "crafting from the session equips the new Axe");
    in.useHeld = false;
    in.selectItem = static_cast<int>(HeldItem::Pickaxe);
    session.Update(1.0f / 60.0f, in, world);
    Check(session.Equipment().Selected() == ToolKind::Axe && !session.Notifications().Items().empty(),
          "selecting an uncrafted Pickaxe keeps the Axe and shows a hint");

    session.StartNewRun(world);
    Check(log->active && session.GetPlayer().Items().Count(ItemId::Wood) == 0 && !session.Equipment().HasAnyCraftedTool(),
          "a new run restores the forest and starts with bare hands");
}

void TestEquipmentConfigValidation() {
    std::printf("[EquipmentConfig]\n");
    EquipmentConfig cfg = EquipmentConfig::Defaults();
    cfg.tiers[2].minLevel = 5;  // lower than the previous tier
    cfg.tools[0].swingsPerSecond = -3.0f;
    cfg.tools[1].woodGathering[0] = -4.0f;
    ValidateEquipmentConfig(cfg);
    Check(cfg.tiers[2].minLevel >= cfg.tiers[1].minLevel, "tier thresholds never go down");
    Check(cfg.tools[0].swingsPerSecond > 0.0f, "swing rate stays positive");
    Check(cfg.tools[1].woodGathering[0] >= 0.0f, "gathering is never negative");
}

// ---------------------------------------------------------------------------
// Phase 2.1 / Phase 3
// ---------------------------------------------------------------------------

constexpr float kStep = 1.0f / 60.0f;

void Run(GameSession& session, World& world, GameSession::FrameInput in, float seconds) {
    in.usePressed = false;
    in.commandPressed = false;
    in.recallPressed = false;
    in.selectItem = -1;
    in.skillPressed = {};
    in.skillReleased = {};
    for (float t = 0.0f; t < seconds; t += kStep) session.Update(kStep, in, world);
}

void Tap(GameSession& session, World& world, GameSession::FrameInput in) { session.Update(kStep, in, world); }

const Unit* FindUnit(const GameSession& session, UnitKind kind) {
    for (const Unit& u : session.Units().Units()) {
        if (u.kind == kind && u.alive) return &u;
    }
    return nullptr;
}

void TestDataFiles(PetDatabase& db) {
    std::printf("[Data files]\n");
    GameConfig cfg;
    Check(LoadGameConfig(Paths::Data("balance.json"), cfg), "balance.json loads");
    Check(std::fabs(cfg.items.appleDropChance - 0.2f) < 1e-4f && cfg.items.appleHeal == 15 && cfg.items.appleMaxStack == 999,
          "Apple: 20% drop, heals 15, stacks to 999");
    Check(std::fabs(cfg.items.appleCooldown - 1.0f) < 1e-4f && std::fabs(cfg.items.feederCooldown - 1.5f) < 1e-4f,
          "Apple 1 s / Feeder 1.5 s cooldowns");
    Check(cfg.items.feedHeal == 15 && cfg.items.feedExp == 40, "feeding gives +15 HP and +40 EXP (owner: faster pacing)");
    const std::vector<int> expected{1, 3, 5, 7, 10, 12, 15, 17, 20, 22, 25, 27, 30, 33, 36, 40, 45, 50};
    Check(cfg.pets.skillPointLevels == expected, "18 Skill Point levels from Design Update 1");
    Check(cfg.pets.MaxRank(static_cast<int>(SkillSlot::Q)) == 5 && cfg.pets.MaxRank(static_cast<int>(SkillSlot::R)) == 3, "max ranks Q 5 / R 3");
    Check(cfg.pets.maxLevel == 50 && cfg.pets.mythicalLevel == 40 && std::fabs(cfg.pets.respawnSeconds - 75.0f) < 1e-4f,
          "pet level cap 50, Mythical at 40, 75 s knock-out");
    EquipmentConfig eq = EquipmentConfig::Defaults();
    Check(LoadEquipmentConfig(Paths::Data("equipment.json"), eq), "equipment.json loads");

    Check(db.Load(Paths::Data("pets.json"), Paths::Data("skills.json")), "pets.json + skills.json load");
    Check(db.Errors().empty(), "pet data has no errors" + (db.Errors().empty() ? std::string() : ": " + db.Errors()[0]));
    Check(db.Starters().size() == 6, "six starter pets");
    const char* ids[6] = {"red_fox", "snowy_owl", "otter", "pangolin", "cheetah", "cobra"};
    const Element elements[6] = {Element::Fire, Element::Ice, Element::Water, Element::Earth, Element::Lightning, Element::Poison};
    for (int i = 0; i < 6; ++i) {
        const PetData* p = db.Pet(ids[i]);
        Check(p != nullptr && p->element == elements[i], std::string(ids[i]) + " exists with the right element");
        if (p == nullptr) continue;
        const bool hasUltimate = true; // All six starters now have approved Base ultimates.
        Check(db.Skill(p->basicAttack) && db.Skill(p->passive) && db.Skill(p->skills[0]) && db.Skill(p->skills[1]) &&
                  db.Skill(p->skills[2]) && (hasUltimate ? db.Skill(p->skills[3]) != nullptr : p->skills[3].empty()),
              std::string(ids[i]) + ": basic, passive, Q, E, F exist" + (hasUltimate ? " and R" : ", R not yet"));
    }
    if (const SkillData* fireball = db.Skill("fireball")) {
        Check(fireball->RankCount() == 5 && fireball->Get("damage", 0) == 30.0f && fireball->Get("damage", 4) == 70.0f,
              "Fireball damage 30 -> 70 over five ranks");
        Check(fireball->Get("cooldown", 0) == 6.0f && fireball->Get("cooldown", 4) == 4.0f, "Fireball cooldown 6 s -> 4 s");
    } else {
        Check(false, "fireball exists");
    }
}

void TestPetProgression(const PetDatabase& db) {
    std::printf("[Pet stats and Skill Points]\n");
    const PetData* fox = db.Pet("red_fox");
    if (fox == nullptr) return Check(false, "red fox data");
    PetRulesConfig rules;
    Pet pet;
    pet.Init(fox, rules, 1);
    Check(std::fabs(pet.MaxHp() - fox->base.hp) < 0.01f && pet.Hp() == pet.MaxHp(), "Level 1 uses the base stats");
    Check(pet.ExperienceToNextLevel() == 100, "Level 1 -> 2 needs 100 EXP");
    pet.SetLevel(40);
    Check(std::fabs(pet.MaxHp() - fox->mythical.hp) < 0.01f && std::fabs(pet.Attack() - fox->mythical.atk) < 0.01f,
          "Level 40 reaches the Mythical stats");
    pet.SetLevel(50);
    Check(std::fabs(pet.MaxHp() - fox->mythical.hp * 1.25f) < 0.05f, "Level 50 adds +25% HP");
    Check(std::fabs(pet.MoveSpeed() - fox->mythical.moveSpeed) < 0.01f, "move speed stops growing after 40");

    pet.Init(fox, rules, 1);
    Check(pet.SkillPointsEarned() == 1 && pet.AvailableSkillPoints() == 1, "1 Skill Point at Level 1");
    Check(pet.SkillRank(SkillSlot::Q) == 0, "no automatic allocation");
    Check(pet.CanUpgrade(SkillSlot::E) == UpgradeBlock::LevelTooLow, "E needs Level 5");
    Check(pet.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, "Inferno (R) needs Level 10");
    Check(pet.Upgrade(SkillSlot::Q) && pet.SkillRank(SkillSlot::Q) == 1 && pet.AvailableSkillPoints() == 0, "Q learned");
    Check(pet.CanUpgrade(SkillSlot::Q) != UpgradeBlock::None && pet.CanUpgrade(SkillSlot::E) != UpgradeBlock::None,
          "nothing else can be ranked at Level 1");
    pet.SetLevel(5);
    Check(pet.SkillPointsEarned() == 3 && pet.AvailableSkillPoints() == 2, "Levels 1, 3, 5 give 3 points");
    Check(pet.CanUpgrade(SkillSlot::Q) == UpgradeBlock::LevelTooLow && pet.NextRankLevel(SkillSlot::Q) == 10,
          "Q rank 2 needs Level 10");
    Check(pet.CanUpgrade(SkillSlot::F) == UpgradeBlock::LevelTooLow, "F needs Level 10");
    Check(pet.Upgrade(SkillSlot::E), "E learned at Level 5");
    pet.StartCooldown(SkillSlot::Q, 5.0f);
    pet.SetLevel(10);
    Check(pet.Upgrade(SkillSlot::Q) && pet.SkillRank(SkillSlot::Q) == 2, "Q rank 2 at Level 10");
    Check(std::fabs(pet.CooldownRemaining(SkillSlot::Q) - 5.0f) < 1e-4f, "ranking up never resets a cooldown");
    pet.SetLevel(50);
    while (pet.Upgrade(SkillSlot::Q) || pet.Upgrade(SkillSlot::E) || pet.Upgrade(SkillSlot::F)) {
    }
    Check(pet.SkillRank(SkillSlot::Q) == 5 && pet.SkillRank(SkillSlot::E) == 5 && pet.SkillRank(SkillSlot::F) == 5,
          "Level 50 can max Q, E and F");
    Check(pet.SkillPointsEarned() == 18 && pet.AvailableSkillPoints() == 3, "18 points total, 3 kept for R");
    Check(pet.CanUpgrade(SkillSlot::Q) == UpgradeBlock::MaxRank, "rank 5 is the cap");

    // Ultimate (owner decision, Phase 3.5H-D): ranks at Lv 10 / 25 / 40, no Mythical evolution needed.
    PetData withUlt = *fox;
    withUlt.skills[3] = "fireball";  // any real skill id stands in for an Ultimate here
    Check(rules.rankLevels[3] == std::vector<int>({10, 25, 40}), "R ranks unlock at Levels 10, 25 and 40");
    Pet ult;
    ult.Init(&withUlt, rules, 9);
    Check(ult.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, "R needs Level 10");
    ult.SetLevel(10);
    Check(ult.Stage() != EvolutionStage::Mythical && ult.CanUpgrade(SkillSlot::R) == UpgradeBlock::None,
          "Base form learns R at Level 10 (no Mythical needed)");
    Check(ult.Upgrade(SkillSlot::R) && ult.SkillRank(SkillSlot::R) == 1, "R rank 1 learned");
    ult.SetLevel(24);
    Check(ult.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow && ult.NextRankLevel(SkillSlot::R) == 25,
          "R rank 2 needs Level 25");
    ult.SetLevel(40);
    Check(ult.Upgrade(SkillSlot::R) && ult.Upgrade(SkillSlot::R) && ult.SkillRank(SkillSlot::R) == 3,
          "R rank 3 at Level 40 without evolving");
    Check(ult.CanUpgrade(SkillSlot::R) == UpgradeBlock::MaxRank, "R caps at rank 3");
}

void TestStatusEffects() {
    std::printf("[Status effects]\n");
    StatusEffects s;
    s.Apply(StatusType::Freeze, 5.0f, 1.0f);
    Check(s.Find(StatusType::Freeze) && s.Find(StatusType::Freeze)->remaining <= 3.0f + 1e-4f, "Freeze lasts at most 3 s");
    Check(!s.CanMove() && !s.CanAct(), "frozen units cannot move or act");
    StatusEffects boss;
    boss.Apply(StatusType::Shock, 2.0f, 1.0f, 0.0f, 1, true);
    Check(boss.Find(StatusType::Shock) && std::fabs(boss.Find(StatusType::Shock)->remaining - 0.6f) < 1e-3f,
          "bosses take 70% shorter hard CC");
    StatusEffects slow;
    slow.Apply(StatusType::Chill, 30.0f, 0.95f);
    Check(std::fabs(slow.MoveMultiplier() - 0.2f) < 1e-3f, "slows are capped at 80%");
    Check(slow.Find(StatusType::Chill)->remaining <= 10.0f + 1e-4f, "no status lasts more than 10 s");
    StatusEffects poison;
    for (int i = 0; i < 5; ++i) poison.Apply(StatusType::Poison, 4.0f, 2.0f, 0.0f, 3);
    Check(poison.Find(StatusType::Poison)->stacks == 3, "Poison stacks up to its limit");
    const StatusTick a = poison.Update(0.25f);
    const StatusTick b = poison.Update(0.25f);
    Check(!a.ready && b.ready && b.damage > 0.0f, "damage over time ticks every 0.5 s");
    StatusEffects shield;
    shield.Apply(StatusType::Shield, 4.0f, 30.0f);
    Check(std::fabs(shield.AbsorbDamage(50.0f) - 20.0f) < 1e-3f && !shield.Has(StatusType::Shield),
          "a shield absorbs damage and breaks");

    // Petrify (Phase 3.5H-D): its own hard CC, not a re-skinned Shock.
    StatusEffects stone;
    stone.Apply(StatusType::Petrify, 5.0f, 1.0f);
    Check(stone.Has(StatusType::Petrify) && !stone.Has(StatusType::Shock), "Petrify is its own status");
    Check(stone.Find(StatusType::Petrify)->remaining <= 3.0f + 1e-4f, "Petrify lasts at most 3 s on normal targets");
    Check(!stone.CanMove() && !stone.CanAct() && !stone.CanCast(), "petrified units cannot move, act or cast");
    Check(IsHardCrowdControl(StatusType::Petrify) && IsDebuff(StatusType::Petrify), "Petrify counts as hard CC");
    StatusEffects stoneBoss;
    stoneBoss.Apply(StatusType::Petrify, 2.0f, 1.0f, 0.0f, 1, true);
    Check(std::fabs(stoneBoss.Find(StatusType::Petrify)->remaining - 0.6f) < 1e-3f, "bosses are petrified 70% shorter");
    stone.Update(3.1f);
    Check(!stone.Has(StatusType::Petrify) && stone.CanMove(), "Petrify wears off");
}

void TestItemsAndPet(const PetDatabase& db) {
    std::printf("[Apple, Apple Crossbow and pet commands]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox", "Tester");
    Check(session.HasPet() && session.ActivePet().Level() == 1, "the chosen starter joins at Level 1");
    Check(session.GetPlayer().Name() == "Tester", "the typed name is used");
    Check(session.Equipment().OwnsItem(HeldItem::Feeder) && session.GetPlayer().Items().Count(ItemId::Apple) == 0,
          "free Apple Crossbow, no Apples at the start");
    Check(FindUnit(session, UnitKind::TrainingDummy) && FindUnit(session, UnitKind::MovingTarget) &&
              FindUnit(session, UnitKind::SparringDummy),
          "the Training Ground has every kind of target");

    GameSession::FrameInput in;
    in.aimWorld = Add(session.GetPlayer().Position(), {100.0f, 0.0f});
    Run(session, world, in, 0.5f);

    // Apple
    Inventory& items = session.GetPlayer().Items();
    items.Set(ItemId::Apple, 3);
    in.selectItem = static_cast<int>(HeldItem::Apple);
    Tap(session, world, in);
    in.selectItem = -1;
    Check(session.Equipment().SelectedItem() == HeldItem::Apple, "key 5 selects the Apple");
    in.usePressed = true;
    Tap(session, world, in);
    Check(items.Count(ItemId::Apple) == 3, "no Apple is eaten at full health");
    session.GetPlayer().TakeDamage(40.0f);
    const float hpBefore = session.GetPlayer().Hp();
    Run(session, world, in, 1.1f);
    Tap(session, world, in);
    Check(items.Count(ItemId::Apple) == 2 && std::fabs(session.GetPlayer().Hp() - std::min(session.GetPlayer().MaxHp(), hpBefore + 15.0f)) < 1.0f,
          "eating an Apple heals 15 HP");
    Tap(session, world, in);
    Check(items.Count(ItemId::Apple) == 2, "the Apple has a 1 s cooldown");
    in.usePressed = false;

    // Feeder
    in.selectItem = static_cast<int>(HeldItem::Feeder);
    Tap(session, world, in);
    in.selectItem = -1;
    Pet& pet = session.ActivePet();
    Check(pet.Hp() == pet.MaxHp(), "the pet is at full health");
    in.usePressed = true;
    Tap(session, world, in);
    in.usePressed = false;
    Check(items.Count(ItemId::Apple) == 1 && !session.Combat().Projectiles().empty(), "the Feeder shoots an Apple");
    Run(session, world, in, 1.0f);
    Check(pet.Experience() == 40, "feeding gives 40 EXP even at full health");
    pet.KnockOut(75.0f);
    Run(session, world, in, 1.6f);
    in.usePressed = true;
    Tap(session, world, in);
    in.usePressed = false;
    Check(items.Count(ItemId::Apple) == 1, "no Apple is used without a pet to feed");
    pet.Revive();
    session.GetPlayer().Items().Set(ItemId::Apple, 0);

    // Commands: attack a dummy, recall, move.
    const Unit* dummy = FindUnit(session, UnitKind::TrainingDummy);
    session.GetPlayer().SetPosition(Add(dummy->position, {-260.0f, 0.0f}));
    pet.position = Add(dummy->position, {-200.0f, 40.0f});
    Run(session, world, in, 0.2f);
    in.aimWorld = dummy->position;
    in.commandPressed = true;
    Tap(session, world, in);
    in.commandPressed = false;
    Check(pet.state == PetState::AttackTarget && pet.targetUnit == dummy->id, "right-click on a target attacks it");
    const float dummyHp = dummy->hp;
    Run(session, world, in, 3.0f);
    Check(dummy->hp < dummyHp || dummy->lastDps > 0.0f, "basic attacks hurt the target");
    in.recallPressed = true;
    Tap(session, world, in);
    in.recallPressed = false;
    Check(pet.targetUnit < 0 && (pet.state == PetState::Return || pet.state == PetState::Follow), "Space recalls the pet");
    const Vector2 spot = Add(session.GetPlayer().Position(), {0.0f, 220.0f});
    in.aimWorld = spot;
    in.commandPressed = true;
    Tap(session, world, in);
    in.commandPressed = false;
    Check(pet.state == PetState::MoveToPosition, "right-click on the ground moves the pet");
    Run(session, world, in, 2.5f);
    Check(Distance(pet.position, spot) < 60.0f, "the pet reaches the spot and holds there");

    // Skills: E not learned, Ctrl+Q learns Q, indicator then release casts.
    in.aimWorld = dummy->position;
    in.skillPressed[1] = true;
    Tap(session, world, in);
    in.skillPressed[1] = false;
    Check(!session.IsAiming() && pet.CooldownRemaining(SkillSlot::E) == 0.0f, "an unlearned skill does not cast");
    in.ctrlDown = true;
    in.skillPressed[0] = true;
    Tap(session, world, in);
    in.ctrlDown = false;
    Check(pet.SkillRank(SkillSlot::Q) == 1 && !session.IsAiming(), "Ctrl+Q spends the Skill Point");
    Tap(session, world, in);  // Q is still held from the Ctrl press: no aiming starts
    in.skillPressed[0] = false;
    pet.position = Add(dummy->position, {-220.0f, 0.0f});
    in.castMode = CastMode::Indicator;
    in.skillPressed[0] = true;
    Tap(session, world, in);
    in.skillPressed[0] = false;
    Check(session.IsAiming() && session.AimingSlot() == 0, "Q shows the indicator while held");
    in.skillReleased[0] = true;
    Tap(session, world, in);
    in.skillReleased[0] = false;
    Check(!session.IsAiming(), "releasing Q ends the indicator");
    Run(session, world, in, 0.4f);
    Check(pet.CooldownRemaining(SkillSlot::Q) > 0.0f, "Fireball was cast and went on cooldown");

    // Apple drop: chop a standing tree with an Axe.
    session.GetPlayer().Items().Set(ItemId::Wood, 30);
    session.Craft(ToolKind::Axe);
    const WorldProp* tree = nullptr;
    for (const WorldProp& p : world.Props()) {
        if (p.kind == PropKind::Tree && Distance(p.position, world.SpawnPoint()) < 1500.0f) {
            tree = &p;
            break;
        }
    }
    if (tree != nullptr) {
        const Vector2 dir = Normalize(Sub(world.SpawnPoint(), tree->position));
        session.GetPlayer().SetPosition(
            Add(tree->position, Scale(dir, tree->colliderRadius + session.GetPlayer().Radius() + 4.0f)));
        GameSession::FrameInput chop;
        chop.aimWorld = tree->position;
        chop.useHeld = true;
        const int woodBefore = session.GetPlayer().Items().Count(ItemId::Wood);
        Run(session, world, chop, 25.0f);
        const int hits = (session.GetPlayer().Items().Count(ItemId::Wood) - woodBefore);
        Check(session.GetPlayer().Items().Count(ItemId::Apple) > 0 && session.GetPlayer().Items().Count(ItemId::Apple) < hits,
              "trees sometimes drop Apples (" + std::to_string(session.GetPlayer().Items().Count(ItemId::Apple)) + ")");
    } else {
        Check(false, "a tree near the spawn");
    }
}

void TestEverySkillCasts(const PetDatabase& db) {
    std::printf("[Every starter skill casts]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    for (const PetData* data : db.Starters()) {
        session.StartNewRun(world, data->id);
        session.DevAddPetLevels(9);
        Pet& pet = session.ActivePet();
        Check(pet.Level() == 10 && pet.AvailableSkillPoints() == 5, data->name + " Level 10 has 5 Skill Points");
        pet.Upgrade(SkillSlot::Q);
        pet.Upgrade(SkillSlot::E);
        pet.Upgrade(SkillSlot::F);
        const Unit* dummy = FindUnit(session, UnitKind::TrainingDummy);
        session.GetPlayer().SetPosition(Add(dummy->position, {-160.0f, 30.0f}));
        pet.position = Add(dummy->position, {-130.0f, 0.0f});
        GameSession::FrameInput in;
        in.castMode = CastMode::Instant;
        in.aimWorld = dummy->position;
        Run(session, world, in, 0.1f);
        for (int s = 0; s < 3; ++s) {
            in.skillPressed[static_cast<std::size_t>(s)] = true;
            Tap(session, world, in);
            in.skillPressed[static_cast<std::size_t>(s)] = false;
            Run(session, world, in, 0.6f);
            Check(pet.CooldownRemaining(static_cast<SkillSlot>(s)) > 0.0f,
                  data->name + " casts " + db.Skill(data->skills[static_cast<std::size_t>(s)])->name);
            pet.position = Add(dummy->position, {-130.0f, 0.0f});
        }
        Run(session, world, in, 2.0f);
        float damage = 0.0f;
        for (const Unit& u : session.Units().Units()) damage += u.maxHp - u.hp;
        bool anyDefeated = false;
        for (const Unit& u : session.Units().Units()) anyDefeated = anyDefeated || !u.alive;
        Check(damage > 0.0f || anyDefeated, data->name + "'s kit damages the training targets");
    }
}

void TestUltimateCharge(const PetDatabase& db) {
    std::printf("[Ultimate charge (Red Fox Inferno)]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox");
    session.DevAddPetLevels(9);  // Level 10
    Pet& pet = session.ActivePet();
    Check(pet.Upgrade(SkillSlot::R) && pet.SkillRank(SkillSlot::R) == 1, "Base-form Red Fox learns Inferno at Level 10");
    pet.Upgrade(SkillSlot::Q);
    const Unit* dummy = FindUnit(session, UnitKind::TrainingDummy);
    const int dummyId = dummy->id;
    auto hpOf = [&]() {
        for (const Unit& u : session.Units().Units()) {
            if (u.id == dummyId) return u.hp;
        }
        return 0.0f;
    };
    auto place = [&]() {
        session.GetPlayer().SetPosition(Add(dummy->position, {-170.0f, 40.0f}));
        pet.position = Add(dummy->position, {-120.0f, 0.0f});
    };
    GameSession::FrameInput in;
    in.castMode = CastMode::Instant;
    in.aimWorld = dummy->position;
    place();
    Run(session, world, in, 0.05f);
    place();
    const float hp0 = hpOf();

    // Charge, then fire.
    in.skillPressed[3] = true;
    Tap(session, world, in);
    in.skillPressed[3] = false;
    Check(pet.Charging() && pet.CooldownRemaining(SkillSlot::R) > 40.0f, "R starts a charge and its cooldown at once");
    in.skillPressed[0] = true;
    Tap(session, world, in);
    in.skillPressed[0] = false;
    Check(pet.CooldownRemaining(SkillSlot::Q) <= 0.0f, "other skills are refused while charging");
    Run(session, world, in, 0.2f);
    Check(pet.Charging() && std::fabs(hpOf() - hp0) < 0.01f, "no damage before the charge completes (0.35 s)");
    Run(session, world, in, 0.25f);
    Check(!pet.Charging(), "Inferno launches after the charge");
    Run(session, world, in, 0.3f);
    Check(hpOf() < hp0, "Inferno projectile impacts after flight and damages the target");
    bool burning = false;
    for (const Unit& u : session.Units().Units()) {
        if (u.id == dummyId) burning = u.status.Has(StatusType::Inferno);
    }
    bool ring = false;
    for (const GroundZone& z : session.Combat().Zones()) ring = ring || z.visual == 4;
    Check(burning && ring, "targets get Inferno and the ground keeps burning");

    // Hard CC cancels: no effect, 2 s cooldown.
    Run(session, world, in, 7.5f);
    pet.StartCooldown(SkillSlot::R, 0.0f);
    place();
    const float hp1 = hpOf();
    in.skillPressed[3] = true;
    Tap(session, world, in);
    in.skillPressed[3] = false;
    pet.status.Apply(StatusType::Freeze, 1.0f, 1.0f);
    Run(session, world, in, 0.05f);
    Check(!pet.Charging() && pet.CooldownRemaining(SkillSlot::R) <= kChargeCancelCooldown + 1e-3f &&
              pet.CooldownRemaining(SkillSlot::R) > 1.5f,
          "Freeze cancels the charge with a 2 s cooldown");
    Run(session, world, in, 0.5f);
    Check(hpOf() >= hp1 - 40.0f, "a cancelled Inferno does not erupt");  // only the old burning ground may tick

    // Knock-out cancels with no cooldown.
    pet.status.Clear();
    Run(session, world, in, 1.0f);
    pet.StartCooldown(SkillSlot::R, 0.0f);
    place();
    in.skillPressed[3] = true;
    Tap(session, world, in);
    in.skillPressed[3] = false;
    pet.KnockOut(5.0f);
    Run(session, world, in, 0.05f);
    Check(!pet.Charging() && pet.CooldownRemaining(SkillSlot::R) <= 0.0f, "a knock-out cancels the charge, cooldown reset");
}

void TestCobraUltimate(const PetDatabase& db) {
    std::printf("[Cobra Ultimate (Petrifying Venom) and Petrify]\n");
    const SkillData* ult = db.Skill("petrifying_venom");
    Check(ult != nullptr && ult->slot == "R" && ult->behavior == SkillBehavior::Cone && ult->RankCount() == 3,
          "Petrifying Venom is a 3-rank cone Ultimate");
    if (ult == nullptr) return;
    Check(std::fabs(ult->Get("chargeTime", 0) - 0.35f) < 1e-4f && std::fabs(ult->Get("petrifyDuration", 0) - 1.2f) < 1e-4f &&
              std::fabs(ult->Get("petrifyDuration", 2) - 1.6f) < 1e-4f,
          "0.35 s charge, Petrify 1.2 s -> 1.6 s");
    Check(SkillSystem::HasOwnEffects(*ult), "Cobra skills use their own VFX/SFX presets");
    // Base / Basic / Q / E / F data untouched by D4 (visual-only round for them).
    const SkillData* orb = db.Skill("poison_orb");
    Check(orb != nullptr && orb->Get("damage", 0) == 26.0f && orb->Get("explodeRadius", 4) == 90.0f && orb->Get("cooldown", 4) == 4.0f,
          "Poison Orb numbers unchanged");

    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "cobra");
    Pet& pet = session.ActivePet();
    Check(pet.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, "Cobra R is locked before Level 10");
    session.DevAddPetLevels(9);  // Level 10, Base form (no Mythical evolution)
    Check(pet.Stage() != EvolutionStage::Mythical && pet.Upgrade(SkillSlot::R) && pet.SkillRank(SkillSlot::R) == 1,
          "Base-form Cobra learns Petrifying Venom at Level 10");

    const Unit* dummy = FindUnit(session, UnitKind::TrainingDummy);
    const int dummyId = dummy->id;
    auto unit = [&]() -> const Unit& {
        for (const Unit& u : session.Units().Units()) {
            if (u.id == dummyId) return u;
        }
        return *dummy;
    };
    auto place = [&]() {
        session.GetPlayer().SetPosition(Add(unit().position, {-200.0f, 60.0f}));
        pet.position = Add(unit().position, {-160.0f, 0.0f});
    };
    GameSession::FrameInput in;
    in.castMode = CastMode::Instant;
    in.aimWorld = unit().position;
    place();
    Run(session, world, in, 0.05f);
    place();
    const float hp0 = unit().hp;

    in.aimWorld = unit().position;
    in.skillPressed[3] = true;
    Tap(session, world, in);
    in.skillPressed[3] = false;
    Check(pet.Charging(), "R starts the 0.35 s charge");
    Run(session, world, in, 0.2f);
    Check(pet.Charging() && std::fabs(unit().hp - hp0) < 0.01f && !unit().status.Has(StatusType::Petrify),
          "no damage or Petrify before the charge completes");
    Run(session, world, in, 0.2f);
    Check(!pet.Charging() && unit().hp < hp0, "the venom fan hits the target in front");
    const StatusEffect* stone = unit().status.Find(StatusType::Petrify);
    Check(stone != nullptr && stone->duration <= 1.2f + 1e-3f && stone->duration > 1.1f, "the target is petrified for 1.2 s (rank 1)");
    Check(unit().status.Has(StatusType::Poison), "the target is poisoned");
    Check(!unit().status.CanMove() && !unit().status.CanAct(), "a petrified target cannot move or act");
    Run(session, world, in, 1.4f);
    Check(!unit().status.Has(StatusType::Petrify) && !unit().wasPetrified, "Petrify wears off (stone breaks)");

    // Aimed away from the target: the cone misses it.
    pet.StartCooldown(SkillSlot::R, 0.0f);
    place();
    Run(session, world, in, 4.5f);  // poison runs out
    place();
    const float hp1 = unit().hp;
    in.aimWorld = Sub(pet.position, Sub(unit().position, pet.position));
    in.skillPressed[3] = true;
    Tap(session, world, in);
    in.skillPressed[3] = false;
    Run(session, world, in, 0.5f);
    Check(std::fabs(unit().hp - hp1) < 0.01f && !unit().status.Has(StatusType::Petrify), "targets behind the cobra are not hit");
}
void TestOwlKit(const PetDatabase& db) {
    std::printf("[Snowy Owl: Glacial Bloom, unchanged Q/E/F and passive]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    UnitSystem units;
    units.SpawnTrainingGround(world, cfg.world.training);
    Player player;
    SkillSystem skills;
    skills.Init(&db, &cfg.pets);
    CombatSystem combat;
    EffectsSystem fx;
    Pet pet;
    pet.Init(db.Pet("snowy_owl"), cfg.pets);
    Check(pet.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, "Owl R locked below Lv10");
    for (int rank = 0; rank < 3; ++rank) {
        const int level = rank == 0 ? 10 : (rank == 1 ? 25 : 40);
        pet.SetLevel(level - 1);
        Check(pet.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, "next Owl R rank has level gate");
        pet.SetLevel(level);
        const int points = pet.AvailableSkillPoints();
        pet.StartCooldown(SkillSlot::R, 12.0f);
        Check(pet.Upgrade(SkillSlot::R) && pet.AvailableSkillPoints() == points - 1, "R rank consumes exactly one point");
        Check(pet.CooldownRemaining(SkillSlot::R) == 12.0f, "R upgrade preserves cooldown");
        pet.StartCooldown(SkillSlot::R, 0.0f);
        pet.position = world.TrainingCenter();
        const Vector2 origin = pet.position;
        const Vector2 center = Add(origin, {60.0f, 0.0f}); // pet displaced during charge
        const float radius = 180.0f + static_cast<float>(rank) * 20.0f;
        for (const Unit& view : units.Units()) {
            Unit* u = units.Get(view.id);
            u->position = Add(center, {1000.0f, 0.0f});
            u->hp = u->maxHp = 10000.0f;
            u->status.Clear();
        }
        Unit* target = units.Get(0);
        Unit* outside = units.Get(1);
        target->position = center;
        outside->position = Add(center, {radius + outside->radius + 1.0f, 0.0f});
        const float expectedDamage = (70.0f + 30.0f * rank + 0.6f * pet.Attack()) * 100.0f / (100.0f + target->defense);
        Check(skills.Cast(pet, SkillSlot::R, Add(origin, {1000.0f, 0.0f}), player, units, combat, fx) == CastResult::Cast,
              "Glacial Bloom starts charging");
        Check(db.Skill("glacial_bloom")->targeting == SkillTargeting::SelfArea, "Owl R targets itself, not the cursor");
        skills.UpdateCharge(pet, 0.34f, player, units, combat, fx);
        Check(pet.Charging() && target->hp == 10000.0f && !target->status.Has(StatusType::Freeze), "no early R hit or Freeze");
        pet.position = center; // self-area follows displacement during charge
        skills.UpdateCharge(pet, 0.02f, player, units, combat, fx);
        Check(!pet.Charging() && std::fabs(10000.0f - target->hp - expectedDamage) < 0.01f, "R damage uses approved rank and ATK, once");
        Check(outside->hp == 10000.0f && !outside->status.Has(StatusType::Freeze), "R respects radius plus target collision radius");
        const auto* frozen = target->status.Find(StatusType::Freeze);
        const float freezeTime = 1.0f + 0.2f * rank;
        Check(frozen && std::fabs(frozen->duration - freezeTime) < 0.001f, "R Freeze uses approved rank duration");
        Check(combat.Zones().size() == 1 && Distance(combat.Zones()[0].position, pet.position) < 0.01f, "Owl R erupts around its current position");
        combat.Update(freezeTime - 0.01f, world, units, &pet, fx);
        Check(!target->status.Has(StatusType::Chill), "mist slow waits until crystal phase ends");
        combat.Update(0.02f, world, units, &pet, fx);
        const auto* chill = target->status.Find(StatusType::Chill);
        Check(chill && std::fabs(chill->strength - 0.4f) < 0.001f, "mist slows 40 percent");
        for (int i = 0; i < 310; ++i) combat.Update(0.01f, world, units, &pet, fx);
        Check(combat.Zones().empty() && std::fabs(10000.0f - target->hp - expectedDamage) < 0.01f,
              "mist expires after three seconds and never deals extra damage");
        fx.Update(8.0f);
        Check(fx.AliveParticles() == 0 && fx.Decals().empty(), "R presentation leaves no permanent particles or decals");
        fx.Clear();
    }
    // The shared cancellation contract applies to Owl too, with no zone or damage.
    for (StatusType cc : {StatusType::Freeze, StatusType::Shock, StatusType::Petrify, StatusType::Silence}) {
        pet.status.Clear(); pet.StartCooldown(SkillSlot::R, 0.0f);
        skills.Cast(pet, SkillSlot::R, pet.position, player, units, combat, fx);
        pet.status.Apply(cc, 1.0f, 1.0f);
        Check(skills.UpdateCharge(pet, 0.1f, player, units, combat, fx) == ChargeEvent::Cancelled &&
              pet.CooldownRemaining(SkillSlot::R) == kChargeCancelCooldown && combat.Zones().empty(),
              "Owl charge cancelled by CC without spawning gameplay effects");
    }
    pet.status.Clear(); pet.StartCooldown(SkillSlot::R, 0.0f);
    skills.Cast(pet, SkillSlot::R, pet.position, player, units, combat, fx);
    pet.KnockOut(5.0f);
    skills.UpdateCharge(pet, 0.1f, player, units, combat, fx);
    Check(!pet.Charging() && pet.CooldownRemaining(SkillSlot::R) == 0.0f, "KO cancels Owl R without cooldown");
    pet.Revive();
    // Existing F still freezes at the END, never on creation. Basic remains homing
    // with its existing 25% / 1.5s passive; Q is still piercing.
    pet.Upgrade(SkillSlot::F); pet.Upgrade(SkillSlot::Q);
    Unit* target = units.Get(0);
    target->status.Clear(); target->position = pet.position;
    skills.Cast(pet, SkillSlot::F, pet.position, player, units, combat, fx);
    combat.Update(0.01f, world, units, &pet, fx);
    Check(!target->status.Has(StatusType::Freeze) && target->status.Has(StatusType::Chill), "Frozen Field starts with Chill only");
    for (int i = 0; i < 401; ++i) combat.Update(0.01f, world, units, &pet, fx);
    Check(target->status.Has(StatusType::Freeze) && combat.Zones().empty(), "Frozen Field freezes at four-second expiry");
    target->position = Add(pet.position, {100.0f, 0.0f});
    skills.PerformBasicAttack(pet, target->id, units, combat, fx);
    Check(!combat.Projectiles().empty() && combat.Projectiles().back().homingUnit == target->id &&
          std::fabs(combat.Projectiles().back().payload.slowPct - 0.25f) < 0.001f &&
          combat.Projectiles().back().payload.slowDuration == 1.5f, "Frost Feather retains homing and Chilling Touch values");
    skills.Cast(pet, SkillSlot::Q, target->position, player, units, combat, fx);
    Check(combat.Projectiles().back().pierce && combat.Projectiles().back().speed == 760.0f, "Ice Shard retains piercing and speed");
    target->status.Clear(); target->iceChillVisual = 0.0f;
    HitPayload poisonSlow;
    poisonSlow.element = Element::Poison; poisonSlow.slowPct = 0.2f; poisonSlow.slowDuration = 0.6f;
    combat.ApplyHit(target->id, poisonSlow, pet.position, units, fx);
    Check(target->status.Has(StatusType::Chill) && target->iceChillVisual == 0.0f, "Cobra slow does not acquire ice VFX");
}
void TestIceAudio() {
    std::printf("[Ice audio sample validity and audible energy]\n");
    const auto recipes = IceSoundRecipes();
    Check(recipes.size() == 16, "Ice recipes include separate fracture statuses without replacing F");
    for (const auto& recipe : recipes) {
        for (int v = 0; v < recipe.variations; ++v) {
            sfx::Rng rng(static_cast<std::uint32_t>(std::hash<std::string>{}(recipe.name)) + 7919u * static_cast<unsigned>(v + 1));
            const auto samples = recipe.render(rng, v);
            bool finite = !samples.empty();
            double energy = 0.0;
            float peak = 0.0f;
            for (float sample : samples) {
                finite = finite && std::isfinite(sample);
                energy += static_cast<double>(sample) * sample;
                peak = std::max(peak, std::fabs(sample));
            }
            const double rms = std::sqrt(energy / std::max<std::size_t>(1, samples.size()));
            Check(finite && peak <= 0.96f && rms >= 0.015, std::string(recipe.name) + " variant " + std::to_string(v) + " finite, unclipped, non-silent");
        }
    }
}


void TestRemainingUltimates(const PetDatabase& db) {
    std::printf("[Otter, Pangolin, Cheetah approved ultimates]\n");
    GameConfig cfg; LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world; world.Generate(cfg.world);
    SkillSystem skills; skills.Init(&db, &cfg.pets);
    Player player; player.Reset(cfg.player, cfg.progression, world.TrainingCenter());
    for (const char* id : {"otter", "pangolin", "cheetah"}) {
        Pet pet; pet.Init(db.Pet(id), cfg.pets);
        for (int rank = 0; rank < 3; ++rank) {
            UnitSystem units; units.SpawnTrainingGround(world, cfg.world.training);
            CombatSystem combat; EffectsSystem fx;
            const int level = rank == 0 ? 10 : rank == 1 ? 25 : 40;
            pet.SetLevel(level - 1);
            Check(pet.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, std::string(id) + " rank level gate");
            pet.SetLevel(level); pet.StartCooldown(SkillSlot::R, 12);
            const int points = pet.AvailableSkillPoints();
            Check(pet.Upgrade(SkillSlot::R) && pet.AvailableSkillPoints() == points - 1 && pet.CooldownRemaining(SkillSlot::R) == 12,
                  "new R consumes one point and preserves cooldown");
            pet.StartCooldown(SkillSlot::R, 0); pet.position = world.TrainingCenter();
            const Vector2 origin = pet.position;
            for (const auto& view : units.Units()) {
                auto* u = units.Get(view.id); u->position = Add(origin, {2000,2000});
                u->hp = u->maxHp = 10000; u->status.Clear();
            }
            auto* target = units.Get(0); auto* outside = units.Get(1);
            target->position = Add(origin, {150,0}); outside->position = Add(origin, {-150,0});
            const SkillData* data = skills.Skill(pet, SkillSlot::R);
            const float expected = (data->Get("damage",rank) + data->Get("attackScaling",rank)*pet.Attack())*100/(100+target->defense);
            Check(skills.Cast(pet, SkillSlot::R, Add(origin,{300,0}), player,units,combat,fx) == CastResult::Cast,"new R starts charge");
            skills.UpdateCharge(pet,.34f,player,units,combat,fx);
            Check(pet.Charging() && target->hp == 10000 && combat.Projectiles().empty() && combat.Zones().empty(),"no damage or projectile before .35 second");
            skills.UpdateCharge(pet,.02f,player,units,combat,fx);
            Check(!pet.Charging() && pet.CooldownRemaining(SkillSlot::R) == 55-rank*5,"new R fires and retains approved cooldown");
            if (std::string(id) == "otter") {
                Check(combat.Projectiles().size()==1 && combat.Projectiles()[0].radius==120,"Tidal wave width 240");
                combat.Update(.3f,world,units,&pet,fx);
                Check(std::fabs(10000-target->hp-expected)<.02f && outside->hp==10000,"wave sweeps forward and excludes targets behind");
                const float hp=target->hp;
                combat.Update(.1f,world,units,&pet,fx);
                Check(target->hp==hp,"piercing wave cannot hit the same enemy twice");
                combat.Update(1,world,units,&pet,fx);
                Check(combat.Projectiles().empty(),"wave ends at 560 range");
            } else if (std::string(id) == "pangolin") {
                Check(std::fabs(10000-target->hp-expected)<.02f && outside->hp==10000,"rupture damages the front cone only");
                const auto* stun=target->status.Find(StatusType::Shock);
                Check(stun && std::fabs(stun->duration-(1.0f+.2f*rank))<.001f,"rupture approved stun duration");
                Check(!pet.status.Has(StatusType::Fortify) && Distance(target->position,Add(origin,{150,0}))<.01f,"rupture adds neither DEF nor knockback");
            } else {
                Check(combat.Zones().size()==1 && combat.Zones()[0].radius==200,"storm retains chosen 200-radius area");
                combat.Update(5.01f,world,units,&pet,fx);
                Check(std::fabs(10000-target->hp-expected*(11+2*rank))<.03f,"isolated enemy receives exactly 11/13/15 pulses over five seconds");
                Check(outside->hp==10000 && combat.Zones().empty(),"storm excludes out-of-area enemy and expires");
            }
            combat.Clear(); pet.StartCooldown(SkillSlot::R,0);
            skills.Cast(pet,SkillSlot::R,Add(origin,{300,0}),player,units,combat,fx);
            pet.status.Apply(StatusType::Freeze,1,1);
            skills.UpdateCharge(pet,.1f,player,units,combat,fx);
            Check(!pet.Charging() && pet.CooldownRemaining(SkillSlot::R)==2 && combat.Zones().empty() && combat.Projectiles().empty(),"new R hard-CC cancellation");
            pet.status.Clear(); pet.StartCooldown(SkillSlot::R,0);
        }
    }
}


void TestRemainingEdges(const PetDatabase& db) {
    GameConfig cfg; LoadGameConfig(Paths::Data("balance.json"),cfg);
    World world; world.Generate(cfg.world);
    UnitSystem units; units.SpawnTrainingGround(world,cfg.world.training);
    SkillSystem skills; skills.Init(&db,&cfg.pets);
    CombatSystem combat; EffectsSystem fx; Pet pet;
    Player player; player.Reset(cfg.player,cfg.progression,world.TrainingCenter());
    const Vector2 origin=world.TrainingCenter();
    auto resetTargets=[&]() {
        for(const auto& v:units.Units()) {auto* u=units.Get(v.id);u->position=Add(origin,{2000,2000});u->hp=u->maxHp=10000;u->alive=true;u->status.Clear();}
        combat.Clear();fx.Clear();
    };
    pet.Init(db.Pet("otter"),cfg.pets,40);pet.Upgrade(SkillSlot::R);pet.position=origin;
    player.TakeDamage(80);pet.TakeDamage((pet.MaxHp()-100)*(100+pet.Defense())/100);
    const float before=player.Hp();
    skills.Cast(pet,SkillSlot::R,Add(origin,{1000,0}),player,units,combat,fx);
    Check(player.Hp()==before && std::fabs(pet.Hp()-100)<.01f,"Tidal healing waits for charge release");
    pet.position=Add(origin,{0,50});
    skills.UpdateCharge(pet,.36f,player,units,combat,fx);
    const float heal=40+.4f*pet.Attack();
    Check(std::fabs(pet.Hp()-100-heal)<.01f && std::fabs(player.Hp()-std::min(player.MaxHp(),before+heal))<.01f,"Tidal heals pet and nearby player with ATK scaling");
    Check(combat.Projectiles()[0].velocity.x==600 && combat.Projectiles()[0].velocity.y==0,"Tidal direction stays locked under displacement");
    resetTargets();pet.StartCooldown(SkillSlot::R,0);pet.position=origin;
    player.SetPosition(Add(origin,{451,0}));player.TakeDamage(70);const float farHp=player.Hp();
    skills.Cast(pet,SkillSlot::R,Add(origin,{1000,0}),player,units,combat,fx);
    skills.UpdateCharge(pet,.36f,player,units,combat,fx);
    Check(player.Hp()==farHp,"Tidal heal excludes player beyond 450");
    auto* a=units.Get(0);auto* b=units.Get(1);auto* c=units.Get(2);
    a->position=Add(origin,{100,0});b->position=Add(origin,{300,0});c->position=Add(origin,{200,121+c->radius});
    combat.Update(1.0f,world,units,&pet,fx);
    Check(a->hp<10000 && b->hp<10000 && c->hp==10000,"Tidal swept strip pierces multiple targets while respecting width");
    resetTargets();
    for(const auto& prop:world.Props()) if(prop.active && prop.colliderRadius>0) {
        Projectile wave;wave.look=ProjectileLook::TidalWave;wave.element=Element::Water;wave.position=Add(prop.position,{-200,0});
        wave.velocity={600,0};wave.speed=600;wave.range=480;wave.radius=75;wave.payload.damage=50;
        a->position=Add(prop.position,{120,0});combat.Fire(wave);combat.Update(.65f,world,units,&pet,fx);
        Check(a->hp<10000 && combat.Projectiles().size()==1,"Tidal passes through solid obstacles");break;
    }
    resetTargets();pet.Init(db.Pet("cheetah"),cfg.pets,40);pet.Upgrade(SkillSlot::R);pet.position=origin;
    skills.Cast(pet,SkillSlot::R,Add(origin,{1000,0}),player,units,combat,fx);
    pet.position=Add(origin,{0,100});skills.UpdateCharge(pet,.36f,player,units,combat,fx);
    const Vector2 center=Add(origin,{380,0});
    Check(combat.Zones().size()==1 && Distance(combat.Zones()[0].position,center)<.01f,"storm point clamps at 380 and stays fixed under displacement");
    a->position=center;b->position=Add(center,{40,0});c->position=Add(center,{0,40});
    const float hit=(40+.3f*pet.Attack())*100/(100+a->defense);
    combat.Update(.01f,world,units,&pet,fx);
    Check(a->hp<10000 && b->hp<10000 && c->hp<10000,"storm pulse strikes all enemies");
    combat.Update(.5f,world,units,&pet,fx);
    Check(b->hp<10000 && c->hp<10000 && a->status.Has(StatusType::Shock),"storm pulses maintain stun");
    const float deadHp=c->hp; c->alive=false;
    combat.Update(.5f,world,units,&pet,fx);
    Check(std::fabs(10000-a->hp-3*hit)<.02f && c->hp==deadHp,"storm skips defeated targets");
    b->position=Add(center,{1000,0});const float bHp=b->hp;
    combat.Update(4,world,units,&pet,fx);
    Check(std::fabs(10000-a->hp-11*hit)<.03f && b->hp==bHp && combat.Zones().empty(),"storm rechecks moving targets and includes final pulse at five seconds");
}


void TestSharedShields(const PetDatabase& db) {
    GameConfig cfg; LoadGameConfig(Paths::Data("balance.json"),cfg);
    SkillSystem skills; skills.Init(&db,&cfg.pets);
    UnitSystem units; CombatSystem combat; EffectsSystem fx;
    for (const char* id : {"otter","pangolin"}) {
        Pet pet; pet.Init(db.Pet(id),cfg.pets,50); pet.position={1000,1000};
        Player player; player.Reset(cfg.player,cfg.progression,pet.position);
        const bool water=std::string(id)=="otter";
        const SkillSlot slot=water?SkillSlot::F:SkillSlot::E;
        for(int rank=0;rank<5;++rank) {
            pet.Upgrade(slot);pet.StartCooldown(slot,0);pet.status.Clear();player.Status().Clear();
            pet.Heal(pet.MaxHp());pet.TakeDamage(300);player.Heal(1000);player.TakeDamage(60);
            const float oldPet=pet.Hp(),oldPlayer=player.Hp();
            Check(skills.Cast(pet,slot,pet.position,player,units,combat,fx)==CastResult::Cast,"shared shield casts at every rank");
            const float shield=water?40+15*rank:50+20*rank;
            Check(std::fabs(player.Status().ShieldAmount()-shield)<.01f && std::fabs(pet.status.ShieldAmount()-shield*(water?.5f:1))<.01f,"both allies receive rank-correct shields");
            if(water) {
                const float heal=35+15*rank+.4f*pet.Attack();
                Check(std::fabs(pet.Hp()-std::min(pet.MaxHp(),oldPet+heal))<.01f && std::fabs(player.Hp()-std::min(player.MaxHp(),oldPlayer+heal))<.01f,"Bubble Shield heals both allies once, capped at max HP");
            } else Check(player.Status().Has(StatusType::Fortify) && pet.status.Has(StatusType::Fortify),"Earth Armor grants both allies Defense");
            const float hp=player.Hp();const float def=player.Defense();
            player.TakeDamage(20*(100+def)/100);
            Check(std::fabs(player.Hp()-hp)<.01f && std::fabs(player.Status().ShieldAmount()-(shield-20))<.01f,"post-armor damage consumes gray shield before health");
            player.TakeDamage((shield-20+10)*(100+def)/100);
            Check(player.Status().ShieldAmount()==0 && std::fabs(player.Hp()-(hp-10))<.01f,"burst damage breaks shield and spills remainder into health");
            pet.StartCooldown(slot,0);pet.status.Clear();player.Status().Clear();player.SetPosition({1451,1000});
            const float farHp=player.Hp();skills.Cast(pet,slot,pet.position,player,units,combat,fx);
            Check(player.Status().ShieldAmount()==0 && player.Hp()==farHp && !player.Status().Has(StatusType::Fortify),"shared skills exclude player outside 450");
            player.SetPosition(pet.position);
        }
    }
    Pet pet;pet.Init(db.Pet("pangolin"),cfg.pets,10);pet.Upgrade(SkillSlot::E);pet.position={1000,1000};
    Player player;player.Reset(cfg.player,cfg.progression,pet.position);
    skills.Cast(pet,SkillSlot::E,pet.position,player,units,combat,fx);
    for(int i=0;i<60;++i) {player.Status().Update(.1f);skills.UpdatePassiveAura(pet,player);}
    const auto* fortify=player.Status().Find(StatusType::Fortify);
    const auto* passive=skills.Passive(pet);
    Check(player.Status().ShieldAmount()==0 && fortify && std::fabs(fortify->strength-(passive->Get("defenseBonus",0)+9*passive->Get("defensePerLevel",0)))<.01f,"Earth shield expires and passive cannot keep stronger temporary DEF alive");
}

void TestRemainingAudio() {
    std::printf("[Remaining element audio sample validity and audible energy]\n");
    const auto recipes = RemainingSoundRecipes();
    Check(recipes.size() == 27, "Three elements have 27 original sound recipes");
    for (const auto& recipe : recipes) {
        for (int v = 0; v < recipe.variations; ++v) {
            sfx::Rng rng(static_cast<std::uint32_t>(std::hash<std::string>{}(recipe.name)) + 7919u * static_cast<unsigned>(v + 1));
            const auto samples = recipe.render(rng, v);
            bool finite = !samples.empty();
            double energy = 0.0;
            float peak = 0.0f;
            for (float sample : samples) {
                finite = finite && std::isfinite(sample);
                energy += static_cast<double>(sample) * sample;
                peak = std::max(peak, std::fabs(sample));
            }
            const double rms = std::sqrt(energy / std::max<std::size_t>(1, samples.size()));
            Check(finite && peak <= 0.96f && rms >= 0.015, std::string(recipe.name) + " variant " + std::to_string(v) + " finite, unclipped, non-silent");
        }
    }
}

void TestIceStatusAudio(const PetDatabase& db) {
    std::printf("[Owl Q/E/R fracture sounds and approved F status sounds]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    UnitSystem units;
    units.SpawnTrainingGround(world, cfg.world.training);
    CollisionSystem collision;
    EffectsSystem fx;
    CombatSystem combat;
    SkillSystem skills;
    skills.Init(&db, &cfg.pets);
    Player player;
    Pet pet;
    pet.Init(db.Pet("snowy_owl"), cfg.pets, 40);
    pet.position = world.TrainingCenter();
    for (int i = 0; i < 4; ++i) pet.Upgrade(static_cast<SkillSlot>(i));
    for (const auto& view : units.Units()) units.Get(view.id)->position = Add(pet.position, {2000.0f, 2000.0f});
    Unit* target = units.Get(0);
    target->position = target->home = Add(pet.position, {100.0f, 0.0f});
    target->hp = target->maxHp = 10000.0f;
    auto hasSound = [&](const char* wanted) {
        const auto cues = fx.TakeSounds();
        return std::any_of(cues.begin(), cues.end(), [&](const SoundCue& cue) { return std::string(cue.name) == wanted; });
    };
    skills.Cast(pet, SkillSlot::Q, target->position, player, units, combat, fx);
    combat.Update(0.1f, world, units, &pet, fx);
    Check(hasSound("ice/fracture_chill"), "Q routes its chill to the dry fracture bank");
    combat.Clear(); target->status.Clear();
    skills.Cast(pet, SkillSlot::E, target->position, player, units, combat, fx);
    Check(hasSound("ice/fracture_chill"), "E routes its chill to the dry fracture bank");
    target->status.Clear();
    skills.Cast(pet, SkillSlot::R, target->position, player, units, combat, fx);
    skills.UpdateCharge(pet, 0.36f, player, units, combat, fx);
    Check(hasSound("ice/fracture_freeze") && target->brittleFreezeSound, "R freezes with the separate fracture sound");
    combat.Clear();
    units.Update(1.1f, world, collision, player, fx);
    Check(hasSound("ice/fracture_thaw") && !target->brittleFreezeSound, "R thaw uses the matching fracture and clears its sound flag");
    target->status.Clear(); target->position = target->home;
    skills.Cast(pet, SkillSlot::F, target->position, player, units, combat, fx);
    combat.Update(4.1f, world, units, &pet, fx);
    Check(hasSound("ice/freeze") && !target->brittleFreezeSound, "F still uses its approved Freeze sound after an R");
    units.Update(2.0f, world, collision, player, fx);
    Check(hasSound("ice/thaw"), "F still uses its approved thaw sound");
}

// D6: combat synchronization (effects follow gameplay events, nothing stays stuck).
int CountCue(const std::vector<SoundCue>& cues, const std::string& name) {
    int n = 0;
    for (const SoundCue& c : cues) n += name == c.name ? 1 : 0;
    return n;
}

void TestCombatSync(const PetDatabase& db) {
    std::printf("[D6 combat synchronization]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);

    // Petrify: one cue when the stone forms, none when it is only refreshed.
    UnitSystem units;
    units.SpawnTrainingGround(world, cfg.world.training);
    CombatSystem combat;
    EffectsSystem fx;
    HitPayload stone;
    stone.petrifyDuration = 1.0f;
    const int id = units.Units()[0].id;
    combat.ApplyHit(id, stone, units.Units()[0].position, units, fx);
    Check(CountCue(fx.TakeSounds(), "poison/petrify_on") == 1, "Petrify forms with one sound cue");
    combat.ApplyHit(id, stone, units.Units()[0].position, units, fx);
    Check(CountCue(fx.TakeSounds(), "poison/petrify_on") == 0, "refreshing Petrify does not replay the cue");

    // Knock-out and revive leave no cast, attack or hold state behind.
    PetRulesConfig rules;
    Pet pet;
    pet.Init(db.Pet("cheetah"), rules, 10);
    pet.castTimer = 0.3f;
    pet.castAnim = pet.attackAnim = 1.0f;
    pet.holdPosition = true;
    pet.KnockOut(5.0f);
    Check(pet.castTimer == 0.0f && pet.castAnim == 0.0f && pet.attackAnim == 0.0f, "a knock-out clears cast and attack poses");
    pet.holdPosition = true;
    pet.Revive();
    Check(pet.state == PetState::Follow && pet.resumeState == PetState::Follow && !pet.holdPosition,
          "a revived pet follows again");

    // Every Ultimate: learned in Base form, 0.35 s charge, hard CC and knock-out cancel rules.
    const char* ids[6] = {"red_fox", "snowy_owl", "otter", "pangolin", "cheetah", "cobra"};
    for (const char* petId : ids) {
        GameSession session;
        session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        session.StartNewRun(world, petId);
        session.DevAddPetLevels(9);
        Pet& p = session.ActivePet();
        const std::string name = petId;
        Check(p.Upgrade(SkillSlot::R), name + ": Base form learns R at Level 10");
        GameSession::FrameInput in;
        in.castMode = CastMode::Instant;
        in.aimWorld = {p.position.x + 200.0f, p.position.y};
        auto cast = [&]() {
            p.StartCooldown(SkillSlot::R, 0.0f);
            in.skillPressed[3] = true;
            Tap(session, world, in);
            in.skillPressed[3] = false;
        };
        cast();
        Check(p.Charging() && std::fabs(p.chargeTotal - 0.35f) < 1e-4f && p.CooldownRemaining(SkillSlot::R) > 40.0f,
              name + ": R charges 0.35 s with its cooldown running");
        Run(session, world, in, 0.45f);
        Check(!p.Charging() && p.CooldownRemaining(SkillSlot::R) > 40.0f, name + ": R releases after the charge");
        Run(session, world, in, 1.0f);
        cast();
        p.status.Apply(StatusType::Shock, 0.5f, 1.0f);
        Run(session, world, in, 0.05f);
        Check(!p.Charging() && p.CooldownRemaining(SkillSlot::R) <= kChargeCancelCooldown + 1e-3f,
              name + ": hard CC cancels R with a 2 s cooldown");
        Run(session, world, in, 1.0f);
        cast();
        p.KnockOut(0.2f);
        Run(session, world, in, 0.05f);
        Check(!p.Charging() && p.CooldownRemaining(SkillSlot::R) <= 0.0f, name + ": a knock-out cancels R");
        Run(session, world, in, 0.4f);
        Check(!p.IsKnockedOut() && p.castTimer <= 0.0f && p.state != PetState::Casting && !p.dashing,
              name + ": revives ready to act");
        // A new run drops every projectile and zone of the old one.
        Run(session, world, in, 0.5f);
        cast();
        Run(session, world, in, 0.4f);
        session.StartNewRun(world, petId);
        Check(session.Combat().Zones().empty() && session.Combat().Projectiles().empty() &&
                  session.Effects().AliveParticles() == 0,
              name + ": a new run starts with no leftover skill effects");
    }

    bool shown = false;
    for (const SkillStatInfo& s : SkillStatRegistry()) shown = shown || (std::string(s.key) == "chargeTime" && s.showInTooltip);
    Check(shown, "Ultimate charge time is listed in tooltips");

    bool bounded = true, transparent = true;
    float previous = -2.0f;
    for (int i = -400; i <= 400; ++i) {
        const float x = static_cast<float>(i) / 100.0f;
        const float y = AudioSystem::SoftLimit(x);
        bounded = bounded && std::fabs(y) <= 1.0f && y >= previous;
        previous = y;
        if (std::fabs(x) <= 0.85f) transparent = transparent && y == x;
    }
    Check(bounded && transparent, "output limiter never exceeds full scale and leaves normal levels untouched");
}

void TestInfernoProjectile(const PetDatabase& db) {
    std::printf("[Inferno: projectile, swept impacts and 7-second burning area]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    UnitSystem units;
    units.SpawnTrainingGround(world, cfg.world.training);
    EffectsSystem fx;
    CombatSystem combat;
    SkillSystem skills;
    skills.Init(&db, &cfg.pets);
    Player player;
    Pet fox;
    fox.Init(db.Pet("red_fox"), cfg.pets, 40);
    fox.Upgrade(SkillSlot::R); fox.Upgrade(SkillSlot::R); fox.Upgrade(SkillSlot::R);
    const Vector2 origin = world.TrainingCenter();
    fox.position = origin;
    for (const auto& view : units.Units()) {
        Unit* u = units.Get(view.id);
        u->position = Add(origin, {2000.0f, 2000.0f});
        u->hp = u->maxHp = 10000.0f;
    }
    Unit* target = units.Get(0);
    target->position = Add(origin, {300.0f, 0.0f});
    Unit* behind = units.Get(1);
    behind->position = Add(origin, {-180.0f, 0.0f});
    skills.Cast(fox, SkillSlot::R, target->position, player, units, combat, fx);
    skills.UpdateCharge(fox, 0.34f, player, units, combat, fx);
    Check(combat.Projectiles().empty() && combat.Zones().empty() && target->hp == 10000.0f, "Inferno charge has no early projectile or damage");
    skills.UpdateCharge(fox, 0.02f, player, units, combat, fx);
    Check(combat.Projectiles().size() == 1 && combat.Projectiles()[0].look == ProjectileLook::InfernoOrb && combat.Zones().empty(), "charged R launches a separate massive orb");
    for (int i = 0; i < 6 && combat.Zones().empty(); ++i) combat.Update(0.1f, world, units, &fox, fx);
    Check(combat.Projectiles().empty() && combat.Zones().size() == 1 && target->hp < 10000.0f, "first enemy contact detonates exactly once");
    Check(behind->hp == 10000.0f, "Inferno no longer explodes around the caster");
    if (!combat.Zones().empty()) {
        const auto& z = combat.Zones()[0];
        Check(z.visual == 4 && z.radius == 210.0f && z.duration == 7.0f && z.tick.damage == 8.0f,
              "rank3 impact uses radius210 and a seven-second damaging field");
        Check(std::fabs(z.position.x - (target->position.x - target->radius - 28.0f)) < 0.01f,
              "explosion is located at first surface contact");
    }
    const auto* burning = target->status.Find(StatusType::Inferno);
    Check(burning && burning->duration == 7.0f, "impact ignites the enemy for seven seconds");
    combat.Update(6.7f, world, units, &fox, fx);
    Check(!combat.Zones().empty(), "field is still present near the end of seven seconds");
    combat.Update(0.3f, world, units, &fox, fx);
    Check(combat.Zones().empty(), "burning field expires without permanent props or flames");

    // A single step crossing an enemy must still hit it, never tunnel.
    Projectile orb;
    orb.look = ProjectileLook::InfernoOrb; orb.element = Element::Fire;
    orb.position = origin; orb.velocity = {2000.0f, 0.0f}; orb.speed = 2000.0f;
    orb.radius = 28.0f; orb.range = 620.0f; orb.explodeRadius = 170.0f;
    orb.groundDuration = 7.0f; orb.groundDps = 8.0f;
    orb.payload.damage = 80.0f; orb.payload.element = Element::Fire;
    combat.Fire(orb);
    combat.Update(0.25f, world, units, &fox, fx);
    Check(combat.Projectiles().empty() && combat.Zones().size() == 1 && combat.Zones()[0].position.x < target->position.x,
          "swept projectile detects an enemy crossed in one long frame");
    combat.Clear();
    for (const auto& view : units.Units()) units.Get(view.id)->position = Add(origin, {2000.0f, 2000.0f});
    orb.range = 60.0f;
    combat.Fire(orb); combat.Update(0.25f, world, units, &fox, fx);
    Check(combat.Projectiles().empty() && combat.Zones().size() == 1 &&
          std::fabs(combat.Zones()[0].position.x - origin.x - 60.0f) < 0.01f, "a missed orb explodes at max range, not beyond it");
    combat.Clear();
    for (const auto& prop : world.Props()) {
        if (!prop.active || prop.colliderRadius <= 0.0f) continue;
        orb.position = Add(prop.position, {-prop.colliderRadius - 50.0f, 0.0f});
        orb.range = 620.0f;
        combat.Fire(orb); combat.Update(0.25f, world, units, &fox, fx);
        Check(combat.Projectiles().empty() && combat.Zones().size() == 1 && !combat.Zones()[0].burningProps.empty(),
              "solid obstacle stops the orb and nearby props receive timed ignition visuals");
        break;
    }
}
}  // namespace

// ---------------------------------------------------------------------------------------------
// D7 — final QA regression checks
// ---------------------------------------------------------------------------------------------
void TestD7Regression(const PetDatabase& db) {
    std::printf("[D7 final QA: Ultimate ranks, VFX quality, effect lifetimes, settings, sound cues]\n");
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    const char* ids[6] = {"red_fox", "snowy_owl", "otter", "pangolin", "cheetah", "cobra"};

    // R ranks 1 / 2 / 3 at Levels 10 / 25 / 40 for every pet, with earned Skill Points, in Base form.
    for (const char* petId : ids) {
        const std::string name = petId;
        GameSession session;
        session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        session.StartNewRun(world, petId);
        Pet& p = session.ActivePet();
        session.DevAddPetLevels(8);  // Level 9
        Check(p.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, name + ": R is locked at Level 9");
        session.DevAddPetLevels(1);  // Level 10
        Check(session.UpgradeSkill(SkillSlot::R) && p.SkillRank(SkillSlot::R) == 1, name + ": R rank 1 at Level 10");
        session.DevAddPetLevels(14);  // Level 24
        Check(p.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, name + ": R rank 2 waits for Level 25");
        session.DevAddPetLevels(1);
        Check(session.UpgradeSkill(SkillSlot::R) && p.SkillRank(SkillSlot::R) == 2, name + ": R rank 2 at Level 25");
        session.DevAddPetLevels(14);  // Level 39
        Check(p.CanUpgrade(SkillSlot::R) == UpgradeBlock::LevelTooLow, name + ": R rank 3 waits for Level 40");
        session.DevAddPetLevels(1);
        Check(session.UpgradeSkill(SkillSlot::R) && p.SkillRank(SkillSlot::R) == 3, name + ": R rank 3 at Level 40");
        Check(p.CanUpgrade(SkillSlot::R) == UpgradeBlock::MaxRank, name + ": R stops at rank 3");
        // The 18-point budget covers Q5 + E5 + F5 + R3 exactly by Level 50.
        session.DevAddPetLevels(10);
        for (bool any = true; any;) {
            any = false;
            for (SkillSlot s : {SkillSlot::Q, SkillSlot::E, SkillSlot::F}) any = session.UpgradeSkill(s) || any;
        }
        Check(p.SkillRank(SkillSlot::Q) == 5 && p.SkillRank(SkillSlot::E) == 5 && p.SkillRank(SkillSlot::F) == 5 &&
                  p.AvailableSkillPoints() == 0 && p.SkillPointsEarned() == 18,
              name + ": 18 Skill Points fill Q/E/F to 5 and R to 3");
    }

    // VFX Quality never changes gameplay: the same casts deal the same damage at Low and Ultra,
    // and switching the quality every frame while the skills play changes nothing either.
    for (const char* petId : ids) {
        float hp[3] = {0.0f, 0.0f, 0.0f};
        int sounds[3] = {0, 0, 0};
        for (int q = 0; q < 3; ++q) {
            GameSession session;
            session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
            session.StartNewRun(world, petId);
            session.SetVfxQuality(q == 0 ? 0 : 3);
            const Vector2 c = world.TrainingCenter();
            session.DevPrepareLab(40, {c.x - 250.0f, c.y + 60.0f}, world);
            std::vector<std::vector<SoundCue>> tap;
            session.DevTapSounds(&tap);
            GameSession::FrameInput in;
            in.castMode = CastMode::Instant;
            const Unit* target = nullptr;
            float best = 1e9f;
            for (const Unit& u : session.Units().Units()) {
                const float d = Distance(u.position, session.ActivePet().position);
                if (u.alive && u.kind == UnitKind::TrainingDummy && d < best) {
                    best = d;
                    target = &u;
                }
            }
            const Vector2 aim = target != nullptr ? target->position : c;
            int frame = 0;
            auto play = [&](float seconds) {
                if (q < 2) return Run(session, world, in, seconds);
                for (float t = 0.0f; t < seconds; t += kStep) {
                    session.SetVfxQuality(frame++ % 4);  // Low, Medium, High, Ultra in turn
                    Run(session, world, in, kStep);
                }
            };
            for (SkillSlot s : {SkillSlot::Q, SkillSlot::E, SkillSlot::F, SkillSlot::R}) {
                session.DevCast(s, aim);
                play(1.5f);
            }
            play(3.0f);
            for (const Unit& u : session.Units().Units()) hp[q] += u.hp;
            for (const auto& f : tap) sounds[q] += static_cast<int>(f.size());
        }
        Check(hp[0] == hp[1], std::string(petId) + ": Low and Ultra VFX deal identical damage");
        Check(sounds[0] == sounds[1] && sounds[0] > 0, std::string(petId) + ": Low and Ultra VFX send the same sound cues");
        Check(hp[2] == hp[1], std::string(petId) + ": changing VFX Quality during the skills changes no damage");
    }

    // Particles, decals and shockwaves expire; the pool never grows; emission follows time, not FPS.
    {
        EffectsSystem fx(256);
        VfxSpec spec;
        spec.sprite = VfxSprite::Spark;
        spec.lifeMin = spec.lifeMax = 0.5f;
        fx.Emit(spec, {0.0f, 0.0f}, 100);
        fx.Update(0.01f);
        Check(fx.AliveParticles() == 100, "emitted particles are alive");
        for (int i = 0; i < 60; ++i) fx.Update(1.0f / 60.0f);
        Check(fx.AliveParticles() == 0, "particles die at the end of their life");
        fx.Emit(spec, {0.0f, 0.0f}, 1000);
        fx.Update(0.01f);
        Check(fx.AliveParticles() <= fx.Capacity() && fx.Capacity() == 256, "the particle pool has a fixed size");
        VfxDecal decal;
        decal.life = decal.maxLife = 0.3f;
        for (int i = 0; i < 100; ++i) fx.Decal(decal);
        VfxShockwave wave;
        wave.life = wave.maxLife = 0.3f;
        for (int i = 0; i < 100; ++i) fx.Shockwave(wave);
        Check(fx.Decals().size() <= 64 && fx.Shockwaves().size() <= 32, "decals and shockwaves are capped");
        fx.Update(0.31f);
        Check(fx.Decals().empty() && fx.Shockwaves().empty(), "decals and shockwaves expire");
        fx.Emit(spec, {0.0f, 0.0f}, 10);
        fx.Clear();
        fx.Update(0.0f);
        Check(fx.AliveParticles() == 0, "Clear removes every particle");
        int counts[2] = {0, 0};
        const float steps[2] = {1.0f / 30.0f, 1.0f / 240.0f};
        for (int k = 0; k < 2; ++k) {
            EffectsSystem rate(4096);
            spec.lifeMin = spec.lifeMax = 10.0f;
            float acc = 0.0f;
            for (float t = 0.0f; t < 2.0f - 1e-4f; t += steps[k]) {
                rate.EmitRate(spec, {0.0f, 0.0f}, 100.0f, steps[k], acc);
                rate.Update(steps[k]);
            }
            counts[k] = rate.AliveParticles();
        }
        Check(std::abs(counts[0] - counts[1]) <= 2 && std::abs(counts[0] - 200) <= 2,
              "continuous emitters give the same amount at 30 and 240 FPS");
    }

    // Settings: saved values come back; broken or out-of-range files fall back safely.
    {
        const std::string path = Paths::Saves("d7_settings_test.json");
        GameSettings a;
        a.unlockFps = true;
        a.vfxQuality = VfxQuality::Low;
        a.screenShake = false;
        a.shakeIntensity = 0.25f;
        a.masterVolume = 0.4f;
        a.sfxVolume = 0.3f;
        a.musicVolume = 0.2f;
        a.castWithIndicator = false;
        Check(SaveSettings(path, a), "settings are saved");
        GameSettings b;
        Check(LoadSettings(path, b) && b.unlockFps && b.vfxQuality == VfxQuality::Low && !b.screenShake && !b.castWithIndicator &&
                  std::fabs(b.shakeIntensity - 0.25f) < 1e-4f && std::fabs(b.masterVolume - 0.4f) < 1e-4f &&
                  std::fabs(b.sfxVolume - 0.3f) < 1e-4f && std::fabs(b.musicVolume - 0.2f) < 1e-4f,
              "saved settings are restored");
        if (FILE* f = std::fopen(path.c_str(), "w")) {
            std::fputs("{\"vfxQuality\": 9, \"masterVolume\": 5.0, \"sfxVolume\": \"loud\", \"shakeIntensity\": -1}", f);
            std::fclose(f);
        }
        GameSettings c;
        LoadSettings(path, c);
        Check(!c.unlockFps && c.vfxQuality == VfxQuality::Ultra && c.masterVolume == 1.0f && c.sfxVolume == GameSettings{}.sfxVolume &&
                  c.shakeIntensity == 0.0f,
              "out-of-range and wrong-type settings are clamped or ignored");
        if (FILE* f = std::fopen(path.c_str(), "w")) {
            std::fputs("{ not json", f);
            std::fclose(f);
        }
        GameSettings d;
        Check(!LoadSettings(path, d) && d.vfxQuality == GameSettings{}.vfxQuality, "a broken settings file keeps the defaults");
        std::remove(path.c_str());
    }

    // Load time: the synthesized bank rendered on worker threads is identical, sample for sample,
    // to the single-threaded render (same seeds, same order of takes).
    {
        AudioSystem bank;
        RegisterSkillSounds(bank);
        const auto serial = AudioSystem::RenderRecipes(AudioSystem::MakeSynthJobs(bank.Recipes()), 1);
        const auto parallel = AudioSystem::RenderRecipes(AudioSystem::MakeSynthJobs(bank.Recipes()), 8);
        bool same = serial.size() == parallel.size() && !serial.empty();
        std::size_t samples = 0;
        for (std::size_t i = 0; same && i < serial.size(); ++i) {
            same = serial[i].name == parallel[i].name && serial[i].variation == parallel[i].variation &&
                   serial[i].buffer == parallel[i].buffer;
            samples += serial[i].buffer.size();
        }
        Check(same && samples > 0, "the sound bank rendered on 8 threads equals the single-threaded render (" +
                                       std::to_string(serial.size()) + " takes)");
    }

    // Sound cues: a cast never stacks the same unguarded sound in one frame. Cues with a minimum
    // interval (burn ticks, storm strikes on a group) are collapsed to one by the mixer itself,
    // so only cues without that guard can play twice at the same instant (louder, phasing).
    for (const char* petId : ids) {
        GameSession session;
        session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
        session.StartNewRun(world, petId);
        const Vector2 c = world.TrainingCenter();
        session.DevPrepareLab(40, {c.x - 250.0f, c.y + 60.0f}, world);
        std::vector<std::vector<SoundCue>> tap;
        session.DevTapSounds(&tap);
        GameSession::FrameInput in;
        in.castMode = CastMode::Instant;
        for (SkillSlot s : {SkillSlot::Q, SkillSlot::E, SkillSlot::F, SkillSlot::R}) {
            session.DevCast(s, {c.x, c.y});
            Run(session, world, in, 2.0f);
        }
        // Basic attacks (and the passive status they apply), Petrify and Freeze on one dummy.
        const int dummy = session.Units().Units()[0].id;
        session.DevAttack(dummy);
        Run(session, world, in, 3.0f);
        session.DevPetrify(dummy, 1.0f);
        Run(session, world, in, 1.2f);
        session.DevFreeze(dummy, 1.0f);
        Run(session, world, in, 1.2f);
        // Every cue name has a sound in the bank (a typo would be silent without any error).
        AudioSystem bank;
        RegisterSkillSounds(bank);
        std::string missing;
        for (const auto& frame : tap) {
            for (const SoundCue& cue : frame) {
                if (bank.Recipes().count(cue.name) == 0 && missing.find(cue.name) == std::string::npos) {
                    missing += std::string(" ") + cue.name;
                }
            }
        }
        Check(missing.empty() && !tap.empty(), std::string(petId) + ": every sound cue exists in the bank" + missing);
        int worst = 0;
        std::string worstName;
        for (const auto& frame : tap) {
            for (const SoundCue& cue : frame) {
                if (cue.minInterval > 0.0f) continue;
                int n = 0;
                for (const SoundCue& other : frame) n += other.minInterval <= 0.0f && std::string(other.name) == cue.name ? 1 : 0;
                if (n > worst) {
                    worst = n;
                    worstName = cue.name;
                }
            }
        }
        Check(worst <= 1, std::string(petId) + ": no unguarded sound is cued twice in one frame (worst " + worstName +
                              " x" + std::to_string(worst) + ")");
    }
}

// ---------------------------------------------------------------------------------------------
// Phase 4A-1: terrain, Verdant Forest placement, terrain collision, environment sound.
// ---------------------------------------------------------------------------------------------
void TestTerrain() {
    std::printf("[Phase 4A terrain]\n");
    GameConfig cfg;
    Check(LoadGameConfig(Paths::Data("balance.json"), cfg), "balance.json loads with the terrain block");
    Check(cfg.world.width == 20400.0f && cfg.world.height == 20400.0f, "world is 20400 x 20400 (owner: double the 14400^2 area)");
    World a;
    World b;
    a.Generate(cfg.world);
    b.Generate(cfg.world);
    const Terrain& t = a.GetTerrain();
    Check(t.Valid() && t.Columns() == 639 && t.Rows() == 639, "terrain grid covers the map (639 x 639 samples)");
    Check(std::fabs(t.AreaScale() - 2.0f) < 0.02f, "map area is twice the 14400^2 world");
    Check(t.WaterGrid() == b.GetTerrain().WaterGrid() && t.EdgeGrid() == b.GetTerrain().EdgeGrid() &&
              t.PathGrid() == b.GetTerrain().PathGrid() && t.FreeGrid() == b.GetTerrain().FreeGrid(),
          "same seed gives the same terrain");
    bool samePropsAB = a.Props().size() == b.Props().size();
    for (std::size_t i = 0; samePropsAB && i < a.Props().size(); ++i) {
        samePropsAB = a.Props()[i].kind == b.Props()[i].kind && a.Props()[i].position.x == b.Props()[i].position.x &&
                      a.Props()[i].position.y == b.Props()[i].position.y;
    }
    Check(samePropsAB, "same seed gives the same props");
    WorldConfig other = cfg.world;
    other.seed += 1;
    World c;
    c.Generate(other);
    Check(c.GetTerrain().WaterGrid() != t.WaterGrid(), "another seed gives another layout");

    // Spawn and Training Ground: dry, open, far from the edge.
    const Vector2 spawn = a.SpawnPoint();
    Check(t.Free(spawn) > 400.0f && t.Water(spawn) < -400.0f && t.Edge(spawn) > 2500.0f, "spawn is dry, open and central");
    Check(t.Free(a.TrainingCenter()) > cfg.world.training.radius && t.Water(a.TrainingCenter()) < -cfg.world.training.radius,
          "Training Ground stays dry and walkable");
    Check(a.BiomeAt(spawn) == Biome::VerdantForest, "spawn is in the Verdant Forest");

    // Map layout: the five other biomes around the forest (Phase 4A-2 builds them).
    const float out = cfg.world.terrain.verdantRadius * 1.45f;
    Check(a.BiomeAt(Add(spawn, {0.0f, -out})) == Biome::FrozenTundra, "north is Frozen Tundra");
    Check(a.BiomeAt(Add(spawn, {out, 0.0f})) == Biome::GoldenDunes, "east is Golden Dunes");
    Check(a.BiomeAt(Add(spawn, {-out, 0.0f})) == Biome::ShadowWoods, "west is Shadow Woods");
    Check(a.BiomeAt(Add(spawn, Scale(FromAngle(0.85f), out))) == Biome::AzureCoast, "south-east is Azure Coast");
    Check(a.BiomeAt(Add(spawn, Scale(FromAngle(2.45f), out))) == Biome::InfernoHighlands, "south-west is Inferno Highlands");

    // Water features.
    int verdantLakes = 0;
    for (const Terrain::Lake& l : t.Lakes()) verdantLakes += l.biome == Biome::VerdantForest ? 1 : 0;
    Check(verdantLakes == static_cast<int>(std::lround(static_cast<float>(cfg.world.terrain.lakeCount) * t.AreaScale())),
          "every Verdant lake found a place (count grows with the map)");
    Check(t.River().size() > 40, "the river is a long, smooth line");
    Check(static_cast<int>(t.Fords().size()) >= cfg.world.terrain.fordCount, "the river has its fords");
    bool fordsWalkable = true;
    for (const Terrain::Ford& f : t.Fords()) fordsWalkable = fordsWalkable && t.Free(f.center) > 40.0f;
    Check(fordsWalkable, "every ford can be walked across");
    for (const Terrain::Lake& l : t.Lakes()) {
        if (l.biome == Biome::VerdantForest) Check(t.Free(l.center) < 0.0f && t.Water(l.center) > 60.0f, "lake centres are deep water");
    }
    Check(Distance(spawn, t.Lakes()[0].center) < cfg.world.terrain.lakeMinSpawnDistance + 650.0f + 1.0f,
          "the first lake is close to the camp");

    // Props respect the terrain.
    int wetSolids = 0, outsideSolids = 0, wallInside = 0, onTrail = 0;
    for (const WorldProp& p : a.Props()) {
        if (IsSolidPlacement(p.kind)) {
            if (t.Water(p.position) > 0.0f) ++wetSolids;
            if (t.Edge(p.position) < 0.0f) ++outsideSolids;
            if (p.colliderRadius > 0.0f && p.kind != PropKind::Tree && t.Path(p.position) < 0.0f) ++onTrail;
        }
        if (p.kind == PropKind::WallTree && (t.Edge(p.position) > 41.0f || p.colliderRadius > 0.0f)) ++wallInside;
    }
    Check(wetSolids == 0, "no tree, rock, log or bush stands in water");
    Check(outsideSolids == 0, "no solid prop in the world border");
    Check(onTrail == 0, "rocks and logs stay off the trails");
    Check(wallInside == 0, "deep-forest canopies sit on the world border and have no collider");
    Check(a.CountOf(PropKind::WallTree) > 60, "the Shadow Woods border is lined with deep forest");
    Check(a.CountOf(PropKind::Reed) > 100 && a.CountOf(PropKind::LilyPad) > 30, "shores have reeds and lily pads");
    int nearWood = 0, nearStone = 0;
    for (const WorldProp& p : a.Props()) {
        const float d = Distance(p.position, spawn);
        if ((p.kind == PropKind::Tree || p.kind == PropKind::Log) && d < 1500.0f) ++nearWood;
        if (p.kind == PropKind::Rock && d < 1800.0f) ++nearStone;
    }
    Check(nearWood >= 12 && nearStone >= 5, "Wood and Stone near the camp (" + std::to_string(nearWood) + " / " +
                                                std::to_string(nearStone) + ")");
    Check(a.CountOf(PropKind::Tree) >= cfg.world.greenForest.trees.count * 9 / 10 &&
              a.CountOf(PropKind::Rock) >= cfg.world.greenForest.rocks.count * 9 / 10,
          "resource node counts kept (>= 90% of balance.json)");

    // Reachability: flood fill of the grid where the player fits, from the spawn.
    const int cols = t.Columns(), rows = t.Rows();
    const float cell = t.CellSize();
    const float playerRadius = cfg.player.radius;
    std::vector<std::uint8_t> seen(static_cast<std::size_t>(cols * rows), 0);
    std::vector<int> stack{static_cast<int>(spawn.y / cell) * cols + static_cast<int>(spawn.x / cell)};
    int walkable = 0, reached = 0;
    for (std::size_t i = 0; i < seen.size(); ++i) walkable += t.FreeGrid()[i] > playerRadius ? 1 : 0;
    while (!stack.empty()) {
        const int i = stack.back();
        stack.pop_back();
        if (seen[static_cast<std::size_t>(i)] || t.FreeGrid()[static_cast<std::size_t>(i)] <= playerRadius) continue;
        seen[static_cast<std::size_t>(i)] = 1;
        ++reached;
        const int x = i % cols, y = i / cols;
        if (x > 0) stack.push_back(i - 1);
        if (x + 1 < cols) stack.push_back(i + 1);
        if (y > 0) stack.push_back(i - cols);
        if (y + 1 < rows) stack.push_back(i + cols);
    }
    std::printf("  walkable cells %d, reached from the camp %d (%.1f%%)\n", walkable, reached,
                100.0 * reached / std::max(1, walkable));
    Check(reached >= walkable * 97 / 100, "almost all walkable ground is connected to the camp (fords work)");
    bool bothBanks = true;
    for (const Terrain::Ford& f : t.Fords()) {
        for (float side : {-1.0f, 1.0f}) {
            const Vector2 bank = Add(f.center, Scale(f.across, side * (f.halfWidth + 120.0f)));
            const int i = static_cast<int>(bank.y / cell) * cols + static_cast<int>(bank.x / cell);
            bool any = false;
            for (int dy = -2; dy <= 2; ++dy)
                for (int dx = -2; dx <= 2; ++dx) any = any || seen[static_cast<std::size_t>(i + dy * cols + dx)];
            bothBanks = bothBanks && any;
        }
    }
    Check(bothBanks, "both banks of every ford are reachable");

    // Terrain collision: deep water and the forest edge push the player out.
    CollisionSystem collision;
    Vector2 inLake = t.Lakes()[0].center;
    for (int i = 0; i < 6; ++i) collision.ResolveCircle(a, inLake, playerRadius);
    Check(t.Free(inLake) >= playerRadius - 1.0f, "a player dropped in a lake ends on the shore");
    Vector2 outside{spawn.x, 150.0f};  // inside the northern border band
    for (int i = 0; i < 12; ++i) collision.ResolveCircle(a, outside, playerRadius);
    Check(t.Free(outside) >= playerRadius - 1.0f, "the world border pushes the player back inside");
    Check(collision.Overlaps(a, t.Lakes()[0].center, playerRadius), "deep water counts as an obstacle for spawning checks");

    // Walking into the first lake from the camp never sinks into deep water.
    Vector2 pos = spawn;
    const Vector2 dir = Normalize(Sub(t.Lakes()[0].center, spawn));
    float worst = 0.0f;
    for (int frame = 0; frame < 60 * 20; ++frame) {
        pos = Add(pos, Scale(dir, 280.0f / 60.0f));
        collision.ResolveCircle(a, pos, playerRadius);
        worst = std::max(worst, playerRadius - t.Free(pos));
    }
    Check(worst < 1.5f, "walking into the lake slides along the shore");
}

void TestEnvironmentAudio() {
    std::printf("[Phase 4A environment sound]\n");
    const auto recipes = EnvironmentSoundRecipes();
    Check(recipes.size() == 14, "Verdant + biome beds, calls, discovery and biome-shift sounds");
    for (const auto& recipe : recipes) {
        for (int v = 0; v < recipe.variations; ++v) {
            sfx::Rng rng(static_cast<std::uint32_t>(std::hash<std::string>{}(recipe.name)) + 7919u * static_cast<unsigned>(v + 1));
            const auto samples = recipe.render(rng, v);
            bool finite = !samples.empty();
            double energy = 0.0;
            float peak = 0.0f;
            for (float sample : samples) {
                finite = finite && std::isfinite(sample);
                energy += static_cast<double>(sample) * sample;
                peak = std::max(peak, std::fabs(sample));
            }
            const double rms = std::sqrt(energy / std::max<std::size_t>(1, samples.size()));
            Check(finite && peak <= 0.96f && rms >= 0.01, std::string(recipe.name) + " variant " + std::to_string(v) +
                                                              " finite, unclipped, non-silent");
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Phase 4A-2: the five outer biomes, their water, scenery, the world border and exploration.
// ---------------------------------------------------------------------------------------------
void TestBiomes() {
    std::printf("[Phase 4A-2 biomes]\n");
    GameConfig cfg;
    Check(LoadGameConfig(Paths::Data("balance.json"), cfg), "balance.json loads");
    World world;
    world.Generate(cfg.world);
    const Terrain& t = world.GetTerrain();

    // Weights: every sample sums to 1; each biome owns a real share of the map.
    double share[6] = {0, 0, 0, 0, 0, 0};
    bool sums = true;
    for (std::size_t i = 0; i < t.FreeGrid().size(); i += 37) {
        float sum = 0.0f;
        for (int b = 0; b < 6; ++b) {
            const float w = t.RegionGrid(b)[i];
            sum += w;
            share[b] += w;
        }
        sums = sums && std::fabs(sum - 1.0f) < 0.01f;
    }
    Check(sums, "biome weights sum to 1 everywhere (smooth transitions)");
    for (int b = 0; b < 6; ++b) {
        Check(share[b] > 0.05 * (static_cast<double>(t.FreeGrid().size()) / 37.0),
              std::string(BiomeDisplayName(static_cast<Biome>(b))) + " covers at least 5% of the map");
    }

    // Landmarks: dry, open, inside their biome, at the end of a trail.
    for (int b = 1; b < 6; ++b) {
        const Biome biome = static_cast<Biome>(b);
        const Vector2 l = t.Landmark(biome);
        Check(t.BiomeWeight(l, biome) > 0.8f && t.Free(l) > 120.0f && t.Water(l) < -100.0f,
              std::string(BiomeDisplayName(biome)) + " landmark is dry open ground in its biome");
        Check(t.Path(l) < 10.0f, std::string(BiomeDisplayName(biome)) + " has a trail from the camp");
    }

    // Water of each biome behaves as designed.
    int frozen = 0, lava = 0, swamp = 0, oasis = 0;
    for (const Terrain::Lake& l : t.Lakes()) {
        switch (l.biome) {
            case Biome::FrozenTundra:
                ++frozen;
                Check(t.LiquidAt(l.center) == Terrain::Liquid::Ice && t.Free(l.center) < 0.0f,
                      "frozen lakes look like ice but block like water (R2: collision never changes on a shift)");
                break;
            case Biome::InfernoHighlands:
                ++lava;
                Check(t.LiquidAt(l.center) == Terrain::Liquid::Lava && t.Free(l.center) < 0.0f, "lava blocks the way");
                break;
            case Biome::ShadowWoods:
                ++swamp;
                Check(t.LiquidAt(l.center) == Terrain::Liquid::Swamp, "Shadow Woods pools are swamp water");
                break;
            case Biome::GoldenDunes:
                ++oasis;
                Check(t.LiquidAt(l.center) == Terrain::Liquid::Water && t.Free(l.center) < 0.0f, "oases are deep water");
                break;
            default: break;
        }
    }
    Check(frozen >= 2 && lava >= 3 && swamp >= 3 && oasis >= 1, "every outer biome has its own water");
    Check(!t.Islands().empty() && t.Islands().size() == t.Sandbars().size(), "the coast has islands, each with a sandbar");
    for (const Terrain::Lake& island : t.Islands()) {
        Check(t.Free(island.center) > cfg.player.radius && t.Water(island.center) < 0.0f, "islands are dry land you can walk on");
        int sea = 0;
        for (Vector2 dir : {Vector2{1.0f, 0.0f}, Vector2{-1.0f, 0.0f}, Vector2{0.0f, 1.0f}, Vector2{0.0f, -1.0f}}) {
            sea += t.LiquidAt(Add(island.center, Scale(dir, island.radius * 2.2f))) == Terrain::Liquid::Sea ? 1 : 0;
        }
        Check(sea >= 2, "islands sit in the sea");
    }
    const Vector2 corner{200.0f, 200.0f};
    Check(t.Edge(corner) < 0.0f && t.Free(corner) < 0.0f, "the world border closes the map corners");

    // Scenery: only in its own biome, solid pieces never in water, never in the border.
    int wrongBiome = 0, wet = 0, inBorder = 0;
    int perBiome[6] = {0, 0, 0, 0, 0, 0};
    for (const WorldProp& p : world.Props()) {
        if (p.kind != PropKind::Scenery) continue;
        const SceneryDef& def = Scenery(p.style);
        ++perBiome[static_cast<int>(def.biome)];
        if (t.BiomeWeight(p.position, def.biome) < 0.44f) ++wrongBiome;
        if (def.water == SceneryWater::Dry && t.Water(p.position) > 0.0f) ++wet;
        if (p.colliderRadius > 0.0f && t.Edge(p.position) < 0.0f) ++inBorder;
    }
    Check(wrongBiome == 0, "scenery grows only in its own biome");
    Check(wet == 0, "dry-land scenery never stands in water");
    Check(inBorder == 0, "no solid scenery inside the world border");
    for (int b = 1; b < 6; ++b) {
        Check(perBiome[b] > 300, std::string(BiomeDisplayName(static_cast<Biome>(b))) + " is furnished (" + std::to_string(perBiome[b]) + " pieces)");
    }
    Check(world.CountOf(PropKind::Tree) == static_cast<int>(static_cast<float>(cfg.world.greenForest.trees.count) * t.AreaScale() + 0.5f) &&
              world.CountOf(PropKind::Rock) == static_cast<int>(static_cast<float>(cfg.world.greenForest.rocks.count) * t.AreaScale() + 0.5f),
          "Verdant resource nodes keep their density on the bigger map");

    // Exploration: new run knows only the camp; walking into a biome discovers it.
    GameSession session;
    session.Init(cfg, EquipmentConfig::Defaults(), nullptr, world, nullptr);
    session.StartNewRun(world);
    Check(session.Discovered(Biome::VerdantForest) && !session.Discovered(Biome::FrozenTundra), "a new run knows only the Verdant Forest");
    const int revision = session.ExploredRevision();
    session.DevTeleport(t.Landmark(Biome::FrozenTundra), world);
    GameSession::FrameInput in;
    session.Update(1.0f / 60.0f, in, world);
    Check(session.Discovered(Biome::FrozenTundra), "reaching the Tundra discovers it");
    Check(session.ExploredRevision() > revision, "walking reveals the map");
    bool banner = false;
    for (const auto& n : session.Notifications().Items()) banner = banner || n.text.find("Frozen Tundra") != std::string::npos;
    Check(banner, "a discovery banner names the biome");
}

// ---------------------------------------------------------------------------------------------
// Phase 4A: Dynamic Biome Rotation (owner decisions R1-R8, 2026-11-29).
// ---------------------------------------------------------------------------------------------
void TestBiomeRotation() {
    std::printf("[Phase 4A biome rotation]\n");
    GameConfig cfg;
    Check(LoadGameConfig(Paths::Data("balance.json"), cfg), "balance.json loads with biomeRotation");
    Check(cfg.world.rotation.intervalSeconds == 720.0f && cfg.world.rotation.warningSeconds == 60.0f &&
              cfg.world.rotation.transitionSeconds >= 5.0f && cfg.world.rotation.transitionSeconds <= 8.0f,
          "default rotation: 12 min, 60 s warning, 5-8 s transition");
    World world;
    world.Generate(cfg.world);
    World twin;
    twin.Generate(cfg.world);
    const Terrain& t = world.GetTerrain();

    // Layouts: always all six biomes, Coast pinned to the sea, every other biome moves each shift.
    bool permutation = true, coastPinned = true, everyoneMoves = true, deterministic = true;
    Check(world.AssignmentFor(0) == IdentityAssignment(), "layout 0 is the original map");
    for (int k = 1; k <= 24; ++k) {
        const BiomeAssignment a = world.AssignmentFor(k);
        const BiomeAssignment prev = world.AssignmentFor(k - 1);
        int seen[6] = {0, 0, 0, 0, 0, 0};
        for (Biome b : a) ++seen[static_cast<int>(b)];
        for (int c : seen) permutation = permutation && c == 1;
        coastPinned = coastPinned && a[kCoastRegion] == Biome::AzureCoast;
        for (int r = 0; r < kRegionCount; ++r) {
            if (r != kCoastRegion) everyoneMoves = everyoneMoves && a[static_cast<std::size_t>(r)] != prev[static_cast<std::size_t>(r)];
        }
        deterministic = deterministic && a == twin.AssignmentFor(k);
    }
    Check(permutation, "every layout keeps all six biomes (no biome ever disappears)");
    Check(coastPinned, "Azure Coast stays with the sea (R1)");
    Check(everyoneMoves, "each shift moves every other biome to another region (R4)");
    Check(deterministic, "layouts follow the world seed");

    // Every layout: ecology in the right biome, protected areas clear, Wood and Stone near the camp.
    const std::vector<ClearCircle> areas = world.ProtectedAreas();
    for (int k = 1; k <= 3; ++k) {
        const BiomeAssignment a = world.AssignmentFor(k);
        const std::vector<WorldProp> eco =
            World::BuildEcology(world.Config(), t, world.SpawnPoint(), world.StaticProps(), areas, a, k);
        int wrong = 0, inProtected = 0, wet = 0, wood = 0, stone = 0;
        for (const WorldProp& p : eco) {
            const Biome own = p.kind == PropKind::Scenery    ? Scenery(p.style).biome
                              : p.kind == PropKind::WallTree ? Biome::ShadowWoods
                                                             : Biome::VerdantForest;
            if (t.BiomeWeightFor(p.position, own, a) < 0.44f) ++wrong;
            if (p.colliderRadius > 0.0f && t.Water(p.position) > 0.0f) ++wet;
            for (const ClearCircle& c : areas) {
                if (IsSolidProp(p) && Distance(p.position, c.center) < c.radius + p.radius * 0.5f) ++inProtected;
            }
            if (IsResourceProp(p) && Distance(p.position, world.SpawnPoint()) < 2200.0f) {
                const bool isStone = p.kind == PropKind::Rock || (p.kind == PropKind::Scenery && Scenery(p.style).resource == SceneryResource::Rock);
                (isStone ? stone : wood) += 1;
            }
        }
        const std::string tag = "layout " + std::to_string(k) + " (camp = " + BiomeDisplayName(a[0]) + ")";
        Check(wrong == 0, tag + ": every prop grows in its own biome");
        Check(inProtected == 0, tag + ": camp, Training Ground and landmarks stay clear");
        Check(wet == 0, tag + ": no obstacle in water");
        Check(wood >= 8 && stone >= 4, tag + ": Wood and Stone near the camp (" + std::to_string(wood) + " / " + std::to_string(stone) + ", R3)");
    }

    // A shift never changes collision, keeps old busy nodes, and never drops an obstacle on a player.
    const std::vector<float> freeBefore = t.FreeGrid();
    int nodeId = -1;
    for (int i = world.StaticCount(); i < static_cast<int>(world.Props().size()); ++i) {
        const WorldProp& p = world.Props()[static_cast<std::size_t>(i)];
        if (p.kind == PropKind::Tree) {
            nodeId = i;
            break;
        }
    }
    Check(nodeId >= 0, "the first layout has trees");
    const Vector2 nodePos = world.Props()[static_cast<std::size_t>(nodeId)].position;
    const BiomeAssignment next = world.AssignmentFor(1);
    world.BeginShift(World::BuildEcology(world.Config(), t, world.SpawnPoint(), world.StaticProps(), areas, next, 1), next);
    Check(t.Shifting() && t.BiomeWeight(world.SpawnPoint(), next[0]) < 0.01f, "a shift starts from the old layout");
    // Stand somewhere new obstacles may grow: nothing solid may appear under the player.
    const Vector2 stand = Add(world.SpawnPoint(), {1400.0f, -900.0f});
    auto busy = [nodeId](int id) { return id == nodeId; };
    for (int step = 0; step <= 20; ++step) {
        world.UpdateShift(static_cast<float>(step) / 20.0f, {{stand, 40.0f}}, nodePos, busy);
        if (step == 10) Check(t.ShiftProgress() > 0.45f && t.ShiftProgress() < 0.55f, "the shift advances with its progress");
    }
    Check(world.Props()[static_cast<std::size_t>(nodeId)].shift == PropShift::Lingering, "a tree being chopped next to the player lingers");
    std::vector<int> remap = world.EndShift();
    Check(t.FreeGrid() == freeBefore, "terrain collision is identical before and after a shift (R2)");
    Check(t.Assignment() == next && !t.Shifting(), "the new layout is in place after the shift");
    Check(remap.size() > static_cast<std::size_t>(nodeId) && remap[static_cast<std::size_t>(nodeId)] >= 0, "the lingering tree survived the shift");
    int blocking = 0;
    for (const WorldProp& p : world.Props()) {
        if (p.active && p.colliderRadius > 0.0f && Distance(p.position, stand) < p.colliderRadius + 40.0f) ++blocking;
    }
    Check(blocking == 0, "no new obstacle appeared on top of the player");
    const int lingerId = remap[static_cast<std::size_t>(nodeId)];
    remap = world.SettleShift({}, nodePos, [](int) { return false; });  // the player stopped chopping
    Check(!remap.empty() && remap[static_cast<std::size_t>(lingerId)] < 0, "the lingering tree goes once it is no longer used");
    for (int i = 0; i < 5 && !world.Settled(); ++i) world.SettleShift({}, world.SpawnPoint(), [](int) { return false; });
    Check(world.Settled(), "the world settles after a shift");

    // Full shift through the session: world time only, discovery/notifications, resources rebuilt.
    GameConfig quick = cfg;
    quick.world.rotation.intervalSeconds = 30.0f;
    quick.world.rotation.warningSeconds = 10.0f;
    quick.world.rotation.transitionSeconds = 2.0f;
    World w2;
    w2.Generate(quick.world);
    GameSession session;
    session.Init(quick, EquipmentConfig::Defaults(), nullptr, w2, nullptr);
    session.StartNewRun(w2);
    GameSession::FrameInput in;
    const float before = session.SecondsToShift();
    for (int i = 0; i < 120; ++i) session.Update(0.0f, in, w2);
    Check(session.SecondsToShift() == before, "the rotation timer only runs on world time");
    bool sawWarning = false, sawShifting = false, entering = false, warned = false;
    for (int i = 0; i < 60 * 34; ++i) {
        session.Update(1.0f / 60.0f, in, w2);
        sawWarning = sawWarning || session.RotationPhase() == GameSession::ShiftPhase::Warning;
        sawShifting = sawShifting || session.RotationPhase() == GameSession::ShiftPhase::Shifting;
        for (const auto& n : session.Notifications().Items()) {
            entering = entering || n.text.rfind("Entering ", 0) == 0;
            warned = warned || n.text.find("about to shift") != std::string::npos;
        }
    }
    Check(sawWarning && sawShifting, "calm -> warning -> shifting -> calm");
    Check(session.RotationIndex() == 1 && session.RotationPhase() == GameSession::ShiftPhase::Calm, "one shift happened");
    Check(w2.GetTerrain().Assignment() == w2.AssignmentFor(1), "the world shows layout 1");
    const int resourceProps = static_cast<int>(std::count_if(w2.Props().begin(), w2.Props().end(), IsResourceProp));
    Check(static_cast<int>(session.Resources().Nodes().size()) == resourceProps, "every resource prop of the new layout has its node");
    Check(warned && entering, "warning and 'Entering <biome>' banners");
    session.StartNewRun(w2);
    Check(session.RotationIndex() == 0 && w2.GetTerrain().Assignment() == IdentityAssignment(), "a new game starts from layout 0");
}

// ---------------------------------------------------------------------------
// Phase 4B: wildlife, rewards, Player Death & Respawn
// ---------------------------------------------------------------------------

const Unit* WildUnit(const GameSession& s, int id) {
    const Unit* u = s.Units().Get(id);
    return (u != nullptr && u->kind == UnitKind::Wild && u->alive) ? u : nullptr;
}

// A free Verdant spot away from the camp, the Training Ground and water (isolated AI checks).
Vector2 WildTestSpot(const World& world) {
    const Terrain& t = world.GetTerrain();
    const Vector2 camp = world.SpawnPoint();
    for (int i = 0; i < 64; ++i) {
        const float a = static_cast<float>(i) * 0.39f;
        for (float r : {1300.0f, 1700.0f, 2100.0f}) {
            const Vector2 p{camp.x + std::cos(a) * r, camp.y + std::sin(a) * r};
            bool open = t.Free(p) > 420.0f && world.BiomeAt(p) == Biome::VerdantForest &&
                        elymon::math::Distance(p, world.TrainingCenter()) > 900.0f;
            for (int k = 0; k < 16 && open; ++k) {  // no water nearby in any direction
                const float b = static_cast<float>(k) * 0.3927f;
                open = t.Free({p.x + std::cos(b) * 500.0f, p.y + std::sin(b) * 500.0f}) > 60.0f;
            }
            if (open) return p;
        }
    }
    return {camp.x + 1300.0f, camp.y};
}

void TestWildlife(PetDatabase& db) {
    using namespace elymon::math;
    std::printf("[Phase 4B wildlife]\n");
    WildlifeDatabase wdb;
    Check(wdb.Load(Paths::Data("wildlife.json")), "wildlife.json loads");
    Check(wdb.Species().size() == 27, "27 wild species are listed (24 + Bear, Tiger, Lion)");
    int enabled = 0, tameable = 0;
    int perBiomeSpecies[6] = {0, 0, 0, 0, 0, 0};
    bool artFiles = true, numbersSane = true;
    for (const WildSpecies& s : wdb.Species()) {
        tameable += s.tame.empty() ? 0 : 1;
        numbersSane = numbersSane && s.hp > 0.0f && s.exp > 0 && s.runSpeed >= s.speed && s.respawn >= 5.0f;
        if (!s.enabled) continue;
        ++enabled;
        ++perBiomeSpecies[static_cast<int>(s.biome)];
        for (const char* part : {"body", "head", "eye_open", "eye_closed", "eye_focus"}) {
            FILE* f = std::fopen((Paths::Assets() + "/svg/pets/" + s.art + "/a/" + part + ".svg").c_str(), "rb");
            artFiles = artFiles && f != nullptr;
            if (f != nullptr) std::fclose(f);
        }
    }
    Check(enabled == 27, "4B-2: all 27 species spawn");
    bool everyBiome = true;
    for (int b = 0; b < 6; ++b) everyBiome = everyBiome && perBiomeSpecies[b] >= 3;
    Check(everyBiome, "every biome has at least three species");
    bool wildForms = true;
    for (const WildSpecies& s : wdb.Species()) wildForms = wildForms && (s.tame.empty() || s.enabled);
    Check(wildForms, "the six tameable wild forms all live in the world");
    bool elitesRare = true, elitesTough = true;
    for (const char* id : {"bear", "tiger", "lion"}) {
        const WildSpecies* e = wdb.Find(id);
        elitesRare = elitesRare && e != nullptr && e->elite && e->perRegion < wdb.Find("wolf")->perRegion &&
                     e->perRegion < wdb.Find("wild_boar")->perRegion && e->respawn > wdb.Find("wolf")->respawn;
        elitesTough = elitesTough && e != nullptr && e->hp > 3.0f * wdb.Find("wolf")->hp && e->exp > 3 * wdb.Find("wolf")->exp;
    }
    Check(elitesRare, "Bear, Tiger and Lion are rarer than Wild Boar and Wolf");
    Check(elitesTough, "...and much tougher, with bigger rewards");
    Check(wdb.Find("tiger")->attack == WildAttack::Pounce, "the Tiger pounces");
    Check(artFiles, "every spawning species has its own SVG rig");
    Check(numbersSane, "species numbers are valid (HP, EXP, speeds, respawn)");
    Check(tameable == 6, "six wild forms of the six starter pets are marked tameable");
    Check(wdb.Find("wild_fox") != nullptr && wdb.Find("wild_fox")->tame == "red_fox", "Wild Fox awakens into the Red Fox (4E)");
    bool soundsOk = true;
    int recipes = 0;
    for (const SkillSoundRecipe& rec : WildlifeSoundRecipes()) {
        for (int v = 0; v < rec.variations; ++v) {
            sfx::Rng rng(1234u + static_cast<unsigned>(v));
            const sfx::Buffer buf = rec.render(rng, v);
            float peak = 0.0f;
            bool finite = true;
            for (float x : buf) {
                finite = finite && std::isfinite(x);
                peak = std::max(peak, std::fabs(x));
            }
            soundsOk = soundsOk && finite && peak > 0.05f && peak <= 1.0f && !buf.empty();
            ++recipes;
        }
    }
    Check(soundsOk && recipes >= 14, "wildlife / death sounds render clean, audible and unclipped");
    Check(wdb.Find("wolf") != nullptr && wdb.Find("wolf")->behavior == WildBehavior::Aggressive &&
              wdb.Find("wild_boar")->behavior == WildBehavior::Neutral && wdb.Find("rabbit")->behavior == WildBehavior::Passive,
          "behaviours: rabbit passive, boar neutral, wolf aggressive");

    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.SetWildlife(&wdb);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox");
    const WildlifeSystem& wl = session.Wildlife();
    const WildlifeRules& rules = wdb.Rules();
    const Terrain& t = world.GetTerrain();
    const Vector2 camp = world.SpawnPoint();

    // --- Spawning: nests in their biome's region, away from the camp, never in water ---
    const int alive = wl.AliveCount(session.Units());
    Check(alive >= 250 && alive <= 700, "a new run fills the nests of all six biomes (" + std::to_string(alive) + " animals)");
    bool inBiome = true, campClear = true, wolvesFar = true, dry = true;
    for (const WildlifeSystem::Nest& n : wl.Nests()) {
        const WildSpecies* s = wl.Species(n.species);
        inBiome = inBiome && t.Assignment()[static_cast<std::size_t>(n.region)] == s->biome && t.RegionWeight(n.center, n.region) >= 0.85f;
        campClear = campClear && Distance(n.center, camp) >= rules.campSafeRadius;
        if (s->behavior == WildBehavior::Aggressive) wolvesFar = wolvesFar && Distance(n.center, camp) >= rules.aggressiveCampDistance;
        if (s->elite) wolvesFar = wolvesFar && Distance(n.center, camp) >= rules.eliteCampDistance;
        dry = dry && t.Free(n.center) > 0.0f;
    }
    Check(inBiome, "every nest lies in a region that shows its species' biome");
    Check(campClear, "no nest inside the camp safe zone");
    Check(wolvesFar, "aggressive nests keep the larger distance from the camp, big beasts even more");
    int wolfNests = 0, beastNests = 0;
    for (const WildlifeSystem::Nest& n : wl.Nests()) {
        const std::string& id = wl.Species(n.species)->id;
        wolfNests += id == "wolf" ? 1 : 0;
        beastNests += (id == "bear" || id == "tiger") ? 1 : 0;
    }
    Check(beastNests >= 1 && beastNests < wolfNests, "big beasts have fewer nests than wolves (" + std::to_string(beastNests) + " vs " +
                                                        std::to_string(wolfNests) + ")");
    Check(dry, "no nest in water, lava or past the world border");

    // --- Level of detail: far animals sleep ---
    GameSession::FrameInput idle;
    Run(session, world, idle, 0.2f);
    bool farAsleep = true;
    int dormant = 0;
    for (const Unit& u : session.Units().Units()) {
        if (u.kind != UnitKind::Wild || !u.alive) continue;
        if (Distance(u.position, session.GetPlayer().Position()) > rules.lazyRange + 1.0f) farAsleep = farAsleep && u.dormant;
        dormant += u.dormant ? 1 : 0;
    }
    session.DevTeleport(world.GetTerrain().Landmark(Biome::FrozenTundra), world);
    Run(session, world, idle, 0.2f);
    int awake = 0;
    for (const Unit& u : session.Units().Units()) {
        if (u.kind == UnitKind::Wild && u.alive && Distance(u.position, session.GetPlayer().Position()) > rules.lazyRange + 1.0f) {
            awake += u.dormant ? 0 : 1;
        }
    }
    Check(farAsleep && awake == 0, "animals beyond the lazy range sleep (no AI cost)");

    // --- Isolated AI checks (no nests around) ---
    const Vector2 spot = WildTestSpot(world);
    session.DevClearWildlife();
    session.DevTeleport(spot, world);
    const Vector2 P = session.GetPlayer().Position();

    // Passive: the rabbit stays calm while the player walks up to it, and runs once attacked.
    const int rabbit = session.DevSpawnWild("rabbit", {P.x + 160.0f, P.y});
    GameSession::FrameInput walk;
    walk.move = {1.0f, 0.0f};
    walk.aimWorld = {P.x + 400.0f, P.y};
    Run(session, world, walk, 0.3f);
    const Unit* r = WildUnit(session, rabbit);
    Check(r != nullptr && r->wildState != WildState::Flee, "a rabbit does not run from a player walking up to it");
    const int deer = session.DevSpawnWild("deer", {P.x - 200.0f, P.y + 60.0f});
    Run(session, world, idle, 0.5f);
    const Unit* dr = WildUnit(session, deer);
    Check(dr != nullptr && dr->wildState != WildState::Flee, "...nor does a deer next to the player and the pet");
    session.DevDamageWild(rabbit, 5.0f, true);
    Run(session, world, idle, 0.1f);
    r = WildUnit(session, rabbit);
    Check(r != nullptr && r->wildState == WildState::Flee, "an attacked rabbit flees");
    const float gapBefore = r != nullptr ? Distance(r->position, session.GetPlayer().Position()) : 0.0f;
    Run(session, world, idle, 1.0f);
    r = WildUnit(session, rabbit);
    Check(r != nullptr && Distance(r->position, session.GetPlayer().Position()) > gapBefore + 100.0f, "...and outruns them");

    // Neutral: the boar ignores the player until hit, then fights back.
    session.DevClearWildlife();
    session.DevTeleport(spot, world);
    const int boar = session.DevSpawnWild("wild_boar", {P.x + 260.0f, P.y});
    Run(session, world, idle, 2.0f);
    const Unit* b = WildUnit(session, boar);
    Check(b != nullptr && b->wildState != WildState::Chase && b->wildState != WildState::Attack, "a calm boar leaves the player alone");
    const float hpBefore = session.GetPlayer().Hp();
    session.DevDamageWild(boar, 10.0f, true);
    Run(session, world, idle, 0.1f);
    b = WildUnit(session, boar);
    Check(b != nullptr && (b->wildState == WildState::Chase || b->wildState == WildState::Attack) && b->threat == 1,
          "a hit boar turns on the player");
    bool telegraphed = false;
    for (float time = 0.0f; time < 6.0f && session.GetPlayer().Hp() >= hpBefore; time += kStep) {
        Run(session, world, idle, kStep);
        if (const Unit* u = WildUnit(session, boar)) telegraphed = telegraphed || u->windup > 0.0f;
    }
    Check(session.GetPlayer().Hp() < hpBefore, "the boar's attack hurts the player");
    Check(telegraphed, "attacks wind up first (telegraph)");
    // Leash: the player runs far away, the boar gives up and heals on its way home.
    session.DevTeleport({P.x - 1500.0f, P.y}, world);
    Run(session, world, idle, 3.0f);
    b = WildUnit(session, boar);
    Check(b != nullptr && b->threat == 0 && b->wildState != WildState::Chase, "past its leash / reach the boar gives up");
    Run(session, world, idle, 4.0f);
    b = WildUnit(session, boar);
    Check(b != nullptr && b->hp > b->maxHp - 10.0f + 0.01f, "...and recovers on the way home");

    // Aggressive: a wolf hunts the player outside the camp, never inside it.
    session.DevClearWildlife();
    session.DevTeleport(spot, world);
    session.GetPlayer().Heal(1000.0f);
    const int wolf = session.DevSpawnWild("wolf", {P.x + 300.0f, P.y + 40.0f});
    Run(session, world, idle, 0.5f);
    const Unit* w = WildUnit(session, wolf);
    Check(w != nullptr && (w->wildState == WildState::Chase || w->wildState == WildState::Attack), "a wolf chases a player it sees");
    session.DevClearWildlife();
    session.DevTeleport(camp, world);
    const Vector2 c = session.GetPlayer().Position();
    const int campWolf = session.DevSpawnWild("wolf", {c.x + 300.0f, c.y});
    Run(session, world, idle, 1.5f);
    w = WildUnit(session, campWolf);
    Check(w != nullptr && w->wildState != WildState::Chase && w->wildState != WildState::Attack, "the camp is safe from aggressive animals");

    // Ranged: the Cinder Toad spits embers from a distance, the Spider's web slows.
    session.DevClearWildlife();
    session.DevTeleport(spot, world);
    session.GetPlayer().Heal(1000.0f);
    const int toad = session.DevSpawnWild("cinder_toad", {P.x + 280.0f, P.y});
    bool shot = false, kept = true;
    const float hpToad = session.GetPlayer().Hp() + session.ActivePet().Hp();
    for (float time = 0.0f; time < 6.0f; time += kStep) {
        Run(session, world, idle, kStep);
        shot = shot || !session.Wildlife().Shots().empty();
        if (const Unit* tu = WildUnit(session, toad); tu != nullptr && time > 2.0f) {
            kept = kept && Distance(tu->position, session.GetPlayer().Position()) > 120.0f;
        }
    }
    Check(shot, "a Cinder Toad spits from range");
    Check(session.GetPlayer().Hp() + session.ActivePet().Hp() < hpToad, "...and the ember glob hurts (player or the pet in its way)");
    Check(kept, "shooters keep their distance instead of closing in");
    session.DevClearWildlife();
    session.Respawn(world);
    session.DevTeleport(spot, world);
    session.GetPlayer().Heal(1000.0f);
    session.DevSpawnWild("spider", {P.x + 260.0f, P.y + 30.0f});
    bool slowed = false;
    for (float time = 0.0f; time < 6.0f && !slowed; time += kStep) {
        Run(session, world, idle, kStep);
        slowed = session.GetPlayer().Status().Has(StatusType::Chill) || session.ActivePet().status.Has(StatusType::Chill);
    }
    Check(slowed, "a Spider's web slows whoever it hits");

    // --- Rewards: kill EXP 100 % or assist 60 %, never both; Gold; player EXP ---
    session.DevClearWildlife();
    session.DevTeleport(spot, world);
    Pet& pet = session.ActivePet();
    const int petExp0 = pet.Experience();
    const int gold0 = session.GetPlayer().Items().gold;
    const int playerExp0 = session.GetPlayer().Experience();
    const int r1 = session.DevSpawnWild("rabbit", {P.x + 400.0f, P.y + 300.0f});
    session.DevDamageWild(r1, 9999.0f, false);  // the pet's kill
    const int killExp = static_cast<int>(std::lround(15.0f * rules.petKillExp));
    const int assistExp = static_cast<int>(std::lround(15.0f * rules.petAssistExp));
    Check(rules.playerKillExp == 2.0f && rules.petKillExp == 2.5f && rules.petAssistExp == 1.5f,
          "faster pacing: player 200 %, pet kill 250 %, pet assist 150 % of the animal's EXP");
    Check(pet.Experience() == petExp0 + killExp, "pet kill: 250 % EXP (+" + std::to_string(killExp) + ")");
    Check(session.GetPlayer().Items().gold == gold0 + 1, "kill gives the species' Gold (+1)");
    Check(session.GetPlayer().Experience() == playerExp0 + 30, "kill gives the player 200 % of the species' EXP (+30)");
    const int r2 = session.DevSpawnWild("rabbit", {P.x + 400.0f, P.y + 300.0f});
    session.DevDamageWild(r2, 5.0f, false);     // the pet helps...
    session.DevDamageWild(r2, 9999.0f, true);   // ...the player finishes it
    Check(pet.Experience() == petExp0 + killExp + assistExp, "assist: 150 % EXP (+" + std::to_string(assistExp) + "), not kill EXP as well");
    const int r3 = session.DevSpawnWild("rabbit", {P.x + 400.0f, P.y + 300.0f});
    Run(session, world, idle, 11.0f);  // assist window long gone
    session.DevDamageWild(r3, 9999.0f, true);
    Check(pet.Experience() == petExp0 + killExp + assistExp, "no pet EXP for a kill it had no part in");

    // --- Player death: penalty once, Death Screen data, respawn at camp ---
    session.DevClearWildlife();
    session.DevGrantResources(100);
    session.Craft(ToolKind::Axe);
    session.DevAddLevels(5, world);
    const int petLevel = pet.Level();
    const int levelBefore = session.GetPlayer().Level();
    session.GetPlayer().TakeDamage(1.0e6f);  // non-lethal (sparring dummy) stops at 1 HP
    Check(session.GetPlayer().Hp() >= 1.0f && !session.GetPlayer().IsDead(), "non-lethal damage never kills");
    session.GetPlayer().TakeDamage(1.0e6f, true);
    Tap(session, world, idle);
    Check(session.PlayerDead(), "lethal damage at 0 HP kills the player");
    const GameSession::DeathReport& d = session.LastDeath();
    Check(d.level == levelBefore && d.items.Count(ItemId::Wood) >= 1 && d.tools.size() == 1, "the Death Screen lists what was lost");
    const Player& pl = session.GetPlayer();
    Check(pl.Level() == 1 && pl.Experience() == 0, "death: Player Level 1, EXP 0");
    Check(pl.Items().Count(ItemId::Wood) == 0 && pl.Items().Count(ItemId::Stone) == 0 && pl.Items().gold == 0 && pl.Items().Count(ItemId::Apple) == 0 &&
              pl.Items().Count(ItemId::ElementalShard) == 0,
          "death: inventory and Gold lost");
    Check(!session.Equipment().Owns(ToolKind::Axe), "death: crafted tools lost");
    Check(session.Equipment().OwnsItem(HeldItem::Feeder), "the Apple Crossbow (starter item) stays");
    Check(pet.Level() == petLevel, "the pet keeps its level");
    const float shiftBefore = session.SecondsToShift();
    Run(session, world, idle, 2.0f);
    session.DevKillPlayer();
    Check(session.Deaths() == 1 && session.SecondsToShift() == shiftBefore, "dead: the world waits, the penalty is applied once");
    session.Respawn(world);
    Check(!session.PlayerDead() && session.GetPlayer().IsFullHealth(), "respawn: alive with full HP");
    Check(Distance(session.GetPlayer().Position(), camp) < 200.0f, "respawn: at the camp");
    Check(session.RespawnProtection() > 4.9f, "respawn protection starts (aggressive animals ignore the player)");
    Check(session.Equipment().SelectedItem() == HeldItem::Hands, "respawn: bare hands selected");

    // --- Biome rotation: animals of a biome that left a region go away, the new biome fills in ---
    GameSession rot;
    World world2;
    world2.Generate(cfg.world);
    rot.SetWildlife(&wdb);
    rot.Init(cfg, EquipmentConfig::Defaults(), &db, world2, nullptr);
    rot.StartNewRun(world2, "red_fox");
    rot.DevForceShift(world2);
    Run(rot, world2, idle, cfg.world.rotation.transitionSeconds + 0.5f);
    const Terrain& t2 = world2.GetTerrain();
    bool nestsMatch = true;
    int strays = 0;
    for (const WildlifeSystem::Nest& n : rot.Wildlife().Nests()) {
        const bool matches = t2.Assignment()[static_cast<std::size_t>(n.region)] == rot.Wildlife().Species(n.species)->biome;
        if (!n.retired) nestsMatch = nestsMatch && matches;
    }
    for (const Unit& u : rot.Units().Units()) {
        if (u.kind != UnitKind::Wild || !u.alive || u.nest < 0) continue;
        const WildlifeSystem::Nest& n = rot.Wildlife().Nests()[static_cast<std::size_t>(u.nest)];
        if (n.retired && u.wildState != WildState::Leaving && u.wildState != WildState::Chase && u.wildState != WildState::Attack) ++strays;
    }
    Check(nestsMatch, "after a shift every active nest matches its region's new biome");
    Check(strays == 0, "animals of a biome that moved away are leaving (or finishing a fight)");
    Run(rot, world2, idle, 3.0f);
    int leftovers = 0;
    for (const Unit& u : rot.Units().Units()) {
        if (u.kind == UnitKind::Wild && u.alive && u.nest >= 0 && rot.Wildlife().Nests()[static_cast<std::size_t>(u.nest)].retired) ++leftovers;
    }
    Check(leftovers == 0, "...and are gone a few seconds later (out of sight or a soft poof)");
    Run(rot, world2, idle, 32.0f);
    int newcomers = 0;
    for (const Unit& u : rot.Units().Units()) newcomers += (u.kind == UnitKind::Wild && u.alive) ? 1 : 0;
    Check(newcomers >= 30, "the biome's new home fills up out of sight (" + std::to_string(newcomers) + " animals)");
}

// ---------------------------------------------------------------------------
// Phase 4C-1: items, inventory, hotbar, loot bags, food, Bow and Arrows
// ---------------------------------------------------------------------------
void TestInventory(PetDatabase& db) {
    using namespace elymon::math;
    std::printf("[Phase 4C-1 inventory and items]\n");
    // --- The container ---
    Inventory inv;
    Check(Inventory::kSlots == 33 && Inventory::kHotbar == 9, "one 33-slot container: hotbar 0-8 + backpack 9-32");
    Check(inv.Add(ItemId::Sword, 1) == 0 && inv.Slot(0).id == ItemId::Sword, "a crafted Sword goes to its home slot (key 1)");
    inv.Add(ItemId::AppleCrossbow, 1);
    Check(inv.Slot(5).id == ItemId::AppleCrossbow, "the Apple Crossbow sits on key 6 as before");
    inv.Add(ItemId::Apple, 3);
    Check(inv.Slot(4).id == ItemId::Apple && inv.Count(ItemId::Apple) == 3, "Apples land on key 5");
    inv.Add(ItemId::Wood, 1500);
    Check(inv.Slot(9).id == ItemId::Wood && inv.Slot(9).count == 999 && inv.Slot(10).count == 501 && inv.Count(ItemId::Wood) == 1500,
          "materials go to the backpack in stacks of 999");
    Check(inv.Remove(ItemId::Wood, 600) == 600 && inv.Count(ItemId::Wood) == 900, "removing takes from the stacks");
    inv.Add(ItemId::Meat, 3);
    Check(inv.Slot(7).id == ItemId::Meat, "food prefers a free hotbar slot (key 8)");
    inv.Move(7, 20);
    Check(inv.Slot(7).Empty() && inv.Slot(20).id == ItemId::Meat, "drag: move to an empty slot");
    inv.Add(ItemId::Meat, 2);
    inv.Move(7, 20);
    Check(inv.Slot(20).count == 5, "drag onto the same item merges");
    inv.Move(20, 0);
    Check(inv.Slot(0).id == ItemId::Meat && inv.Slot(20).id == ItemId::Sword, "drag onto another item swaps");
    inv.Move(20, 0);
    Check(inv.QuickMove(9) && inv.Count(ItemId::Wood) == 900, "Shift-click moves a stack between backpack and hotbar");
    const int splitTo = inv.Split(4);
    Check(splitTo >= 0 && inv.Slot(4).count == 2 && inv.Slot(splitTo).count == 1, "right click splits a stack in half");
    Inventory messy;
    messy.Slot(20) = ItemStack{ItemId::Wood, 5};
    messy.Slot(12) = ItemStack{ItemId::Wood, 7};
    messy.Slot(15) = ItemStack{ItemId::Stone, 3};
    messy.Slot(30) = ItemStack{ItemId::Hide, 2};
    messy.SortBackpack();
    Check(messy.Slot(9).id == ItemId::Wood && messy.Slot(9).count == 12 && messy.Slot(10).id == ItemId::Stone &&
              messy.Slot(11).id == ItemId::Hide && messy.Slot(12).Empty(),
          "Sort merges backpack stacks and groups them by kind");
    Inventory full;
    for (int i = 0; i < Inventory::kSlots; ++i) full.Add(ItemId::Hide, 99);
    Check(full.Full() && full.Add(ItemId::Stone, 10) == 10, "a full inventory refuses (the session drops a bag instead)");
    Check(ItemFromKey("silk") == ItemId::Silk && GetItemInfo(ItemId::Arrow).stack == 99, "item table: keys and stack sizes");

    // --- In a run ---
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    World world;
    world.Generate(cfg.world);
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    GameSession session;
    session.SetWildlife(&wdb);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox");
    session.DevClearWildlife();
    Player& player = session.GetPlayer();
    GameSession::FrameInput idle;
    Check(player.Items().Slot(5).id == ItemId::AppleCrossbow && session.SelectedSlot() == 3 &&
              session.Equipment().SelectedItem() == HeldItem::Hands,
          "new run: Apple Crossbow on key 6, empty key 4 in hand (bare hands)");
    GameSession::FrameInput key1 = idle;
    key1.selectItem = 0;
    Tap(session, world, key1);
    Check(session.SelectedSlot() == 3, "key 1 before crafting a Sword: locked hint, hands stay");
    player.Items().Set(ItemId::Wood, 30);
    session.Craft(ToolKind::Axe);
    Check(player.Items().Slot(1).id == ItemId::Axe && session.SelectedSlot() == 1 && session.Equipment().Selected() == ToolKind::Axe,
          "a crafted Axe lands on key 2 and goes into the hand");
    GameSession::FrameInput key9 = idle;
    key9.selectItem = 8;
    Tap(session, world, key9);
    Check(session.SelectedSlot() == 8 && session.Equipment().SelectedItem() == HeldItem::Hands, "key 9 selects slot 9 (empty: hands)");

    // Food.
    player.Items().Add(ItemId::Meat, 2);
    player.TakeDamage(60.0f);
    const float hp0 = player.Hp();
    int meatSlot = -1;
    for (int i = 0; i < Inventory::kHotbar; ++i) {
        if (player.Items().Slot(i).id == ItemId::Meat) meatSlot = i;
    }
    GameSession::FrameInput eat = idle;
    eat.selectItem = meatSlot;
    Tap(session, world, eat);
    eat.selectItem = -1;
    eat.usePressed = true;
    Tap(session, world, eat);
    Check(meatSlot >= 0 && player.Hp() > hp0 + 20.0f && player.Items().Count(ItemId::Meat) == 1, "eating Meat heals and uses one");

    // Loot bags (Q6).
    while (!player.Items().Full()) player.Items().Add(ItemId::Shell, 99);
    const Vector2 here = player.Position();
    session.GiveItem(ItemId::Fang, 4, {here.x + 600.0f, here.y});
    Check(session.Bags().size() == 1 && session.Bags()[0].items.size() == 1 && session.Bags()[0].items[0].count == 4,
          "inventory full: the rest drops as a bag (nothing lost)");
    player.Items().Remove(ItemId::Shell, 99 * 4);
    session.DevTeleport({here.x + 600.0f, here.y}, world);
    Run(session, world, idle, 1.5f);
    Check(session.Bags().empty() && player.Items().Count(ItemId::Fang) == 4, "walking over the bag picks it up");
    while (!player.Items().Full()) player.Items().Add(ItemId::Shell, 99);
    session.GiveItem(ItemId::Silk, 1, {here.x + 2000.0f, here.y});
    Run(session, world, idle, cfg.items.bagLifetime + 1.0f);
    Check(session.Bags().empty(), "a bag nobody picks up disappears after its lifetime");
    player.Items().Remove(ItemId::Shell, 99 * 33);

    // Bow and Arrows.
    session.DevTeleport(here, world);
    player.Items().Set(ItemId::Wood, 200);
    player.Items().Set(ItemId::Stone, 50);
    Check(session.CraftItem(ItemId::Bow) == CraftResult::LevelTooLow, "the Bow needs Level 5");
    session.DevAddLevels(4, world);
    Check(session.CraftItem(ItemId::Bow) == CraftResult::Crafted && player.Items().Slot(6).id == ItemId::Bow, "Bow crafted, on key 7");
    Check(player.Items().Count(ItemId::Wood) == 200 - cfg.items.bowWood && player.Items().Count(ItemId::Stone) == 50 - cfg.items.bowStone,
          "the Bow costs its Wood and Stone");
    Check(session.CraftItem(ItemId::Bow) == CraftResult::AlreadyOwned, "only one Bow");
    Check(session.CraftItem(ItemId::Arrow) == CraftResult::Crafted && player.Items().Count(ItemId::Arrow) == cfg.items.arrowYield,
          "one craft makes a bundle of Arrows");
    GameSession::FrameInput key7 = idle;
    key7.selectItem = 6;
    Tap(session, world, key7);
    Check(session.Equipment().SelectedItem() == HeldItem::Bow, "key 7: the Bow in hand");
    const Vector2 p = player.Position();
    const int rabbit = session.DevSpawnWild("rabbit", {p.x + 300.0f, p.y});
    GameSession::FrameInput draw = idle;
    draw.useHeld = true;
    draw.aimWorld = {p.x + 300.0f, p.y};
    for (float t = 0.0f; t < cfg.items.bowDrawTime + 0.1f; t += kStep) session.Update(kStep, draw, world);
    Check(session.BowDraw() >= 1.0f, "holding the button draws the bow to full");
    GameSession::FrameInput release = idle;
    release.aimWorld = draw.aimWorld;
    Tap(session, world, release);
    Check(session.Arrows().size() == 1 && player.Items().Count(ItemId::Arrow) == cfg.items.arrowYield - 1, "release: one Arrow flies");
    const Unit* r0 = session.Units().Get(rabbit);
    const float rabbitHp = r0 != nullptr ? r0->hp : 0.0f;
    Run(session, world, release, 0.6f);
    const Unit* r1 = session.Units().Get(rabbit);
    Check(r1 != nullptr && (!r1->alive || r1->hp < rabbitHp), "the Arrow hits the animal");
    player.Items().Remove(ItemId::Arrow, 99);
    for (float t = 0.0f; t < 0.5f; t += kStep) session.Update(kStep, draw, world);
    Check(session.BowDraw() == 0.0f, "no Arrows: the bow does not draw");

    // Drops.
    session.DevClearWildlife();
    const int deer = session.DevSpawnWild("deer", {p.x + 300.0f, p.y + 200.0f});
    const int meatBefore = player.Items().Count(ItemId::Meat);
    session.DevDamageWild(deer, 9999.0f, true);
    Check(player.Items().Count(ItemId::Meat) >= meatBefore + 1, "a defeated Deer leaves Meat");
    bool allDrops = true;
    for (const WildSpecies& s : wdb.Species()) allDrops = allDrops && !s.drops.empty();
    Check(allDrops && wdb.Errors().empty(), "every species has a drop table of known items");

    // Death keeps only the starter item.
    session.DevKillPlayer();
    Check(player.Items().Count(ItemId::Bow) == 0 && player.Items().Count(ItemId::Wood) == 0 && player.Items().Slot(5).id == ItemId::AppleCrossbow,
          "death: the Bow and every item are lost, the Apple Crossbow comes back");
    session.Respawn(world);
    Check(session.SelectedSlot() == 3 && session.Equipment().SelectedItem() == HeldItem::Hands, "respawn: bare hands");
}

void TestBuildings(PetDatabase& db) {
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    Check(LoadBuildingsConfig(Paths::Data("buildings.json"), cfg.buildings), "load building recipes and rules");
    World world;
    world.Generate(cfg.world);
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    GameSession session;
    session.SetWildlife(&wdb);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.DevClearWildlife();
    auto& player = session.GetPlayer();
    auto& inv = player.Items();
    const Vector2 home = world.SpawnPoint();
    const Vector2 chestPoint = Add(home,{92,0});
    Check(!session.PlaceBuilding(world,BuildingKind::Chest,chestPoint), "building requires resources");
    session.DevGrantResources(500);
    const int wood = inv.Count(ItemId::Wood);
    Check(!session.PlaceBuilding(world,BuildingKind::Wall,home) && inv.Count(ItemId::Wood)==wood,
          "invalid placement never spends materials or blocks respawn");
    Check(session.PlaceBuilding(world,BuildingKind::Chest,chestPoint), "place a chest on dry ground");
    if (world.Buildings().empty()) return;
    const int chest = world.Buildings().front().id;
    Check(session.NearbyChest(world)==chest && inv.Count(ItemId::Wood)==wood-40, "nearby chest has an ID and exact recipe cost");
    Check(!session.PlaceBuilding(world,BuildingKind::Spike,chestPoint), "cannot overlap a chest");
    inv.Slot(14) = {ItemId::Feather,12};
    session.TransferChest(world,chest,true,14);
    Check(inv.Slot(14).Empty() && world.FindBuilding(chest)->contents[0].count==12,"deposit into chest");
    session.TransferChest(world,chest,false,0);
    Check(inv.Count(ItemId::Feather)==12 && world.FindBuilding(chest)->contents[0].Empty(),"withdraw the same stack");
    for (auto& stack : world.Buildings()[0].contents) stack = {ItemId::Feather,GetItemInfo(ItemId::Feather).stack};
    inv.Slot(14) = {ItemId::Stone,8};
    session.TransferChest(world,chest,true,14);
    Check(inv.Slot(14).count==8,"a full chest leaves the source intact");
    world.Buildings()[0].contents = {};
    session.TransferChest(world,chest,true,14);
    session.DevForceShift(world);
    Run(session,world,{},7);
    Check(world.FindBuilding(chest) && world.FindBuilding(chest)->contents[0].count==8 &&
          world.FindBuilding(chest)->hp==200, "rotation preserves the chest, HP and contents");
    session.DevKillPlayer();
    session.Respawn(world);
    Check(world.FindBuilding(chest)->contents[0].count==8 && !inv.Has(ItemId::Stone), "chest survives death with all stored items");
    Check(session.RemoveBuilding(world,chest) && inv.Count(ItemId::Wood)==20 && inv.Count(ItemId::Stone)==5 &&
          !world.FindBuilding(chest) && !session.Bags().empty() && session.Bags().back().items[0].count==8,
          "removal gives half materials and spills stored items once");
    Check(!session.RemoveBuilding(world,chest), "a second removal gives no refund");
    session.DevGrantResources(500);
    Check(session.PlaceBuilding(world,BuildingKind::Windmill,chestPoint),"build a windmill");
    if (world.Buildings().empty()) return;
    world.Buildings().front().millSeconds = 59.99f;
    const int gold = inv.gold;
    session.Update(0,{},world);
    Check(inv.gold==gold,"stopped game time produces no gold");
    session.Update(0.02f,{},world);
    Check(inv.gold==gold+6 && world.Buildings().front().millSeconds<0.02f,"mill pays once and carries the remainder");
    CollisionSystem collision;
    Check(collision.Overlaps(world,chestPoint,12),"solid building blocks movement");
    session.RemoveBuilding(world,world.Buildings()[0].id);
    Check(session.PlaceBuilding(world,BuildingKind::Spike,chestPoint) && !collision.Overlaps(world,chestPoint,12),
          "spikes are a walkable trap");
    const int animal = session.DevSpawnWild("rabbit",chestPoint);
    const Unit* rabbit = session.Units().Get(animal);
    if (!rabbit) { Check(false,"spawn spike target"); return; }
    const float fullHp = rabbit->hp;
    Tap(session,world,{});
    const float hitHp = rabbit->hp;
    Tap(session,world,{});
    Check(hitHp<fullHp && rabbit->hp==hitHp,"spikes hit wildlife with a per-animal cooldown");
    session.DevClearWildlife();
    session.RemoveBuilding(world,world.Buildings()[0].id);
    session.PlaceBuilding(world,BuildingKind::Chest,chestPoint);
    if (world.Buildings().empty()) return;
    auto& fragile = world.Buildings()[0];
    fragile.hp = 1;
    fragile.contents[0] = {ItemId::Ember,3};
    const auto bagCount = session.Bags().size();
    session.DevSpawnWild("wolf",chestPoint);
    Run(session,world,{},0.2f);
    Check(!world.Buildings().empty() && world.Buildings()[0].hp==1,"building bite winds up before dealing damage");
    Run(session,world,{},0.3f);
    Check(world.Buildings().empty() && session.Bags().size()==bagCount+1 &&
          session.Bags().back().items[0].id==ItemId::Ember,"aggressive wildlife breaks a chest and spills its contents");
    session.DevClearWildlife();
    Check(session.PlaceBuilding(world,BuildingKind::Wall,chestPoint), "build a wall in the cleared space");
    session.StartNewRun(world);
    Check(world.Buildings().empty() && session.Bags().empty(),"new game clears structures and dropped contents");
}

// Demo Save System (Phase 4C-3): SaveManager file handling + GameSession capture / restore.
int TotalItems(const GameSession& s, const World& w, ItemId id) {
    int n = s.GetPlayer().Items().Count(id);
    for (const Building& b : w.Buildings())
        for (const ItemStack& st : b.contents) n += st.id == id ? st.count : 0;
    for (const auto& bag : s.Bags())
        for (const ItemStack& st : bag.items) n += st.id == id ? st.count : 0;
    return n;
}

std::string ReadAll(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void WriteAll(const std::filesystem::path& p, const std::string& text) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << text;
}

void TestSaveSystem(PetDatabase& db) {
    std::printf("[SaveSystem]\n");
    namespace fs = std::filesystem;
    using nlohmann::json;
    const fs::path dir = fs::temp_directory_path() / "elymon_save_tests";
    std::error_code ec;
    fs::remove_all(dir, ec);

    // --- SaveManager: envelope, atomic write, backup, damaged / incompatible files ---
    SaveManager saves(dir);
    Check(!saves.HasSave() && saves.Load().status == SaveManager::LoadStatus::Missing, "no save at first");
    json first{{"value", 1}};
    Check(saves.Write(first) && saves.HasSave(), "write a save");
    Check(!fs::exists(dir / "slot1.json.tmp") && !fs::exists(dir / "slot1.json.bak"), "no temp file left; no backup of nothing");
    Check(saves.Write(json{{"value", 2}}) && fs::exists(saves.BackupPath()), "second write keeps the previous save as backup");
    SaveManager::LoadResult loaded = saves.Load();
    Check(loaded.status == SaveManager::LoadStatus::Ok && loaded.data["value"] == 2, "load the newest save");
    std::string text = ReadAll(saves.SavePath());
    const std::size_t at = text.find("\"value\": 2");
    if (at != std::string::npos) text[at + 9] = '7';  // a value edited / damaged on disk
    WriteAll(saves.SavePath(), text);
    loaded = saves.Load();
    Check(loaded.status == SaveManager::LoadStatus::RestoredFromBackup && loaded.data["value"] == 1 && !loaded.message.empty(),
          "checksum catches a damaged save; the last good backup loads");
    Check(fs::exists(dir / "slot1.corrupt.json") && !fs::exists(saves.SavePath()), "the damaged file is kept aside, not deleted");
    Check(saves.Write(json{{"value", 3}}) && saves.Load().data["value"] == 3 && ReadAll(saves.BackupPath()).find("\"value\": 1") != std::string::npos,
          "after a damaged main file the valid backup is not overwritten by nothing");
    WriteAll(saves.SavePath(), "{\"format\":\"elymon-save\",\"version\":99,\"checksum\":\"0\",\"data\":{}}");
    std::string detail;
    Check(SaveManager::Validate(ReadAll(saves.SavePath()), nullptr, &detail) == SaveManager::LoadStatus::Incompatible,
          "a newer save version is reported as incompatible");
    loaded = saves.Load();
    Check(loaded.status == SaveManager::LoadStatus::RestoredFromBackup && fs::exists(dir / "slot1.incompatible.json"),
          "incompatible save moved aside, backup used");
    fs::remove(saves.BackupPath(), ec);
    WriteAll(saves.SavePath(), "{ not json");
    loaded = saves.Load();
    Check(loaded.status == SaveManager::LoadStatus::Corrupt && !loaded.Loaded() && !saves.HasSave(),
          "garbage with no backup: reported, nothing loads");
    Check(SaveManager::Validate(SaveManager::Envelope(json{{"a", 0.1f}, {"b", std::vector<int>{1, 2}}}), nullptr, nullptr) ==
              SaveManager::LoadStatus::Ok, "floats round-trip through the checksum");
    fs::remove_all(dir, ec);

    // --- A full run: progress, items, pet, buildings, chest, windmill, bags, rotation, fog ---
    GameConfig cfg;
    LoadGameConfig(Paths::Data("balance.json"), cfg);
    LoadBuildingsConfig(Paths::Data("buildings.json"), cfg.buildings);
    WildlifeDatabase wdb;
    wdb.Load(Paths::Data("wildlife.json"));
    World world;
    world.Generate(cfg.world);
    GameSession session;
    session.SetWildlife(&wdb);
    session.Init(cfg, EquipmentConfig::Defaults(), &db, world, nullptr);
    session.StartNewRun(world, "red_fox", "Tester");
    session.DevClearWildlife();
    session.DevAddLevels(5, world);
    session.DevAddPetLevels(11);
    session.UpgradeSkill(SkillSlot::Q);
    session.UpgradeSkill(SkillSlot::E);
    session.ActivePet().AddExperience(17);
    session.GetPlayer().AddExperience(23);
    session.DevGrantResources(400);
    session.CraftItem(ItemId::Bow);
    session.CraftItem(ItemId::Arrow);
    Player& player = session.GetPlayer();
    player.Items().Add(ItemId::Meat, 4);
    player.Items().Add(ItemId::Feather, 7);
    const Vector2 home = world.SpawnPoint();
    Check(session.PlaceBuilding(world, BuildingKind::Chest, Add(home, {92, 0})), "save test: place a chest");
    Check(session.PlaceBuilding(world, BuildingKind::Windmill, Add(home, {0, -150})), "save test: place a windmill");
    Check(session.PlaceBuilding(world, BuildingKind::Wall, Add(home, {-200, 230})), "save test: place a wall");
    for (Building& b : world.Buildings()) {
        if (b.kind == BuildingKind::Chest) b.contents[3] = {ItemId::Hide, 9};
        if (b.kind == BuildingKind::Windmill) b.millSeconds = 31.5f;
        if (b.kind == BuildingKind::Wall) b.hp = 123.0f;
    }
    player.Items().gold = 321;
    session.GiveItem(ItemId::Stone, 0, home);  // no-op
    // A shift, then part of the next interval.
    session.DevForceShift(world);
    Run(session, world, {}, 7.0f);
    Run(session, world, {}, 3.0f);
    session.DevTeleport(Add(home, {600, 300}), world);
    Run(session, world, {}, 0.5f);
    session.SelectSlot(4);
    const json saved = session.CaptureSave(world);

    // Through the real file.
    SaveManager files(dir);
    Check(files.Write(saved), "write the run");
    const SaveManager::LoadResult back = files.Load();
    Check(back.status == SaveManager::LoadStatus::Ok && back.data == saved, "the run reads back unchanged");

    World world2;
    world2.Generate(cfg.world);
    GameSession other;
    other.SetWildlife(&wdb);
    other.Init(cfg, EquipmentConfig::Defaults(), &db, world2, nullptr);
    std::string error;
    Check(other.RestoreSave(back.data, world2, &error), "restore the run: " + error);
    const json again = other.CaptureSave(world2);
    Check(again == saved, "capture after restore equals the save (nothing lost, nothing added)");
    if (again != saved) {
        for (auto it = saved.begin(); it != saved.end(); ++it)
            if (again.value(it.key(), json()) != it.value()) std::printf("    differs: %s\n", it.key().c_str());
    }
    const Player& p2 = other.GetPlayer();
    Check(p2.Level() == player.Level() && p2.Experience() == player.Experience() && std::abs(p2.Hp() - player.Hp()) < 0.01f,
          "player level, EXP and HP");
    Check(Distance(p2.Position(), player.Position()) < 1.0f && p2.Name() == "Tester", "player position and name");
    Check(p2.Items().gold == 321 && other.SelectedSlot() == 4, "Gold and the hand slot");
    bool sameSlots = true;
    for (int i = 0; i < Inventory::kSlots; ++i) {
        sameSlots = sameSlots && p2.Items().Slot(i).id == player.Items().Slot(i).id && p2.Items().Slot(i).count == player.Items().Slot(i).count;
    }
    Check(sameSlots && p2.Items().Has(ItemId::Bow) && p2.Items().Has(ItemId::Arrow), "hotbar and backpack slot by slot (Bow, Arrows)");
    Check(other.Equipment().Owns(ToolKind::Sword) == session.Equipment().Owns(ToolKind::Sword), "equipment follows the inventory");
    const Pet& pet2 = other.ActivePet();
    const Pet& pet1 = session.ActivePet();
    Check(pet2.Valid() && pet2.Data()->id == "red_fox" && pet2.Level() == pet1.Level() && pet2.Experience() == pet1.Experience(),
          "pet species, level and EXP");
    Check(pet2.SkillRank(SkillSlot::Q) == 1 && pet2.SkillRank(SkillSlot::E) == 1 &&
              pet2.AvailableSkillPoints() == pet1.AvailableSkillPoints() && std::abs(pet2.Hp() - pet1.Hp()) < 0.01f,
          "pet skill ranks, skill points and HP");
    Check(world2.Buildings().size() == 3, "three buildings restored");
    for (const Building& b : world2.Buildings()) {
        const Building* o = world.FindBuilding(b.id);
        Check(o != nullptr && o->kind == b.kind && Distance(o->position, b.position) < 0.01f && o->hp == b.hp,
              std::string("building kept: ") + world2.BuildingSpecOf(b.kind).name);
    }
    Check(TotalItems(other, world2, ItemId::Hide) == TotalItems(session, world, ItemId::Hide) &&
              TotalItems(other, world2, ItemId::Wood) == TotalItems(session, world, ItemId::Wood) &&
              TotalItems(other, world2, ItemId::Feather) == TotalItems(session, world, ItemId::Feather),
          "item totals (inventory + chests + bags) unchanged");
    Check(other.RotationIndex() == 1 && std::abs(other.SecondsToShift() - session.SecondsToShift()) < 0.01f &&
              world2.GetTerrain().Assignment() == world2.AssignmentFor(1), "biome layout, rotation index and time left");
    Check(other.Explored() == session.Explored() && other.Discovered(Biome::VerdantForest), "World Map fog and discoveries");
    for (const WorldProp& prop : world2.Props()) {
        if (prop.colliderRadius <= 0.0f) continue;
        for (const Building& b : world2.Buildings()) {
            if (Distance(prop.position, b.position) < world2.BuildingSpecOf(b.kind).radius + prop.colliderRadius - 1.0f) {
                Check(false, "a rebuilt prop overlaps a building");
            }
        }
    }

    // Closed game = no time: loading pays nothing and the rotation clock stands still until play resumes.
    const Building* mill = nullptr;
    for (const Building& b : world2.Buildings()) if (b.kind == BuildingKind::Windmill) mill = &b;
    float savedMill = -1.0f;
    for (const Building& b : world.Buildings()) if (b.kind == BuildingKind::Windmill) savedMill = b.millSeconds;
    Check(mill != nullptr && savedMill > 31.5f && std::abs(mill->millSeconds - savedMill) < 0.01f && p2.Items().gold == 321,
          "windmill: progress kept, no income while closed");
    const float before = other.SecondsToShift();
    other.Update(0.0f, {}, world2);
    Check(other.SecondsToShift() == before, "rotation timer does not move without game time");
    Run(other, world2, {}, 29.0f);
    Check(other.GetPlayer().Items().gold == 327, "windmill pays once in the next 29 s of play");

    // Loading twice never doubles anything.
    Check(other.RestoreSave(saved, world2, &error) && other.RestoreSave(saved, world2, &error) &&
              world2.Buildings().size() == 3 && TotalItems(other, world2, ItemId::Hide) == 9 && other.GetPlayer().Items().gold == 321,
          "repeated loads do not duplicate buildings, items or Gold");

    // A damaged save never half-loads.
    json bad = saved;
    bad["inventory"].push_back(json::array({30, "dragon_egg", 1}));
    const int levelBefore = other.GetPlayer().Level();
    Check(!other.RestoreSave(bad, world2, &error) && !error.empty() && other.GetPlayer().Level() == levelBefore &&
              world2.Buildings().size() == 3, "unknown item: rejected, current run untouched");
    bad = saved;
    bad["buildings"].push_back(bad["buildings"][0]);
    Check(!other.RestoreSave(bad, world2, &error), "a building listed twice is rejected (no duplication)");
    bad = saved;
    bad["inventory"][0][2] = 5000;
    Check(!other.RestoreSave(bad, world2, &error), "a stack above its limit is rejected");
    bad = saved;
    bad["world"]["seed"] = 12345u;
    Check(!other.RestoreSave(bad, world2, &error), "a save of another world seed is not applied to this world");
    bad = saved;
    bad["pet"]["ranks"] = json::array({3, 3, 3, 3});
    {
        const bool ok = other.RestoreSave(bad, world2, &error);
        const Pet& pr = other.ActivePet();
        int spent = 0;
        for (int i = 0; i < kSkillSlotCount; ++i) spent += pr.SkillRank(static_cast<SkillSlot>(i));
        Check(ok && spent <= pr.SkillPointsEarned() && pr.SkillRank(SkillSlot::Q) <= 2 &&
                  pr.AvailableSkillPoints() == 0,
              "impossible pet ranks are clamped to what the level allows");
    }

    // Saved mid-shift: resumes calm on the finished layout.
    session.DevForceShift(world);
    Run(session, world, {}, 2.0f);
    const json midShift = session.CaptureSave(world);
    Check(midShift["world"]["phase"] == "shifting", "capture during a shift");
    Check(other.RestoreSave(midShift, world2, &error) && other.RotationIndex() == 2 &&
              other.RotationPhase() == GameSession::ShiftPhase::Calm &&
              world2.GetTerrain().Assignment() == world2.AssignmentFor(2), "a mid-shift save loads on the target layout");

    // Death: saved after the penalty, the lost items never come back.
    session.DevKillPlayer(true);
    const json deadSave = session.CaptureSave(world);
    Check(other.RestoreSave(deadSave, world2, &error) && other.PlayerDead() && other.GetPlayer().Level() == 1 &&
              other.GetPlayer().Items().gold == 0 && !other.GetPlayer().Items().Has(ItemId::Bow) &&
              other.GetPlayer().Items().Has(ItemId::AppleCrossbow), "dead save: penalty kept (Lv 1, Gold 0, starter items)");
    Check(other.LastDeath().level == 8 && other.Deaths() == session.Deaths() && world2.Buildings().size() == 3,
          "dead save: Death Screen report and structures kept");
    other.Respawn(world2);
    Check(!other.PlayerDead() && other.GetPlayer().Hp() > 0.0f && !other.GetPlayer().Items().Has(ItemId::Bow),
          "respawn after loading a dead save");
    fs::remove_all(dir, ec);
}

int main() {
    TestHexColor();
    TestMoveInput();
    TestStateStack();
    TestSpatialGrid();
    TestWorldGeneration();
    TestCollision();
    TestConfigValidation();
    TestExperience();
    TestEquipment();
    TestGathering();
    TestSessionLoop();
    TestEquipmentConfigValidation();
    PetDatabase db;
    TestDataFiles(db);
    TestPetProgression(db);
    TestStatusEffects();
    TestItemsAndPet(db);
    TestEverySkillCasts(db);
    TestUltimateCharge(db);
    TestCobraUltimate(db);
    TestOwlKit(db);
    TestIceAudio();
    TestRemainingAudio();
    TestRemainingUltimates(db);
    TestRemainingEdges(db);
    TestSharedShields(db);
    TestIceStatusAudio(db);
    TestInfernoProjectile(db);
    TestCombatSync(db);
    TestD7Regression(db);
    TestTerrain();
    TestEnvironmentAudio();
    TestBiomes();
    TestBiomeRotation();
    TestWildlife(db);
    TestInventory(db);
    TestBuildings(db);
    TestSaveSystem(db);
    std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
