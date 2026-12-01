#include "core/Config.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>

#include <nlohmann/json.hpp>

namespace elymon {
namespace {

using json = nlohmann::json;

int HexDigit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    const char lower = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (lower >= 'a' && lower <= 'f') return lower - 'a' + 10;
    return -1;
}

template <typename T>
void Read(const json& node, const char* key, T& field) {
    if (!node.is_object() || !node.contains(key)) return;
    try {
        field = node.at(key).get<T>();
    } catch (const json::exception&) {
        TraceLog(LOG_WARNING, "CONFIG: '%s' has an invalid type, keeping default", key);
    }
}

void ReadColor(const json& node, const char* key, Color& field) {
    if (!node.is_object() || !node.contains(key)) return;
    const json& value = node.at(key);
    if (!value.is_string() || !ParseHexColor(value.get<std::string>(), field)) {
        TraceLog(LOG_WARNING, "CONFIG: '%s' is not a valid #RRGGBB color, keeping default", key);
    }
}

void ReadRange(const json& node, const char* key, PropRange& range) {
    if (!node.is_object() || !node.contains(key) || !node.at(key).is_object()) return;
    const json& r = node.at(key);
    Read(r, "count", range.count);
    Read(r, "minRadius", range.minRadius);
    Read(r, "maxRadius", range.maxRadius);
}

void ReadNode(const json& node, const char* key, ResourceNodeConfig& n) {
    if (!node.is_object() || !node.contains(key) || !node.at(key).is_object()) return;
    const json& r = node.at(key);
    Read(r, "maxDurability", n.maxDurability);
    Read(r, "rewardMultiplier", n.rewardMultiplier);
    Read(r, "expPerUnit", n.expPerUnit);
    Read(r, "goldOnDeplete", n.goldOnDeplete);
    Read(r, "respawnSeconds", n.respawnSeconds);
}

// Reads a per-tier array. A single number is accepted too and applied to every tier.
void ReadTierArray(const json& node, const char* key, std::array<float, kTierCount>& out) {
    if (!node.is_object() || !node.contains(key)) return;
    const json& value = node.at(key);
    try {
        if (value.is_number()) {
            out.fill(value.get<float>());
        } else if (value.is_array() && value.size() == static_cast<std::size_t>(kTierCount)) {
            for (std::size_t i = 0; i < static_cast<std::size_t>(kTierCount); ++i) out[i] = value.at(i).get<float>();
        } else {
            TraceLog(LOG_WARNING, "CONFIG: '%s' needs %d values (one per tier), keeping default", key, kTierCount);
        }
    } catch (const json::exception&) {
        TraceLog(LOG_WARNING, "CONFIG: '%s' has an invalid type, keeping default", key);
    }
}

void ReadIntArray(const json& node, const char* key, std::vector<int>& out) {
    if (!node.is_object() || !node.contains(key) || !node.at(key).is_array()) return;
    const json& arr = node.at(key);
    std::vector<int> values;
    try {
        for (std::size_t i = 0; i < arr.size(); ++i) values.push_back(arr.at(i).get<int>());
    } catch (const json::exception&) {
        TraceLog(LOG_WARNING, "CONFIG: '%s' must be a list of whole numbers, keeping default", key);
        return;
    }
    out = values;
}

const json& Child(const json& node, const char* key) {
    static const json kEmpty = json::object();
    if (node.is_object() && node.contains(key) && node.at(key).is_object()) return node.at(key);
    return kEmpty;
}

void ClampRange(PropRange& r) {
    r.count = std::max(0, r.count);
    r.minRadius = std::max(1.0f, r.minRadius);
    r.maxRadius = std::max(r.minRadius, r.maxRadius);
}

}  // namespace

bool ParseHexColor(const std::string& text, Color& out) {
    if (text.empty() || text[0] != '#') return false;
    const std::size_t digits = text.size() - 1;
    if (digits != 6 && digits != 8) return false;

    unsigned char channels[4] = {0, 0, 0, 255};
    for (std::size_t i = 0; i < digits / 2; ++i) {
        const int hi = HexDigit(text[1 + i * 2]);
        const int lo = HexDigit(text[2 + i * 2]);
        if (hi < 0 || lo < 0) return false;
        channels[i] = static_cast<unsigned char>(hi * 16 + lo);
    }
    out = Color{channels[0], channels[1], channels[2], channels[3]};
    return true;
}

