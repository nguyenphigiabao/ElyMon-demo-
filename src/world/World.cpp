#include "world/World.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "world/Noise.h"

namespace elymon {

using namespace elymon::math;

RenderLayer LayerOf(PropKind kind) {
    switch (kind) {
        case PropKind::Tree:
        case PropKind::WallTree: return RenderLayer::Canopy;
        case PropKind::Rock:
        case PropKind::Log:
        case PropKind::Bush:
        case PropKind::BerryBush:
        case PropKind::Reed: return RenderLayer::Object;
        default: return RenderLayer::Ground;
    }
}

RenderLayer LayerOf(const WorldProp& prop) {
    if (prop.kind != PropKind::Scenery) return LayerOf(prop.kind);
    switch (Scenery(prop.style).layer) {
        case SceneryLayer::Canopy: return RenderLayer::Canopy;
        case SceneryLayer::Object: return RenderLayer::Object;
        default: return RenderLayer::Ground;
    }
}

bool IsSolidProp(const WorldProp& prop) {
    return prop.kind == PropKind::Scenery ? Scenery(prop.style).solid : IsSolidPlacement(prop.kind);
}

bool IsResourceProp(const WorldProp& prop) {
    if (prop.kind == PropKind::Scenery) return Scenery(prop.style).resource != SceneryResource::None;
    return prop.kind == PropKind::Tree || prop.kind == PropKind::Log || prop.kind == PropKind::Rock;
}

bool IsSolidPlacement(PropKind kind) {
    return kind == PropKind::Tree || kind == PropKind::Rock || kind == PropKind::Bush || kind == PropKind::Log ||
           kind == PropKind::BerryBush;
}

int VariantCount(PropKind kind) {
    switch (kind) {
        case PropKind::Pebble:
        case PropKind::Log:
        case PropKind::GroundPatch:
        case PropKind::LilyPad:
        case PropKind::BerryBush: return 2;
        case PropKind::Tree:
        case PropKind::WallTree: return 4;  // apple, blossom, oak, birch (Phase 4A)
        case PropKind::Count: return 1;
        default: return 3;
    }
}

// ---------------------------------------------------------------------------------------------
// Ecology builder: places the props of one layout. Reads only const data (config, terrain grids,
// static props), so a biome shift can prepare the next layout on a worker thread.
// ---------------------------------------------------------------------------------------------
namespace {

class EcologyBuilder {
public:
    EcologyBuilder(const WorldConfig& config, const Terrain& terrain, Vector2 spawn, const std::vector<WorldProp>& statics,
                   const std::vector<ClearCircle>& protectedAreas)
        : config_(config), terrain_(terrain), spawn_(spawn), protected_(protectedAreas), statics_(statics.size()) {
        solid_.Init(config.width, config.height, config.gridCellSize);
        collider_.Init(config.width, config.height, config.gridCellSize);
        for (const WorldProp& p : statics) Add(p);
    }

    std::vector<WorldProp> Take() {
        return {props_.begin() + static_cast<long>(statics_), props_.end()};
    }

    void Region(int region, Biome biome, int index) {
        region_ = region;
        // One RNG stream per region and layout. The first layout of the centre keeps the 4A-1 seed.
        const std::uint32_t seed = index == 0 && region == 0
                                       ? config_.seed
                                       : config_.seed ^ (0x9E3779B9u * static_cast<std::uint32_t>(index + 1)) ^
                                             (0x85EBCA6Bu * static_cast<std::uint32_t>(region + 1)) ^
                                             (0xC2B2AE35u * static_cast<std::uint32_t>(static_cast<int>(biome) + 1));
        std::mt19937 rng(seed);
        if (biome == Biome::VerdantForest) {
            Verdant(rng);
        } else {
            Outer(biome, rng);
        }
    }

private:
    // --- placement helpers -----------------------------------------------------------------
    void Add(const WorldProp& prop) {
        const int id = static_cast<int>(props_.size());
        props_.push_back(prop);
        if (IsSolidProp(prop)) {
            solid_.Insert(id, prop.position);
            maxSolid_ = std::max(maxSolid_, prop.radius);
        }
        if (prop.colliderRadius > 0.0f) {
            collider_.Insert(id, prop.position);
            maxCollider_ = std::max(maxCollider_, prop.colliderRadius);
        }
    }

    void AddEcology(WorldProp prop) {
        prop.ecology = true;
        Add(prop);
    }

