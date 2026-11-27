#pragma once

#include <cstdint>
#include <random>
#include <vector>

#include "core/Config.h"
#include "raylib.h"
#include "world/Biome.h"
#include "world/SpatialGrid.h"

namespace elymon {

enum class PropKind : std::uint8_t {
    GroundPatch,  // large soft color variation on the ground
    LeafDecal,    // faint fallen-leaf silhouettes
    GrassTuft,
    Flower,
    Pebble,
    Log,          // fallen log, solid, gives Wood (Phase 2)
    Bush,         // low bush, walk-through
    Rock,         // solid
    Tree,         // solid trunk, canopy drawn above the player
    Count
};

enum class RenderLayer : std::uint8_t { Ground, Object, Canopy };

RenderLayer LayerOf(PropKind kind);
bool IsSolidPlacement(PropKind kind);  // may not overlap other solid-placement props
int VariantCount(PropKind kind);

struct WorldProp {
    PropKind kind = PropKind::GrassTuft;
    std::uint8_t variant = 0;
    Vector2 position{0.0f, 0.0f};
    float radius = 10.0f;          // visual radius
    float colliderRadius = 0.0f;   // 0 = no collision
    float rotation = 0.0f;         // degrees
    float phase = 0.0f;            // animation offset
    bool active = true;            // false while a resource node is used up (no collision)
};

// Static world: bounds, generated environment props and spatial lookups.
class World {
public:
    void Generate(const WorldConfig& config);

    const std::vector<WorldProp>& Props() const { return props_; }
    const WorldConfig& Config() const { return config_; }
    Rectangle Bounds() const { return {0.0f, 0.0f, config_.width, config_.height}; }
    Vector2 SpawnPoint() const { return spawn_; }
    // Centre of the training ground clearing (Phase 3 test targets).
    Vector2 TrainingCenter() const;
    bool HasTrainingGround() const { return config_.training.enabled; }
    Biome BiomeAt(Vector2 position) const;

    float MaxVisualRadius() const { return maxVisualRadius_; }
    float MaxColliderRadius() const { return maxColliderRadius_; }

    // Candidate props whose visuals may intersect `area`. Clears `out` first.
    void QueryVisible(Rectangle area, std::vector<int>& out) const;
    // Candidate solid props near a circle. Clears `out` first.
    void QueryColliders(Vector2 center, float radius, std::vector<int>& out) const;

    int CountOf(PropKind kind) const;

    // Resource nodes disappear when used up and come back later.
    void SetPropActive(int id, bool active);

private:
    void PlaceProps(PropKind kind, const PropRange& range, std::mt19937& rng);
    void PlaceSpawnLogs(int count, const PropRange& range, std::mt19937& rng);
    WorldProp MakeProp(PropKind kind, Vector2 position, float radius, std::mt19937& rng) const;
    bool CanPlaceSolid(Vector2 position, float radius) const;
    void AddProp(const WorldProp& prop);

    WorldConfig config_;
    std::vector<WorldProp> props_;
    SpatialGrid visualGrid_;
    SpatialGrid colliderGrid_;
    SpatialGrid solidGrid_;
    Vector2 spawn_{0.0f, 0.0f};
    float maxVisualRadius_ = 0.0f;
    float maxColliderRadius_ = 0.0f;
    float maxSolidRadius_ = 0.0f;
    mutable std::vector<int> scratch_;
};

}  // namespace elymon