bool LoadGameConfig(const std::string& path, GameConfig& config) {
    std::ifstream file(path);
    if (!file) {
        TraceLog(LOG_WARNING, "CONFIG: Could not open '%s', using built-in defaults", path.c_str());
        return false;
    }

    const json root = json::parse(file, nullptr, /*allow_exceptions=*/false);
    if (root.is_discarded() || !root.is_object()) {
        TraceLog(LOG_ERROR, "CONFIG: '%s' is not valid JSON, using built-in defaults", path.c_str());
        return false;
    }

    Read(root, "version", config.version);

    const json& w = Child(root, "window");
    Read(w, "title", config.window.title);
    Read(w, "width", config.window.width);
    Read(w, "height", config.window.height);
    Read(w, "minWidth", config.window.minWidth);
    Read(w, "minHeight", config.window.minHeight);
    Read(w, "targetFps", config.window.targetFps);
    Read(w, "vsync", config.window.vsync);
    Read(w, "msaa", config.window.msaa);
    Read(w, "startFullscreen", config.window.startFullscreen);
    Read(w, "maxFrameTime", config.window.maxFrameTime);

    const json& c = Child(root, "camera");
    Read(c, "smoothing", config.camera.smoothing);
    Read(c, "baseZoom", config.camera.baseZoom);
    Read(c, "referenceHeight", config.camera.referenceHeight);
    Read(c, "boundsMargin", config.camera.boundsMargin);
    Read(c, "menuDriftSpeed", config.camera.menuDriftSpeed);

    const json& p = Child(root, "player");
    Read(p, "defaultName", config.player.defaultName);
    Read(p, "radius", config.player.radius);
    Read(p, "moveSpeed", config.player.moveSpeed);
    Read(p, "acceleration", config.player.acceleration);
    Read(p, "baseMaxHp", config.player.baseMaxHp);
    Read(p, "startLevel", config.player.startLevel);

    const json& wo = Child(root, "world");
    Read(wo, "width", config.world.width);
    Read(wo, "height", config.world.height);
    Read(wo, "seed", config.world.seed);
    Read(wo, "spawnClearRadius", config.world.spawnClearRadius);
    Read(wo, "gridCellSize", config.world.gridCellSize);
    Read(wo, "placementAttempts", config.world.placementAttempts);
    Read(wo, "propPadding", config.world.propPadding);
    Read(wo, "edgeMargin", config.world.edgeMargin);
    Read(wo, "sceneryDensity", config.world.sceneryDensity);
    const json& br = Child(wo, "biomeRotation");
    Read(br, "enabled", config.world.rotation.enabled);
    Read(br, "intervalSeconds", config.world.rotation.intervalSeconds);
    Read(br, "warningSeconds", config.world.rotation.warningSeconds);
    Read(br, "transitionSeconds", config.world.rotation.transitionSeconds);

    const json& gf = Child(wo, "greenForest");
    GreenForestConfig& f = config.world.greenForest;
    ReadColor(gf, "groundColor", f.groundColor);
    ReadColor(gf, "outsideColor", f.outsideColor);
    ReadColor(gf, "borderColor", f.borderColor);
    ReadColor(gf, "lightPatchColor", f.lightPatchColor);
    ReadColor(gf, "darkPatchColor", f.darkPatchColor);
    ReadColor(gf, "leafDecalColor", f.leafDecalColor);
    ReadRange(gf, "trees", f.trees);
    ReadRange(gf, "rocks", f.rocks);
    ReadRange(gf, "bushes", f.bushes);
    ReadRange(gf, "grassTufts", f.grassTufts);
    ReadRange(gf, "flowers", f.flowers);
    ReadRange(gf, "pebbles", f.pebbles);
    ReadRange(gf, "leafDecals", f.leafDecals);
    ReadRange(gf, "groundPatches", f.groundPatches);
    ReadRange(gf, "logs", f.logs);
    ReadRange(gf, "reeds", f.reeds);
    ReadRange(gf, "lilyPads", f.lilyPads);
    ReadRange(gf, "berryBushes", f.berryBushes);
    ReadRange(gf, "wallTrees", f.wallTrees);

    const json& te = Child(wo, "terrain");
    TerrainConfig& tc = config.world.terrain;
    Read(te, "cellSize", tc.cellSize);
    Read(te, "verdantRadius", tc.verdantRadius);
    Read(te, "edgeWobble", tc.edgeWobble);
    Read(te, "frontierBand", tc.frontierBand);
    Read(te, "lakeCount", tc.lakeCount);
    Read(te, "lakeMinRadius", tc.lakeMinRadius);
    Read(te, "lakeMaxRadius", tc.lakeMaxRadius);
    Read(te, "lakeMinSpawnDistance", tc.lakeMinSpawnDistance);
    Read(te, "riverWidth", tc.riverWidth);
    Read(te, "riverWidthVariation", tc.riverWidthVariation);
    Read(te, "fordCount", tc.fordCount);
    Read(te, "fordRadius", tc.fordRadius);
    Read(te, "shallowDepth", tc.shallowDepth);
    Read(te, "pathWidth", tc.pathWidth);
    Read(te, "forestScale", tc.forestScale);
    Read(te, "spawnMeadowRadius", tc.spawnMeadowRadius);
    ReadColor(te, "meadowLight", tc.meadowLight);
    ReadColor(te, "meadow", tc.meadow);
    ReadColor(te, "meadowDark", tc.meadowDark);
    ReadColor(te, "groveFloor", tc.groveFloor);
    ReadColor(te, "dirt", tc.dirt);
    ReadColor(te, "dirtDark", tc.dirtDark);
    ReadColor(te, "shore", tc.shore);
    ReadColor(te, "waterShallow", tc.waterShallow);
    ReadColor(te, "waterMid", tc.waterMid);
    ReadColor(te, "waterDeep", tc.waterDeep);
    ReadColor(te, "foam", tc.foam);
    ReadColor(te, "frontier", tc.frontier);
    Read(gf, "spawnLogs", f.spawnLogs);
    Read(gf, "logColliderRatio", f.logColliderRatio);
    Read(gf, "treeTrunkColliderRatio", f.treeTrunkColliderRatio);
    Read(gf, "rockColliderRatio", f.rockColliderRatio);
    Read(gf, "canopyFadeAlpha", f.canopyFadeAlpha);
    Read(gf, "leafDecalAlpha", f.leafDecalAlpha);
    Read(gf, "patchAlpha", f.patchAlpha);

    const json& tg = Child(wo, "trainingGround");
    TrainingGroundConfig& t = config.world.training;
    Read(tg, "enabled", t.enabled);
    Read(tg, "offsetX", t.offsetX);
    Read(tg, "offsetY", t.offsetY);
    Read(tg, "radius", t.radius);
    Read(tg, "dummies", t.dummies);
    Read(tg, "movingTargets", t.movingTargets);
    Read(tg, "sparringDummies", t.sparringDummies);
    Read(tg, "dummyHp", t.dummyHp);
    Read(tg, "dummyDefense", t.dummyDefense);
    Read(tg, "movingTargetHp", t.movingTargetHp);
    Read(tg, "movingTargetSpeed", t.movingTargetSpeed);
    Read(tg, "sparringDamage", t.sparringDamage);
    Read(tg, "sparringInterval", t.sparringInterval);
    Read(tg, "sparringRange", t.sparringRange);
    Read(tg, "respawnSeconds", t.respawnSeconds);

    const json& it = Child(root, "items");
    ItemsConfig& items = config.items;
    Read(it, "appleDropChance", items.appleDropChance);
    Read(it, "appleHeal", items.appleHeal);
    Read(it, "appleMaxStack", items.appleMaxStack);
    Read(it, "appleCooldown", items.appleCooldown);
    Read(it, "feederCooldown", items.feederCooldown);
    Read(it, "feederRange", items.feederRange);
    Read(it, "feederProjectileSpeed", items.feederProjectileSpeed);
    Read(it, "feedHeal", items.feedHeal);
    Read(it, "feedExp", items.feedExp);
    Read(it, "meatHeal", items.meatHeal);
    Read(it, "bowMinLevel", items.bowMinLevel);
    Read(it, "bowWood", items.bowWood);
    Read(it, "bowStone", items.bowStone);
    Read(it, "arrowWood", items.arrowWood);
    Read(it, "arrowStone", items.arrowStone);
    Read(it, "arrowYield", items.arrowYield);
    Read(it, "bowDrawTime", items.bowDrawTime);
    Read(it, "bowMinDamage", items.bowMinDamage);
    Read(it, "bowMaxDamage", items.bowMaxDamage);
    Read(it, "bowRange", items.bowRange);
    Read(it, "bowCooldown", items.bowCooldown);
    Read(it, "arrowSpeed", items.arrowSpeed);
    Read(it, "bagLifetime", items.bagLifetime);

    const json& pe = Child(root, "pets");
    PetRulesConfig& pets = config.pets;
    Read(pe, "maxLevel", pets.maxLevel);
    Read(pe, "expBase", pets.expBase);
    Read(pe, "expExponent", pets.expExponent);
    Read(pe, "mythicalLevel", pets.mythicalLevel);
    Read(pe, "awakenedLevel", pets.awakenedLevel);
    Read(pe, "postMythicalBonus", pets.postMythicalBonus);
    ReadIntArray(pe, "skillPointLevels", pets.skillPointLevels);
    const json& rl = Child(pe, "rankLevels");
    ReadIntArray(rl, "Q", pets.rankLevels[0]);
    ReadIntArray(rl, "E", pets.rankLevels[1]);
    ReadIntArray(rl, "F", pets.rankLevels[2]);
    ReadIntArray(rl, "R", pets.rankLevels[3]);
    Read(pe, "respawnSeconds", pets.respawnSeconds);
    Read(pe, "followDistance", pets.followDistance);
    Read(pe, "leashDistance", pets.leashDistance);
    Read(pe, "catchUpDistance", pets.catchUpDistance);
    Read(pe, "catchUpMultiplier", pets.catchUpMultiplier);
    Read(pe, "stuckTeleportSeconds", pets.stuckTeleportSeconds);
    Read(pe, "castTime", pets.castTime);
    Read(pe, "dashSpeed", pets.dashSpeed);

    const json& pr = Child(root, "progression");
    ProgressionConfig& g = config.progression;
    Read(pr, "maxLevel", g.maxLevel);
    Read(pr, "expBase", g.expBase);
    Read(pr, "expExponent", g.expExponent);
    Read(pr, "hpPerLevel", g.hpPerLevel);
    Read(pr, "attackPerLevel", g.attackPerLevel);
    Read(pr, "defensePerLevel", g.defensePerLevel);
    Read(pr, "baseAttack", g.baseAttack);
    Read(pr, "baseDefense", g.baseDefense);
    Read(pr, "baseAttackSpeed", g.baseAttackSpeed);

    const json& rs = Child(root, "resources");
    ReadNode(rs, "tree", config.resources.tree);
    ReadNode(rs, "log", config.resources.log);
    ReadNode(rs, "rock", config.resources.rock);
    Read(rs, "respawnClearance", config.resources.respawnClearance);

    const json& u = Child(root, "ui");
    Read(u, "baseScale", config.ui.baseScale);
    Read(u, "controlsHintSeconds", config.ui.controlsHintSeconds);
    Read(u, "showFps", config.ui.showFps);

    ValidateGameConfig(config);
    TraceLog(LOG_INFO, "CONFIG: Loaded '%s' (version %d)", path.c_str(), config.version);
    return true;
}