    bool CanPlaceSolid(Vector2 position, float radius) {
        const float reach = radius + maxSolid_ + config_.propPadding;
        scratch_.clear();
        solid_.Query({position.x - reach, position.y - reach, reach * 2.0f, reach * 2.0f}, scratch_);
        for (int id : scratch_) {
            const WorldProp& other = props_[static_cast<std::size_t>(id)];
            const float minDistance = radius + other.radius + config_.propPadding;
            if (DistanceSq(position, other.position) < minDistance * minDistance) return false;
        }
        return true;
    }

    // Two colliders are either far enough apart for the player (and pets) to walk between them, or
    // not at all - no narrow pinch where a circle could get squeezed.
    bool LeavesPassage(Vector2 position, float collider) {
        if (collider <= 0.0f) return true;
        const float passage = 80.0f;  // > player diameter (68)
        const float reach = collider + maxCollider_ + passage;
        scratch_.clear();
        collider_.Query({position.x - reach, position.y - reach, reach * 2.0f, reach * 2.0f}, scratch_);
        for (int id : scratch_) {
            const WorldProp& other = props_[static_cast<std::size_t>(id)];
            if (Distance(position, other.position) - collider - other.colliderRadius < passage) return false;
        }
        return true;
    }

    bool Protected(Vector2 p, float radius) const {
        for (const ClearCircle& c : protected_) {
            if (Distance(p, c.center) < c.radius + radius) return true;
        }
        return false;
    }

    Rectangle Area() const {
        Rectangle a = terrain_.Valid() ? terrain_.RegionBounds(region_) : Rectangle{0.0f, 0.0f, config_.width, config_.height};
        a = Expand(a, 300.0f);
        a.x = std::max(a.x, 0.0f);
        a.y = std::max(a.y, 0.0f);
        a.width = std::min(a.width, config_.width - a.x);
        a.height = std::min(a.height, config_.height - a.y);
        return a;
    }

    // Counts in the data are for a biome's own region; a bigger or smaller region gets more or fewer.
    int Scaled(int count, Biome home) const {
        if (!terrain_.Valid()) return count;
        const float own = terrain_.RegionArea(static_cast<int>(home));
        const float here = terrain_.RegionArea(region_);
        // Counts are per 14 400^2 map: a bigger map keeps the same density (Phase 4B map growth).
        return own > 1.0f ? static_cast<int>(static_cast<float>(count) * here / own * terrain_.AreaScale() + 0.5f) : count;
    }

    WorldProp MakeProp(PropKind kind, Vector2 position, float radius, std::mt19937& rng) const {
        std::uniform_real_distribution<float> unit(0.0f, 1.0f);
        std::uniform_int_distribution<int> variantDist(0, VariantCount(kind) - 1);
        const GreenForestConfig& f = config_.greenForest;
        WorldProp prop;
        prop.kind = kind;
        prop.variant = static_cast<std::uint8_t>(variantDist(rng));
        prop.position = position;
        prop.radius = radius;
        // Rocks, pebbles, bushes and reeds are lit from the top-left, so they only get a small tilt.
        const bool lit = kind == PropKind::Rock || kind == PropKind::Pebble || kind == PropKind::Reed ||
                         kind == PropKind::BerryBush;
        prop.rotation = lit ? (unit(rng) - 0.5f) * 30.0f : unit(rng) * 360.0f;
        if (kind == PropKind::Reed) prop.rotation = (unit(rng) - 0.5f) * 16.0f;
        prop.phase = unit(rng) * kTau;
        if (kind == PropKind::Tree) prop.colliderRadius = radius * f.treeTrunkColliderRatio;
        if (kind == PropKind::Rock) prop.colliderRadius = radius * f.rockColliderRatio;
        if (kind == PropKind::Log) prop.colliderRadius = radius * f.logColliderRatio;
        return prop;
    }

