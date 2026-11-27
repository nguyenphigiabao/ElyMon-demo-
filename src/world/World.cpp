#include "world/World.h"

#include <algorithm>

#include "core/MathUtils.h"

namespace elymon {

using namespace elymon::math;

RenderLayer LayerOf(PropKind kind) {
    switch (kind) {
        case PropKind::Tree: return RenderLayer::Canopy;
        case PropKind::Rock:
        case PropKind::Log:
        case PropKind::Bush: return RenderLayer::Object;
        default: return RenderLayer::Ground;
    }
}

bool IsSolidPlacement(PropKind kind) {
    return kind == PropKind::Tree || kind == PropKind::Rock || kind == PropKind::Bush || kind == PropKind::Log;
}

int VariantCount(PropKind kind) {
    switch (kind) {
        case PropKind::Pebble:
        case PropKind::Log:
        case PropKind::GroundPatch: return 2;
        case PropKind::Count: return 1;
        default: return 3;
    }
}

void World::Generate(const WorldConfig& config) {
    config_ = config;
    props_.clear();
    visualGrid_.Init(config_.width, config_.height, config_.gridCellSize);
    colliderGrid_.Init(config_.width, config_.height, config_.gridCellSize);
    solidGrid_.Init(config_.width, config_.height, config_.gridCellSize);
    spawn_ = {config_.width * 0.5f, config_.height * 0.5f};
    maxVisualRadius_ = 0.0f;
    maxColliderRadius_ = 0.0f;
    maxSolidRadius_ = 0.0f;

    // Deterministic: the same seed always produces the same forest.
    std::mt19937 rng(config_.seed);
    const GreenForestConfig& f = config_.greenForest;

    // Largest solid objects first so they get room; decals last (they may overlap).
    PlaceProps(PropKind::Tree, f.trees, rng);
    PlaceProps(PropKind::Rock, f.rocks, rng);
    PlaceSpawnLogs(f.spawnLogs, f.logs, rng);
    PlaceProps(PropKind::Log, f.logs, rng);
    PlaceProps(PropKind::Bush, f.bushes, rng);
    PlaceProps(PropKind::GroundPatch, f.groundPatches, rng);
    PlaceProps(PropKind::LeafDecal, f.leafDecals, rng);
    PlaceProps(PropKind::GrassTuft, f.grassTufts, rng);
    PlaceProps(PropKind::Flower, f.flowers, rng);
    PlaceProps(PropKind::Pebble, f.pebbles, rng);

    TraceLog(LOG_INFO,
             "WORLD: Green Forest %.0fx%.0f generated - %d trees, %d rocks, %d logs, %d bushes, %d props total",
             config_.width, config_.height, CountOf(PropKind::Tree), CountOf(PropKind::Rock), CountOf(PropKind::Log),
             CountOf(PropKind::Bush), static_cast<int>(props_.size()));
}

void World::PlaceProps(PropKind kind, const PropRange& range, std::mt19937& rng) {
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    const bool solid = IsSolidPlacement(kind);
    int placed = 0;

    for (int i = 0; i < range.count; ++i) {
        for (int attempt = 0; attempt < config_.placementAttempts; ++attempt) {
            const float radius = Lerp(range.minRadius, range.maxRadius, unit(rng));
            const float margin = (kind == PropKind::GroundPatch ? 0.0f : radius) + config_.edgeMargin;
            if (margin * 2.0f >= config_.width || margin * 2.0f >= config_.height) break;
            const Vector2 position{Lerp(margin, config_.width - margin, unit(rng)),
                                   Lerp(margin, config_.height - margin, unit(rng))};

            if (solid) {
                if (Distance(position, spawn_) < config_.spawnClearRadius + radius) continue;
                if (config_.training.enabled &&
                    Distance(position, TrainingCenter()) < config_.training.radius + radius) {
                    continue;
                }
                if (!CanPlaceSolid(position, radius)) continue;
            }

            AddProp(MakeProp(kind, position, radius, rng));
            ++placed;
            break;
        }
    }

    if (placed < range.count) {
        TraceLog(LOG_WARNING, "WORLD: Placed %d of %d props of kind %d (map too crowded)", placed, range.count,
                 static_cast<int>(kind));
    }
}

WorldProp World::MakeProp(PropKind kind, Vector2 position, float radius, std::mt19937& rng) const {
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    std::uniform_int_distribution<int> variantDist(0, VariantCount(kind) - 1);
    const GreenForestConfig& f = config_.greenForest;

    WorldProp prop;
    prop.kind = kind;
    prop.variant = static_cast<std::uint8_t>(variantDist(rng));
    prop.position = position;
    prop.radius = radius;
    // Rocks and pebbles are lit from the top-left, so they only get a small tilt.
    const bool lit = kind == PropKind::Rock || kind == PropKind::Pebble;
    prop.rotation = lit ? (unit(rng) - 0.5f) * 30.0f : unit(rng) * 360.0f;
    prop.phase = unit(rng) * kTau;
    if (kind == PropKind::Tree) prop.colliderRadius = radius * f.treeTrunkColliderRatio;
    if (kind == PropKind::Rock) prop.colliderRadius = radius * f.rockColliderRatio;
    if (kind == PropKind::Log) prop.colliderRadius = radius * f.logColliderRatio;
    return prop;
}

void World::PlaceSpawnLogs(int count, const PropRange& range, std::mt19937& rng) {
    // A ring of fallen logs inside the (otherwise empty) spawn clearing, so a new
    // player can start gathering Wood with bare hands right away.
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    const float inner = std::max(150.0f, config_.spawnClearRadius * 0.45f);
    const float outer = std::max(inner + 40.0f, config_.spawnClearRadius * 0.9f);
    for (int i = 0; i < count; ++i) {
        for (int attempt = 0; attempt < config_.placementAttempts; ++attempt) {
            const float radius = Lerp(range.minRadius, range.maxRadius, unit(rng));
            const float angle = kTau * (static_cast<float>(i) + unit(rng) * 0.6f) / static_cast<float>(count);
            const float dist = Lerp(inner, outer, unit(rng));
            const Vector2 position = Add(spawn_, Scale(FromAngle(angle), dist));
            if (!CanPlaceSolid(position, radius)) continue;
            AddProp(MakeProp(PropKind::Log, position, radius, rng));
            break;
        }
    }
}

Vector2 World::TrainingCenter() const {
    return {spawn_.x + config_.training.offsetX, spawn_.y + config_.training.offsetY};
}

void World::SetPropActive(int id, bool active) {
    if (id < 0 || id >= static_cast<int>(props_.size())) return;
    props_[static_cast<std::size_t>(id)].active = active;
}

bool World::CanPlaceSolid(Vector2 position, float radius) const {
    const float reach = radius + maxSolidRadius_ + config_.propPadding;
    scratch_.clear();
    solidGrid_.Query({position.x - reach, position.y - reach, reach * 2.0f, reach * 2.0f}, scratch_);
    for (int id : scratch_) {
        const WorldProp& other = props_[static_cast<std::size_t>(id)];
        const float minDistance = radius + other.radius + config_.propPadding;
        if (DistanceSq(position, other.position) < minDistance * minDistance) return false;
    }
    return true;
}

void World::AddProp(const WorldProp& prop) {
    const int id = static_cast<int>(props_.size());
    props_.push_back(prop);
    visualGrid_.Insert(id, prop.position);
    maxVisualRadius_ = std::max(maxVisualRadius_, prop.radius);
    if (IsSolidPlacement(prop.kind)) {
        solidGrid_.Insert(id, prop.position);
        maxSolidRadius_ = std::max(maxSolidRadius_, prop.radius);
    }
    if (prop.colliderRadius > 0.0f) {
        colliderGrid_.Insert(id, prop.position);
        maxColliderRadius_ = std::max(maxColliderRadius_, prop.colliderRadius);
    }
}

Biome World::BiomeAt(Vector2 /*position*/) const {
    // Phase 1: the whole map is Green Forest. Biome regions arrive in Phase 7.
    return Biome::GreenForest;
}

void World::QueryVisible(Rectangle area, std::vector<int>& out) const {
    out.clear();
    visualGrid_.Query(Expand(area, maxVisualRadius_), out);
}

void World::QueryColliders(Vector2 center, float radius, std::vector<int>& out) const {
    out.clear();
    const float reach = radius + maxColliderRadius_;
    colliderGrid_.Query({center.x - reach, center.y - reach, reach * 2.0f, reach * 2.0f}, out);
}

int World::CountOf(PropKind kind) const {
    return static_cast<int>(
        std::count_if(props_.begin(), props_.end(), [kind](const WorldProp& p) { return p.kind == kind; }));
}

}  // namespace elymon