void ValidateGameConfig(GameConfig& config) {
    WindowConfig& w = config.window;
    w.width = std::max(640, w.width);
    w.height = std::max(360, w.height);
    w.minWidth = std::clamp(w.minWidth, 320, w.width);
    w.minHeight = std::clamp(w.minHeight, 180, w.height);
    w.targetFps = std::max(0, w.targetFps);
    w.maxFrameTime = std::clamp(w.maxFrameTime, 0.005f, 0.25f);
    if (w.title.empty()) w.title = "ELYMON";

    CameraConfig& c = config.camera;
    c.smoothing = std::max(0.1f, c.smoothing);
    c.baseZoom = std::clamp(c.baseZoom, 0.25f, 4.0f);
    c.referenceHeight = std::max(240.0f, c.referenceHeight);
    c.boundsMargin = std::max(0.0f, c.boundsMargin);

    PlayerConfig& p = config.player;
    p.radius = std::clamp(p.radius, 8.0f, 200.0f);
    p.moveSpeed = std::max(0.0f, p.moveSpeed);
    p.acceleration = std::max(0.5f, p.acceleration);
    p.baseMaxHp = std::max(1.0f, p.baseMaxHp);
    p.startLevel = std::clamp(p.startLevel, 1, 50);
    if (p.defaultName.empty()) p.defaultName = "Explorer";

    WorldConfig& wo = config.world;
    wo.width = std::max(1000.0f, wo.width);
    wo.height = std::max(1000.0f, wo.height);
    wo.spawnClearRadius = std::max(0.0f, wo.spawnClearRadius);
    wo.gridCellSize = std::clamp(wo.gridCellSize, 32.0f, 2048.0f);
    wo.placementAttempts = std::clamp(wo.placementAttempts, 1, 1000);
    wo.propPadding = std::max(0.0f, wo.propPadding);
    wo.edgeMargin = std::max(0.0f, wo.edgeMargin);
    wo.sceneryDensity = std::clamp(wo.sceneryDensity, 0.0f, 4.0f);
    wo.rotation.intervalSeconds = std::clamp(wo.rotation.intervalSeconds, 20.0f, 7200.0f);
    wo.rotation.warningSeconds = std::clamp(wo.rotation.warningSeconds, 5.0f, wo.rotation.intervalSeconds * 0.5f);
    wo.rotation.transitionSeconds = std::clamp(wo.rotation.transitionSeconds, 1.0f, 20.0f);

    GreenForestConfig& f = wo.greenForest;
    for (PropRange* r : {&f.trees, &f.rocks, &f.bushes, &f.grassTufts, &f.flowers, &f.pebbles,
                         &f.leafDecals, &f.groundPatches}) {
        ClampRange(*r);
    }
    ClampRange(f.logs);
    for (PropRange* r : {&f.reeds, &f.lilyPads, &f.berryBushes, &f.wallTrees}) ClampRange(*r);

    TerrainConfig& tc = wo.terrain;
    tc.cellSize = std::clamp(tc.cellSize, 16.0f, 128.0f);
    tc.verdantRadius = std::clamp(tc.verdantRadius, 1200.0f, std::min(wo.width, wo.height) * 0.42f);
    tc.edgeWobble = std::clamp(tc.edgeWobble, 0.0f, 0.3f);
    tc.frontierBand = std::clamp(tc.frontierBand, 100.0f, 2000.0f);
    tc.lakeCount = std::clamp(tc.lakeCount, 0, 8);
    tc.lakeMinRadius = std::clamp(tc.lakeMinRadius, 80.0f, 1200.0f);
    tc.lakeMaxRadius = std::clamp(tc.lakeMaxRadius, tc.lakeMinRadius, 1500.0f);
    tc.lakeMinSpawnDistance = std::max(wo.spawnClearRadius + 300.0f, tc.lakeMinSpawnDistance);
    tc.riverWidth = std::clamp(tc.riverWidth, 40.0f, 400.0f);
    tc.riverWidthVariation = std::clamp(tc.riverWidthVariation, 0.0f, 0.6f);
    tc.fordCount = std::clamp(tc.fordCount, 1, 8);
    tc.fordRadius = std::clamp(tc.fordRadius, 40.0f, 300.0f);
    tc.shallowDepth = std::clamp(tc.shallowDepth, 4.0f, 80.0f);
    tc.pathWidth = std::clamp(tc.pathWidth, 16.0f, 160.0f);
    tc.forestScale = std::clamp(tc.forestScale, 200.0f, 5000.0f);
    tc.spawnMeadowRadius = std::max(0.0f, tc.spawnMeadowRadius);
    f.spawnLogs = std::clamp(f.spawnLogs, 0, 50);
    f.logColliderRatio = std::clamp(f.logColliderRatio, 0.1f, 1.0f);
    f.treeTrunkColliderRatio = std::clamp(f.treeTrunkColliderRatio, 0.05f, 1.0f);
    f.rockColliderRatio = std::clamp(f.rockColliderRatio, 0.1f, 1.0f);
    f.canopyFadeAlpha = std::clamp(f.canopyFadeAlpha, 0.0f, 1.0f);
    f.leafDecalAlpha = std::clamp(f.leafDecalAlpha, 0.0f, 1.0f);
    f.patchAlpha = std::clamp(f.patchAlpha, 0.0f, 1.0f);

    ProgressionConfig& g = config.progression;
    g.maxLevel = std::clamp(g.maxLevel, 1, 999);
    g.expBase = std::max(1.0f, g.expBase);
    g.expExponent = std::clamp(g.expExponent, 0.0f, 5.0f);
    g.hpPerLevel = std::max(0.0f, g.hpPerLevel);
    g.attackPerLevel = std::max(0.0f, g.attackPerLevel);
    g.defensePerLevel = std::max(0.0f, g.defensePerLevel);
    g.baseAttack = std::max(0.0f, g.baseAttack);
    g.baseDefense = std::max(0.0f, g.baseDefense);
    g.baseAttackSpeed = std::clamp(g.baseAttackSpeed, 0.1f, 10.0f);
    config.player.startLevel = std::clamp(config.player.startLevel, 1, g.maxLevel);

    for (ResourceNodeConfig* n : {&config.resources.tree, &config.resources.log, &config.resources.rock}) {
        n->maxDurability = std::max(1, n->maxDurability);
        n->rewardMultiplier = std::max(0.0f, n->rewardMultiplier);
        n->expPerUnit = std::max(0.0f, n->expPerUnit);
        n->goldOnDeplete = std::max(0, n->goldOnDeplete);
        n->respawnSeconds = std::max(1.0f, n->respawnSeconds);
    }
    config.resources.respawnClearance = std::max(0.0f, config.resources.respawnClearance);

    TrainingGroundConfig& t = config.world.training;
    t.radius = std::clamp(t.radius, 100.0f, 1000.0f);
    t.dummies = std::clamp(t.dummies, 0, 12);
    t.movingTargets = std::clamp(t.movingTargets, 0, 12);
    t.sparringDummies = std::clamp(t.sparringDummies, 0, 6);
    t.dummyHp = std::max(1.0f, t.dummyHp);
    t.movingTargetHp = std::max(1.0f, t.movingTargetHp);
    t.dummyDefense = std::max(0.0f, t.dummyDefense);
    t.movingTargetSpeed = std::max(0.0f, t.movingTargetSpeed);
    t.sparringDamage = std::max(0.0f, t.sparringDamage);
    t.sparringInterval = std::max(0.2f, t.sparringInterval);
    t.respawnSeconds = std::max(0.2f, t.respawnSeconds);

    ItemsConfig& it = config.items;
    it.appleDropChance = std::clamp(it.appleDropChance, 0.0f, 1.0f);
    it.appleHeal = std::max(0, it.appleHeal);
    it.appleMaxStack = std::clamp(it.appleMaxStack, 1, 99999);
    it.appleCooldown = std::max(0.05f, it.appleCooldown);
    it.feederCooldown = std::max(0.05f, it.feederCooldown);
    it.feederRange = std::max(50.0f, it.feederRange);
    it.feederProjectileSpeed = std::max(100.0f, it.feederProjectileSpeed);
    it.feedHeal = std::max(0, it.feedHeal);
    it.feedExp = std::max(0, it.feedExp);

    PetRulesConfig& pe = config.pets;
    pe.maxLevel = std::clamp(pe.maxLevel, 1, 999);
    pe.expBase = std::max(1.0f, pe.expBase);
    pe.expExponent = std::clamp(pe.expExponent, 0.0f, 5.0f);
    pe.mythicalLevel = std::clamp(pe.mythicalLevel, 2, pe.maxLevel);
    pe.awakenedLevel = std::clamp(pe.awakenedLevel, 1, pe.mythicalLevel);
    pe.postMythicalBonus = std::clamp(pe.postMythicalBonus, 0.0f, 5.0f);
    std::sort(pe.skillPointLevels.begin(), pe.skillPointLevels.end());
    for (auto& levels : pe.rankLevels) std::sort(levels.begin(), levels.end());
    pe.respawnSeconds = std::max(1.0f, pe.respawnSeconds);
    pe.followDistance = std::clamp(pe.followDistance, 40.0f, 600.0f);
    pe.leashDistance = std::max(pe.followDistance * 2.0f, pe.leashDistance);
    pe.catchUpDistance = std::max(pe.followDistance, pe.catchUpDistance);
    pe.catchUpMultiplier = std::clamp(pe.catchUpMultiplier, 1.0f, 4.0f);
    pe.stuckTeleportSeconds = std::max(0.5f, pe.stuckTeleportSeconds);
    pe.castTime = std::clamp(pe.castTime, 0.0f, 2.0f);
    pe.dashSpeed = std::max(100.0f, pe.dashSpeed);

    UIConfig& u = config.ui;
    u.baseScale = std::clamp(u.baseScale, 0.5f, 2.0f);
    u.controlsHintSeconds = std::max(0.0f, u.controlsHintSeconds);
}