    // --- Verdant Forest (4A-1 rules, now usable in any region) ------------------------------
    float VerdantWeight(PropKind kind, Vector2 p, float radius) const {
        const Terrain& t = terrain_;
        if (!t.Valid()) return 1.0f;
        const float inside = t.RegionWeight(p, region_);
        const float water = t.Water(p);
        const float path = t.Path(p);
        const float forest = t.Forest(p);
        if (t.Edge(p) < radius + 40.0f) return 0.0f;
        const bool solid = IsSolidPlacement(kind);
        if (solid) {
            if (inside < 0.78f) return 0.0f;
            if (water > -(radius * 0.55f + 14.0f)) return 0.0f;
            // Leave a gap wide enough for the player between a collider and the water / world border.
            const float collider = kind == PropKind::Tree ? radius * 0.3f : kind == PropKind::Bush || kind == PropKind::BerryBush ? 0.0f : radius;
            if (t.Free(p) < collider + 96.0f) return 0.0f;
            // Trunks and rocks stay off the trails (canopies may hang over them).
            if (path < (kind == PropKind::Tree ? radius * 0.3f : radius * 0.8f + 6.0f)) return 0.0f;
        } else if (inside < 0.5f) {
            return 0.0f;
        }
        auto meadow = [&]() { return 1.0f - forest; };
        switch (kind) {
            case PropKind::Tree: return 0.10f + 0.90f * std::pow(forest, 1.3f);
            case PropKind::Log: return 0.25f + 0.75f * forest;
            case PropKind::Bush: return 0.3f + 0.7f * (1.0f - std::fabs(forest - 0.5f) * 2.0f);
            case PropKind::BerryBush: return forest > 0.7f ? 0.1f : 0.25f + 0.75f * (1.0f - std::fabs(forest - 0.35f) * 2.5f);
            case PropKind::Rock: return 0.45f + 0.55f * (water > -260.0f ? 1.0f : 0.0f);  // stones gather along the water
            case PropKind::GroundPatch: return water < -radius ? 1.0f : 0.0f;
            case PropKind::LeafDecal: return water < -24.0f && path > 0.0f ? 0.15f + 0.85f * forest : 0.0f;
            case PropKind::GrassTuft: return water < -8.0f && path > -4.0f ? 0.35f + 0.65f * meadow() : 0.0f;
            case PropKind::Flower:
                if (water < -12.0f && path > 6.0f) {
                    // Flowers grow in drifts across the meadows.
                    const float drift = noise::Fbm(config_.seed + 77u, p.x / 520.0f, p.y / 520.0f, 3);
                    return Clamp((drift - 0.45f) * 4.0f, 0.04f, 1.0f) * meadow() * meadow();
                }
                return 0.0f;
            case PropKind::Pebble: {
                if (water > -3.0f) return 0.0f;
                return path < 22.0f || water > -90.0f ? 1.0f : 0.18f;
            }
            default: return 1.0f;
        }
    }

    void VerdantProps(PropKind kind, const PropRange& range, std::mt19937& rng) {
        std::uniform_real_distribution<float> unit(0.0f, 1.0f);
        const bool solid = IsSolidPlacement(kind);
        const Rectangle area = Area();
        const int count = Scaled(range.count, Biome::VerdantForest);
        const int attempts = config_.placementAttempts * (solid ? 8 : 3);
        int placed = 0;
        for (int i = 0; i < count; ++i) {
            for (int attempt = 0; attempt < attempts; ++attempt) {
                const float radius = Lerp(range.minRadius, range.maxRadius, unit(rng));
                const float margin = (kind == PropKind::GroundPatch ? 0.0f : radius) + config_.edgeMargin;
                if (margin * 2.0f >= area.width || margin * 2.0f >= area.height) break;
                const Vector2 position{Lerp(area.x + margin, area.x + area.width - margin, unit(rng)),
                                       Lerp(area.y + margin, area.y + area.height - margin, unit(rng))};
                if (unit(rng) >= VerdantWeight(kind, position, radius)) continue;
                if (solid) {
                    if (Protected(position, radius)) continue;
                    if (!CanPlaceSolid(position, radius)) continue;
                }
                WorldProp prop = MakeProp(kind, position, radius, rng);
                if (solid && !LeavesPassage(position, prop.colliderRadius)) continue;
                AddEcology(prop);
                ++placed;
                break;
            }
        }
        if (placed < count) {
            TraceLog(LOG_INFO, "WORLD: region %d placed %d of %d props of kind %d", region_, placed, count, static_cast<int>(kind));
        }
    }