int ExpRequiredForLevel(const ProgressionConfig& progression, int level) {
    level = std::max(1, level);
    const double value = static_cast<double>(progression.expBase) *
                         std::pow(static_cast<double>(level), static_cast<double>(progression.expExponent));
    return std::max(1, static_cast<int>(std::lround(value)));
}

EquipmentConfig EquipmentConfig::Defaults() {
    EquipmentConfig c;
    c.tiers = {TierConfig{"Wooden", 1, Color{192, 138, 82, 255}}, TierConfig{"Stone", 10, Color{156, 163, 170, 255}},
               TierConfig{"Iron", 20, Color{220, 226, 232, 255}}, TierConfig{"Golden", 30, Color{255, 207, 63, 255}},
               TierConfig{"Diamond", 50, Color{89, 227, 221, 255}}};

    ToolConfig& sword = c.tools[static_cast<std::size_t>(ToolKind::Sword)];
    sword.name = "Sword";
    sword.description = "A blade made for fighting monsters.";
    sword.recipeWood = 20;
    sword.swingsPerSecond = 2.0f;
    sword.reach = 46.0f;
    sword.hitRadius = 36.0f;
    sword.impactTime = 0.42f;
    sword.damage = {15, 25, 40, 60, 100};
    sword.woodGathering = {1, 1, 1, 1, 1};
    sword.stoneGathering = {0, 0, 0, 0, 0};

    ToolConfig& axe = c.tools[static_cast<std::size_t>(ToolKind::Axe)];
    axe.name = "Axe";
    axe.description = "Chops trees and logs for more Wood.";
    axe.recipeWood = 30;
    axe.swingsPerSecond = 1.6f;
    axe.reach = 36.0f;
    axe.hitRadius = 30.0f;
    axe.impactTime = 0.5f;
    axe.damage = {8, 12, 18, 26, 40};
    axe.woodGathering = {3, 5, 8, 12, 18};
    axe.stoneGathering = {0, 0, 0, 0, 0};

    ToolConfig& pickaxe = c.tools[static_cast<std::size_t>(ToolKind::Pickaxe)];
    pickaxe.name = "Pickaxe";
    pickaxe.description = "Mines Stone from rocks.";
    pickaxe.recipeWood = 25;
    pickaxe.swingsPerSecond = 1.5f;
    pickaxe.reach = 36.0f;
    pickaxe.hitRadius = 30.0f;
    pickaxe.impactTime = 0.55f;
    pickaxe.damage = {7, 11, 16, 24, 36};
    pickaxe.woodGathering = {1, 1, 1, 1, 1};
    pickaxe.stoneGathering = {2, 4, 7, 10, 15};

    ToolConfig& hands = c.tools[static_cast<std::size_t>(ToolKind::Hands)];
    hands.name = "Bare Hands";
    hands.description = "Punch trees and logs to gather Wood.";
    hands.recipeWood = 0;
    hands.swingsPerSecond = 2.6f;
    hands.reach = 22.0f;
    hands.hitRadius = 26.0f;
    hands.impactTime = 0.4f;
    hands.damage = {5, 5, 5, 5, 5};
    hands.woodGathering = {1, 1, 1, 1, 1};
    hands.stoneGathering = {0, 0, 0, 0, 0};
    return c;
}

bool LoadEquipmentConfig(const std::string& path, EquipmentConfig& config) {
    std::ifstream file(path);
    if (!file) {
        TraceLog(LOG_WARNING, "CONFIG: Could not open '%s', using built-in equipment defaults", path.c_str());
        return false;
    }
    const json root = json::parse(file, nullptr, /*allow_exceptions=*/false);
    if (root.is_discarded() || !root.is_object()) {
        TraceLog(LOG_ERROR, "CONFIG: '%s' is not valid JSON, using built-in equipment defaults", path.c_str());
        return false;
    }
    Read(root, "version", config.version);

    if (root.contains("tiers") && root.at("tiers").is_array()) {
        const json& tiers = root.at("tiers");
        const std::size_t count = std::min<std::size_t>(tiers.size(), static_cast<std::size_t>(kTierCount));
        for (std::size_t i = 0; i < count; ++i) {
            const json& t = tiers.at(i);
            Read(t, "name", config.tiers[i].name);
            Read(t, "minLevel", config.tiers[i].minLevel);
            ReadColor(t, "color", config.tiers[i].color);
        }
    }

    const json& tools = Child(root, "tools");
    const char* keys[kToolCount] = {"sword", "axe", "pickaxe", "hands"};
    for (int i = 0; i < kToolCount; ++i) {
        const json& t = Child(tools, keys[i]);
        ToolConfig& tool = config.tools[static_cast<std::size_t>(i)];
        Read(t, "name", tool.name);
        Read(t, "description", tool.description);
        Read(Child(t, "recipe"), "wood", tool.recipeWood);
        Read(t, "swingsPerSecond", tool.swingsPerSecond);
        Read(t, "reach", tool.reach);
        Read(t, "hitRadius", tool.hitRadius);
        Read(t, "impactTime", tool.impactTime);
        ReadTierArray(t, "damage", tool.damage);
        ReadTierArray(t, "woodGathering", tool.woodGathering);
        ReadTierArray(t, "stoneGathering", tool.stoneGathering);
    }

    ValidateEquipmentConfig(config);
    TraceLog(LOG_INFO, "CONFIG: Loaded '%s' (version %d)", path.c_str(), config.version);
    return true;
}