    void ShoreProps(PropKind kind, const PropRange& range, std::mt19937& rng) {
        // Reeds grow on the waterline, lily pads float on open lake water. Candidate samples come
        // straight from the terrain grid, so the search never wanders over dry land.
        const Terrain& t = terrain_;
        if (!t.Valid() || range.count <= 0) return;
        std::vector<Vector2> candidates;
        const float cell = t.CellSize();
        const Rectangle area = Area();
        for (int y = 0; y < t.Rows(); ++y) {
            for (int x = 0; x < t.Columns(); ++x) {
                const Vector2 p{static_cast<float>(x) * cell, static_cast<float>(y) * cell};
                if (!CheckCollisionPointRec(p, area)) continue;
                const float w = t.WaterGrid()[static_cast<std::size_t>(y * t.Columns() + x)];
                if (kind == PropKind::Reed ? (w > -30.0f && w < 26.0f) : (w > 34.0f)) {
                    if (t.RegionWeight(p, region_) > 0.6f && t.Edge(p) > 60.0f) candidates.push_back(p);
                }
            }
        }
        if (candidates.empty()) return;
        std::uniform_real_distribution<float> unit(0.0f, 1.0f);
        std::uniform_int_distribution<std::size_t> pick(0, candidates.size() - 1);
        const int count = Scaled(range.count, Biome::VerdantForest);
        for (int i = 0; i < count; ++i) {
            for (int attempt = 0; attempt < config_.placementAttempts; ++attempt) {
                const Vector2 base = candidates[pick(rng)];
                const Vector2 p{base.x + (unit(rng) - 0.5f) * cell, base.y + (unit(rng) - 0.5f) * cell};
                const float radius = Lerp(range.minRadius, range.maxRadius, unit(rng));
                const float w = t.Water(p);
                if (kind == PropKind::Reed) {
                    if (w < -24.0f || w > 20.0f) continue;
                    bool onFord = false;
                    for (const Terrain::Ford& ford : t.Fords()) {
                        onFord = onFord || Distance(p, ford.center) < ford.halfWidth + config_.terrain.fordRadius + 40.0f;
                    }
                    if (onFord) continue;
                    // Reeds come in clumps: skip spots far from the reed patches.
                    if (noise::Fbm(config_.seed + 91u, p.x / 300.0f, p.y / 300.0f, 2) < 0.42f) continue;
                } else {
                    if (w < radius + 18.0f || t.Water(p) - t.RiverWater(p) < radius) continue;  // lakes only
                    if (noise::Fbm(config_.seed + 93u, p.x / 240.0f, p.y / 240.0f, 2) < 0.46f) continue;
                }
                if (Distance(p, spawn_) < config_.spawnClearRadius) continue;
                AddEcology(MakeProp(kind, p, radius, rng));
                break;
            }
        }
    }

    void Verdant(std::mt19937& rng) {
        const GreenForestConfig& f = config_.greenForest;
        // Largest solid objects first so they get room; decals last (they may overlap).
        VerdantProps(PropKind::Tree, f.trees, rng);
        VerdantProps(PropKind::Rock, f.rocks, rng);
        VerdantProps(PropKind::Log, f.logs, rng);
        VerdantProps(PropKind::BerryBush, f.berryBushes, rng);
        VerdantProps(PropKind::Bush, f.bushes, rng);
        ShoreProps(PropKind::Reed, f.reeds, rng);
        ShoreProps(PropKind::LilyPad, f.lilyPads, rng);
        VerdantProps(PropKind::GroundPatch, f.groundPatches, rng);
        VerdantProps(PropKind::LeafDecal, f.leafDecals, rng);
        VerdantProps(PropKind::GrassTuft, f.grassTufts, rng);
        VerdantProps(PropKind::Flower, f.flowers, rng);
        VerdantProps(PropKind::Pebble, f.pebbles, rng);
    }

    // --- outer biomes (scenery table) -------------------------------------------------------
    float SceneryWeight(const SceneryDef& def, Vector2 p, float radius) const {
        const Terrain& t = terrain_;
        // Soft region edges: the stand thins out across the transition instead of stopping on a line.
        const float inside = t.RegionWeight(p, region_);
        if (inside < 0.45f) return 0.0f;
        float w = Clamp((inside - 0.45f) / 0.35f, 0.0f, 1.0f);
        if (t.Edge(p) < radius + 60.0f) return 0.0f;
        const float water = t.Water(p);
        const float collider = radius * def.colliderRatio;
        switch (def.water) {
            case SceneryWater::Shallow:
                if (water < 8.0f || water > 44.0f) return 0.0f;
                break;
            case SceneryWater::Shore:
                if (water > -(radius * 0.55f + 10.0f)) return 0.0f;
                w *= water > -220.0f ? 1.0f : 0.25f;
                break;
            case SceneryWater::NearWater:
                if (water > -(radius * 0.4f + 20.0f) || water < -420.0f) return 0.0f;
                break;
            default:
                if (water > -(radius * 0.55f + 14.0f)) return 0.0f;
                break;
        }
        if (collider > 0.0f && t.Free(p) < collider + 96.0f) return 0.0f;
        if (collider > 0.0f && t.Path(p) < radius * 0.7f) return 0.0f;
        if (def.layer == SceneryLayer::Canopy && t.Path(p) < radius * 0.3f) return 0.0f;
        if (def.solid && Protected(p, radius)) return 0.0f;
        const float forest = t.Forest(p);
        if (def.forestBias >= 0.0f) {
            w *= Lerp(1.0f - def.forestBias, 1.0f, forest);
        } else {
            w *= Lerp(1.0f, 1.0f + def.forestBias, forest);
        }
        return w;
    }

    void Outer(Biome biome, std::mt19937& rng) {
        std::uniform_real_distribution<float> unit(0.0f, 1.0f);
        const auto& table = SceneryTable();
        const Rectangle area = Area();
        if (biome == Biome::ShadowWoods) WallTrees(rng);
        for (std::size_t s = 0; s < table.size(); ++s) {
            const SceneryDef& def = table[s];
            if (def.biome != biome) continue;
            const int count = Scaled(static_cast<int>(static_cast<float>(def.count) * config_.sceneryDensity + 0.5f), biome);
            const int attempts = def.water == SceneryWater::Dry ? 160 : 1600;  // water-bound props are rare spots
            int placed = 0;
            for (int i = 0; i < count; ++i) {
                for (int attempt = 0; attempt < attempts; ++attempt) {
                    const float radius = Lerp(def.minRadius, def.maxRadius, unit(rng));
                    const Vector2 p{area.x + unit(rng) * area.width, area.y + unit(rng) * area.height};
                    if (unit(rng) >= SceneryWeight(def, p, radius)) continue;
                    if (def.solid && !CanPlaceSolid(p, radius)) continue;
                    WorldProp prop;
                    prop.kind = PropKind::Scenery;
                    prop.style = static_cast<std::uint16_t>(s);
                    prop.variant = static_cast<std::uint8_t>(std::min(def.variants - 1, static_cast<int>(unit(rng) * static_cast<float>(def.variants))));
                    prop.position = p;
                    prop.radius = radius;
                    prop.rotation = def.rotates ? unit(rng) * 360.0f : (unit(rng) - 0.5f) * 20.0f;
                    prop.phase = unit(rng) * kTau;
                    prop.colliderRadius = radius * def.colliderRatio;
                    if (prop.colliderRadius > 0.0f && !LeavesPassage(p, prop.colliderRadius)) continue;
                    AddEcology(prop);
                    ++placed;
                    break;
                }
            }
            if (placed < count * 8 / 10) TraceLog(LOG_INFO, "WORLD: region %d scenery '%s' %d of %d", region_, def.name, placed, count);
        }
    }

    // The Shadow Woods end at the world border in a dense, overlapping band of dark canopies. They
    // have no trunk or collider (the terrain border blocks movement) and are not resource nodes.
    void WallTrees(std::mt19937& rng) {
        const Terrain& t = terrain_;
        const PropRange& range = config_.greenForest.wallTrees;
        if (!t.Valid() || range.count <= 0) return;
        std::uniform_real_distribution<float> unit(0.0f, 1.0f);
        const float band = config_.terrain.frontierBand;
        const float step = std::max(60.0f, range.minRadius * 1.05f);
        const Rectangle area = Area();
        int placed = 0;
        for (float y = area.y; y < area.y + area.height && placed < range.count; y += step) {
            for (float x = area.x; x < area.x + area.width && placed < range.count; x += step) {
                const Vector2 p{x + (unit(rng) - 0.5f) * step * 0.8f, y + (unit(rng) - 0.5f) * step * 0.8f};
                const float edge = t.Edge(p);
                if (edge > 40.0f || edge < -band) continue;
                if (t.RegionWeight(p, region_) < 0.5f || p.x < 0.0f || p.y < 0.0f || p.x > config_.width || p.y > config_.height) continue;
                const float radius = Lerp(range.minRadius, range.maxRadius, unit(rng));
                WorldProp tree = MakeProp(PropKind::WallTree, p, radius, rng);
                tree.variant = static_cast<std::uint8_t>(unit(rng) < 0.7f ? 2 : 3);  // oak and birch only: no fruit or blossom
                tree.colliderRadius = 0.0f;
                AddEcology(tree);
                ++placed;
            }
        }
    }