void ValidateEquipmentConfig(EquipmentConfig& config) {
    int previous = 1;
    for (TierConfig& tier : config.tiers) {
        tier.minLevel = std::max(previous, tier.minLevel);  // thresholds must not go down
        previous = tier.minLevel;
        if (tier.name.empty()) tier.name = "Tier";
    }
    config.tiers[0].minLevel = 1;
    for (ToolConfig& tool : config.tools) {
        tool.recipeWood = std::max(0, tool.recipeWood);
        tool.swingsPerSecond = std::clamp(tool.swingsPerSecond, 0.2f, 10.0f);
        tool.reach = std::clamp(tool.reach, 0.0f, 300.0f);
        tool.hitRadius = std::clamp(tool.hitRadius, 4.0f, 300.0f);
        tool.impactTime = std::clamp(tool.impactTime, 0.05f, 0.95f);
        for (int i = 0; i < kTierCount; ++i) {
            const std::size_t k = static_cast<std::size_t>(i);
            tool.damage[k] = std::max(0.0f, tool.damage[k]);
            tool.woodGathering[k] = std::max(0.0f, tool.woodGathering[k]);
            tool.stoneGathering[k] = std::max(0.0f, tool.stoneGathering[k]);
        }
        if (tool.name.empty()) tool.name = "Tool";
    }
}