    const WorldConfig& config_;
    const Terrain& terrain_;
    Vector2 spawn_;
    const std::vector<ClearCircle>& protected_;
    std::size_t statics_;
    std::vector<WorldProp> props_;
    SpatialGrid solid_;
    SpatialGrid collider_;
    float maxSolid_ = 0.0f;
    float maxCollider_ = 0.0f;
    std::vector<int> scratch_;
    int region_ = 0;
};

}  // namespace

std::vector<WorldProp> World::BuildEcology(const WorldConfig& config, const Terrain& terrain, Vector2 spawn,
                                           const std::vector<WorldProp>& statics,
                                           const std::vector<ClearCircle>& protectedAreas,
                                           const BiomeAssignment& assignment, int index) {
    EcologyBuilder builder(config, terrain, spawn, statics, protectedAreas);
    // The centre first (the camp's surroundings), then the outer regions.
    for (int r = 0; r < kRegionCount; ++r) builder.Region(r, assignment[static_cast<std::size_t>(r)], index);
    return builder.Take();
}

// ---------------------------------------------------------------------------------------------

void World::Generate(const WorldConfig& config) {
    buildings_.clear();
    config_ = config;
    props_.clear();
    spawn_ = {config_.width * 0.5f, config_.height * 0.5f};
    shiftRevision_ = 0;
    pendingProps_ = 0;

    // Phase 4A: the terrain (regions, water, river, fords, trails, border) comes first; every prop
    // asks it where it may stand. Same seed -> same terrain -> same props.
    terrain_.Generate(config_, spawn_, TrainingCenter(), config_.training.enabled ? config_.training.radius : 0.0f);
    PlaceStatics();
    const BiomeAssignment first = AssignmentFor(0);
    SetEcology(BuildEcology(config_, terrain_, spawn_, StaticProps(), ProtectedAreas(), first, 0), first);

    TraceLog(LOG_INFO,
             "WORLD: %.0fx%.0f - 6 regions, %d lakes/pools, %d islands, %d fords - %d trees, %d rocks, %d logs, "
             "%d bushes, %d scenery, %d props total",
             config_.width, config_.height, static_cast<int>(terrain_.Lakes().size()),
             static_cast<int>(terrain_.Islands().size()), static_cast<int>(terrain_.Fords().size()),
             CountOf(PropKind::Tree), CountOf(PropKind::Rock), CountOf(PropKind::Log), CountOf(PropKind::Bush),
             CountOf(PropKind::Scenery), static_cast<int>(props_.size()));
}

void World::PlaceStatics() {
    // Props tied to the terrain, whatever biome surrounds them.
    std::mt19937 rng(config_.seed ^ 0x57A71Cu);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    const PropRange& range = config_.greenForest.logs;
    auto overlaps = [&](Vector2 p, float r) {
        for (const WorldProp& o : props_) {
            if (Distance(p, o.position) < r + o.radius + config_.propPadding) return true;
        }
        return false;
    };
    // A ring of fallen logs inside the camp clearing, so a new player (or one who just respawned)
    // can gather Wood with bare hands right away, in any biome.
    const int count = config_.greenForest.spawnLogs;
    const float inner = std::max(150.0f, config_.spawnClearRadius * 0.45f);
    const float outer = std::max(inner + 40.0f, config_.spawnClearRadius * 0.9f);
    for (int i = 0; i < count; ++i) {
        for (int attempt = 0; attempt < config_.placementAttempts; ++attempt) {
            const float radius = Lerp(range.minRadius, range.maxRadius, unit(rng));
            const float angle = kTau * (static_cast<float>(i) + unit(rng) * 0.6f) / static_cast<float>(count);
            const Vector2 position = Add(spawn_, Scale(FromAngle(angle), Lerp(inner, outer, unit(rng))));
            if (overlaps(position, radius)) continue;
            if (terrain_.Valid() && terrain_.Path(position) < radius * 0.8f) continue;  // keep the trail heads open
            WorldProp log;
            log.kind = PropKind::Log;
            log.variant = static_cast<std::uint8_t>(i % 2);
            log.position = position;
            log.radius = radius;
            log.rotation = unit(rng) * 360.0f;
            log.phase = unit(rng) * kTau;
            log.colliderRadius = radius * config_.greenForest.logColliderRatio;
            props_.push_back(log);
            break;
        }
    }
    // Flat stones across every ford show where the river can be crossed.
    for (const Terrain::Ford& ford : terrain_.Fords()) {
        const Vector2 side{-ford.across.y, ford.across.x};
        for (int i = 0; i < 6; ++i) {
            const float t = (static_cast<float>(i) + 0.5f) / 6.0f * 2.0f - 1.0f;
            WorldProp stone;
            stone.kind = PropKind::Pebble;
            stone.variant = static_cast<std::uint8_t>(i % 2);
            stone.position = Add(Add(ford.center, Scale(ford.across, t * (ford.halfWidth + 20.0f))), Scale(side, (unit(rng) - 0.5f) * 46.0f));
            stone.radius = 15.0f + unit(rng) * 7.0f;
            stone.rotation = (unit(rng) - 0.5f) * 30.0f;
            props_.push_back(stone);
        }
    }
    staticCount_ = props_.size();
}

std::vector<ClearCircle> World::ProtectedAreas() const {
    std::vector<ClearCircle> areas{{spawn_, config_.spawnClearRadius}};
    if (config_.training.enabled) areas.push_back({TrainingCenter(), config_.training.radius});
    for (int r = 1; r < kRegionCount; ++r) areas.push_back({terrain_.RegionLandmark(r), buildingsConfig_.placement.landmarkClearance});
    for (const Building& b : buildings_) {
        areas.push_back({b.position, BuildingSpecOf(b.kind).radius + buildingsConfig_.placement.protectedPadding});
    }
    return areas;
}

BiomeAssignment World::AssignmentFor(int index) const {
    BiomeAssignment a = IdentityAssignment();
    // Every shift moves each biome to another region; the Azure Coast stays with the sea (R1, R4).
    std::array<int, 5> regions{0, 1, 2, 3, 5};
    for (int k = 1; k <= index; ++k) {
        std::mt19937 rng(config_.seed ^ (0x2545F491u * static_cast<std::uint32_t>(k)));
        BiomeAssignment next = a;
        for (int attempt = 0; attempt < 200; ++attempt) {
            std::array<Biome, 5> biomes{};
            for (int i = 0; i < 5; ++i) biomes[static_cast<std::size_t>(i)] = a[static_cast<std::size_t>(regions[static_cast<std::size_t>(i)])];
            std::shuffle(biomes.begin(), biomes.end(), rng);
            bool moved = true;
            for (int i = 0; i < 5; ++i) moved = moved && biomes[static_cast<std::size_t>(i)] != a[static_cast<std::size_t>(regions[static_cast<std::size_t>(i)])];
            if (!moved) continue;
            for (int i = 0; i < 5; ++i) next[static_cast<std::size_t>(regions[static_cast<std::size_t>(i)])] = biomes[static_cast<std::size_t>(i)];
            break;
        }
        a = next;
    }
    return a;
}

void World::SetEcology(std::vector<WorldProp> ecology, const BiomeAssignment& assignment) {
    props_.resize(staticCount_);
    for (WorldProp& p : ecology) {
        p.ecology = true;
        p.shift = PropShift::None;
        p.fade = 1.0f;
        props_.push_back(p);
    }
    terrain_.SetAssignment(assignment);
    pendingProps_ = 0;
    ++shiftRevision_;
    RebuildGrids();
}

void World::BeginShift(std::vector<WorldProp> next, const BiomeAssignment& assignment) {
    for (std::size_t i = staticCount_; i < props_.size(); ++i) {
        if (props_[i].ecology) props_[i].shift = PropShift::Withering;
    }
    for (WorldProp& p : next) {
        p.ecology = true;
        p.shift = PropShift::Growing;
        p.fade = 0.0f;
        p.active = false;  // no collision until the front reaches it and the spot is clear
        props_.push_back(p);
        AddToGrids(static_cast<int>(props_.size() - 1));
    }
    terrain_.BeginShift(assignment);
}

void World::UpdateShift(float progress, const std::vector<ClearCircle>& occupied, Vector2 player,
                        const std::function<bool(int)>& busy) {
    terrain_.SetShiftProgress(Clamp(progress, 0.0f, 1.0f));
    for (std::size_t i = staticCount_; i < props_.size(); ++i) {
        WorldProp& p = props_[i];
        if (p.shift == PropShift::None || p.shift == PropShift::Lingering) continue;
        const float local = terrain_.LocalShift(p.position);
        if (p.shift == PropShift::Withering) {
            // A node being harvested next to the player stays until it is used up or left behind.
            if (IsResourceProp(p) && busy && busy(static_cast<int>(i)) && Distance(p.position, player) < 1600.0f) {
                p.shift = PropShift::Lingering;
                p.fade = 1.0f;
                continue;
            }
            p.fade = 1.0f - local;
            if (local >= 0.5f) p.active = false;
        } else {  // Growing
            p.fade = local;
            if (local >= 0.5f && !p.active && p.colliderRadius <= 0.0f) p.active = true;
            if (local >= 0.5f && !p.active && p.colliderRadius > 0.0f) {
                bool clear = true;
                for (const ClearCircle& c : occupied) clear = clear && Distance(c.center, p.position) > c.radius + p.colliderRadius + 6.0f;
                if (clear) {
                    // Never on top of an old obstacle that is still standing (a lingering node).
                    std::vector<int> near;
                    QueryColliders(p.position, p.colliderRadius, near);
                    for (int id : near) {
                        const WorldProp& o = props_[static_cast<std::size_t>(id)];
                        if (static_cast<std::size_t>(id) != i && o.active && o.shift != PropShift::Growing &&
                            Distance(o.position, p.position) < o.colliderRadius + p.colliderRadius) {
                            clear = false;
                        }
                    }
                }
                if (clear) {
                    p.active = true;
                } else {
                    p.fade = std::min(p.fade, 0.3f);  // a faint sapling until the spot is free
                }
            }
        }
    }
}

std::vector<int> World::EndShift() {
    terrain_.EndShift();
    for (std::size_t i = staticCount_; i < props_.size(); ++i) {
        WorldProp& p = props_[i];
        if (p.shift == PropShift::Growing && (p.active || p.colliderRadius <= 0.0f)) {
            p.shift = PropShift::None;
            p.fade = 1.0f;
            p.active = true;
        }
    }
    ++shiftRevision_;
    return Compact();
}

std::vector<int> World::SettleShift(const std::vector<ClearCircle>& occupied, Vector2 player, const std::function<bool(int)>& busy) {
    if (pendingProps_ == 0) return {};
    bool remove = false;
    for (std::size_t i = staticCount_; i < props_.size(); ++i) {
        WorldProp& p = props_[i];
        if (p.shift == PropShift::Lingering) {
            const bool keep = p.active && busy && busy(static_cast<int>(i)) && Distance(p.position, player) < 1600.0f;
            if (!keep) {
                p.shift = PropShift::Withering;
                remove = true;
            }
        } else if (p.shift == PropShift::Growing) {
            bool clear = true;
            for (const ClearCircle& c : occupied) clear = clear && Distance(c.center, p.position) > c.radius + p.colliderRadius + 6.0f;
            std::vector<int> near;
            QueryColliders(p.position, p.colliderRadius, near);
            for (int id : near) {
                const WorldProp& o = props_[static_cast<std::size_t>(id)];
                if (static_cast<std::size_t>(id) != i && o.active && Distance(o.position, p.position) < o.colliderRadius + p.colliderRadius) clear = false;
            }
            if (clear) {
                p.shift = PropShift::None;
                p.active = true;
                p.fade = 1.0f;
            }
        }
    }
    if (remove) return Compact();
    pendingProps_ = 0;
    for (std::size_t i = staticCount_; i < props_.size(); ++i) {
        if (props_[i].shift == PropShift::Growing || props_[i].shift == PropShift::Lingering) ++pendingProps_;
    }
    return {};
}

std::vector<int> World::Compact() {
    std::vector<int> remap(props_.size(), -1);
    std::vector<WorldProp> kept;
    kept.reserve(props_.size());
    for (std::size_t i = 0; i < props_.size(); ++i) {
        if (props_[i].shift == PropShift::Withering) continue;
        remap[i] = static_cast<int>(kept.size());
        kept.push_back(props_[i]);
    }
    props_ = std::move(kept);
    pendingProps_ = 0;
    for (std::size_t i = staticCount_; i < props_.size(); ++i) {
        if (props_[i].shift == PropShift::Growing || props_[i].shift == PropShift::Lingering) ++pendingProps_;
    }
    RebuildGrids();
    return remap;
}

void World::RebuildGrids() {
    visualGrid_.Init(config_.width, config_.height, config_.gridCellSize);
    colliderGrid_.Init(config_.width, config_.height, config_.gridCellSize);
    maxVisualRadius_ = 0.0f;
    maxColliderRadius_ = 0.0f;
    for (std::size_t i = 0; i < props_.size(); ++i) AddToGrids(static_cast<int>(i));
}

void World::AddToGrids(int id) {
    const WorldProp& prop = props_[static_cast<std::size_t>(id)];
    visualGrid_.Insert(id, prop.position);
    maxVisualRadius_ = std::max(maxVisualRadius_, prop.radius);
    if (prop.colliderRadius > 0.0f) {
        colliderGrid_.Insert(id, prop.position);
        maxColliderRadius_ = std::max(maxColliderRadius_, prop.colliderRadius);
    }
}

Vector2 World::TrainingCenter() const {
    return {spawn_.x + config_.training.offsetX, spawn_.y + config_.training.offsetY};
}

void World::SetPropActive(int id, bool active) {
    if (id < 0 || id >= static_cast<int>(props_.size())) return;
    props_[static_cast<std::size_t>(id)].active = active;
}

Biome World::BiomeAt(Vector2 position) const { return terrain_.BiomeAt(position); }

void World::QueryVisible(Rectangle area, std::vector<int>& out) const {
    out.clear();
    visualGrid_.Query(Expand(area, maxVisualRadius_), out);
}

void World::QueryColliders(Vector2 center, float radius, std::vector<int>& out) const {
    out.clear();
    const float reach = radius + maxColliderRadius_;
    colliderGrid_.Query({center.x - reach, center.y - reach, reach * 2.0f, reach * 2.0f}, out);
}

const Building* World::FindBuilding(int id) const {
    for (const Building& b : buildings_) if (b.id == id) return &b;
    return nullptr;
}

int World::CountOf(PropKind kind) const {
    return static_cast<int>(
        std::count_if(props_.begin(), props_.end(), [kind](const WorldProp& p) { return p.kind == kind; }));
}

}  // namespace elymon