bool LoadBuildingsConfig(const std::string& path, BuildingsConfig& config) {
    std::ifstream file(path);
    if (!file) {
        TraceLog(LOG_WARNING, "CONFIG: Could not open '%s', using built-in building defaults", path.c_str());
        return false;
    }
    const json root = json::parse(file, nullptr, /*allow_exceptions=*/false);
    if (root.is_discarded() || !root.is_object()) {
        TraceLog(LOG_ERROR, "CONFIG: '%s' is not valid JSON, using built-in building defaults", path.c_str());
        return false;
    }
    Read(root, "version", config.version);

    const json& pl = Child(root, "placement");
    BuildingPlacementConfig& placement = config.placement;
    Read(pl, "maxRange", placement.maxRange);
    Read(pl, "snapGrid", placement.snapGrid);
    Read(pl, "chestInteractRange", placement.chestInteractRange);
    Read(pl, "landmarkClearance", placement.landmarkClearance);
    Read(pl, "spawnClearPadding", placement.spawnClearPadding);
    Read(pl, "protectedPadding", placement.protectedPadding);
    Read(pl, "refundRatio", placement.refundRatio);

    if (root.contains("buildings") && !root.at("buildings").is_object()) {
        TraceLog(LOG_WARNING, "CONFIG: 'buildings' in '%s' must be an object, keeping defaults", path.c_str());
    }
    const json& bmap = Child(root, "buildings");
    const std::array<std::pair<BuildingKind, const char*>, kBuildingKindCount> keys{{
        {BuildingKind::Spike, "spike_block"},
        {BuildingKind::Wall, "wooden_wall"},
        {BuildingKind::Windmill, "windmill"},
        {BuildingKind::Chest, "storage_chest"},
    }};
    for (const auto& [kind, expectedKey] : keys) {
        if (!bmap.contains(expectedKey)) continue;
        if (!bmap.at(expectedKey).is_object()) {
            TraceLog(LOG_WARNING, "CONFIG: building '%s' must be an object, keeping default", expectedKey);
            continue;
        }
        const json& node = bmap.at(expectedKey);
        BuildingSpec& s = config.specs[static_cast<std::size_t>(kind)];
        s.id = expectedKey;
        Read(node, "name", s.name);
        Read(node, "description", s.description);
        const json& cost = Child(node, "cost");
        Read(cost, "wood", s.wood);
        Read(cost, "stone", s.stone);
        Read(cost, "gold", s.gold);
        Read(node, "maxHp", s.hp);
        Read(node, "limit", s.limit);
        Read(node, "radius", s.radius);
        Read(node, "solid", s.solid);
        if (node.contains("selectionBox")) {
            if (!node.at("selectionBox").is_object()) {
                TraceLog(LOG_WARNING, "CONFIG: '%s.selectionBox' must be an object, keeping default", expectedKey);
            } else {
                const json& box = node.at("selectionBox");
                Read(box, "offsetX", s.selectionBox.offsetX);
                Read(box, "offsetY", s.selectionBox.offsetY);
                Read(box, "width", s.selectionBox.width);
                Read(box, "height", s.selectionBox.height);
            }
        }
        Read(node, "damage", s.damage);
        Read(node, "hitCooldown", s.hitCooldown);
        Read(node, "knockback", s.knockback);
        Read(node, "triggerPadding", s.triggerPadding);
        Read(node, "productionInterval", s.productionInterval);
        Read(node, "goldPerCycle", s.goldPerCycle);
        Read(node, "storageSlots", s.storageSlots);
    }
    for (const auto& [key, val] : bmap.items()) {
        (void)val;
        bool known = false;
        for (const auto& [k, expectedKey] : keys) {
            (void)k;
            if (key == expectedKey) {
                known = true;
                break;
            }
        }
        if (!known) TraceLog(LOG_WARNING, "CONFIG: Unknown building key '%s' in '%s' (ignored)", key.c_str(), path.c_str());
    }

    ValidateBuildingsConfig(config);
    TraceLog(LOG_INFO, "CONFIG: Loaded '%s' (version %d)", path.c_str(), config.version);
    return true;
}

void ValidateBuildingsConfig(BuildingsConfig& config) {
    BuildingPlacementConfig& p = config.placement;
    p.maxRange = std::clamp(p.maxRange, 40.0f, 2000.0f);
    p.snapGrid = std::clamp(p.snapGrid, 1.0f, 128.0f);
    p.chestInteractRange = std::clamp(p.chestInteractRange, 32.0f, 600.0f);
    p.landmarkClearance = std::clamp(p.landmarkClearance, 0.0f, 1500.0f);
    p.spawnClearPadding = std::clamp(p.spawnClearPadding, 0.0f, 300.0f);
    p.protectedPadding = std::clamp(p.protectedPadding, 0.0f, 300.0f);
    p.refundRatio = std::clamp(p.refundRatio, 0.0f, 1.0f);

    const BuildingsConfig defaults = BuildingsConfig::Defaults();
    for (int i = 0; i < kBuildingKindCount; ++i) {
        const BuildingKind kind = static_cast<BuildingKind>(i);
        BuildingSpec& s = config.specs[static_cast<std::size_t>(i)];
        const BuildingSpec& def = defaults.Spec(kind);
        if (s.id.empty()) s.id = def.id;
        if (s.name.empty()) {
            TraceLog(LOG_WARNING, "CONFIG: Building '%s' had empty name, restoring default", s.id.c_str());
            s.name = def.name;
        }
        if (s.description.empty()) s.description = def.description;
        s.wood = std::max(0, s.wood);
        s.stone = std::max(0, s.stone);
        s.gold = std::max(0, s.gold);
        if (s.hp <= 0) {
            TraceLog(LOG_WARNING, "CONFIG: Building '%s' maxHp <= 0, clamping to 1", s.id.c_str());
            s.hp = 1;
        }
        s.limit = std::clamp(s.limit, 0, 500);
        s.radius = std::clamp(s.radius, 6.0f, 200.0f);
        s.selectionBox.width = std::clamp(s.selectionBox.width, s.radius * 1.5f, 400.0f);
        s.selectionBox.height = std::clamp(s.selectionBox.height, s.radius * 1.5f, 400.0f);
        s.damage = std::max(0.0f, s.damage);
        s.hitCooldown = std::clamp(s.hitCooldown, 0.05f, 60.0f);
        s.knockback = std::clamp(s.knockback, 0.0f, 1000.0f);
        s.triggerPadding = std::clamp(s.triggerPadding, 0.0f, 120.0f);
        s.productionInterval = std::clamp(s.productionInterval, 1.0f, 3600.0f);
        s.goldPerCycle = std::max(0, s.goldPerCycle);
        if (kind == BuildingKind::Chest) {
            if (s.storageSlots < 1 || s.storageSlots > kMaxChestSlots) {
                TraceLog(LOG_WARNING, "CONFIG: Chest storageSlots %d out of 1..%d, clamping", s.storageSlots, kMaxChestSlots);
            }
            s.storageSlots = std::clamp(s.storageSlots, 1, kMaxChestSlots);
        } else {
            s.storageSlots = std::clamp(s.storageSlots, 0, kMaxChestSlots);
        }
    }
}

}  // namespace elymon
