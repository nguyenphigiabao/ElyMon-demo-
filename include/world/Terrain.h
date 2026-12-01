#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "core/Config.h"
#include "raylib.h"
#include "world/Biome.h"

namespace elymon {

// Phase 4A terrain: a coarse grid of signed-distance samples generated from the world seed.
// Gameplay reads it for collision (deep water, lava, the world border) and prop placement; the
// renderer uploads the same grid to the ground shader. Samples sit on the corners of
// `cellSize` cells and are read with bilinear interpolation, so outlines are smooth.
//
// 4A-1 built the Verdant Forest (centre). 4A-2 adds the five outer biomes around it with soft
// transitions (per-biome weights), their water (frozen lakes, swamp pools, oases, the sea with
// islands, lava pools), the trails into each biome and a natural world border.
// Phase 4A rotation: the map is split into six fixed regions. A region's number is the biome it
// holds in the first layout (0 centre = Verdant, 1 north = Tundra, 2 west = Shadow, 3 east = Dunes,
// 4 south-east = Coast, pinned to the sea, 5 south-west = Inferno). Which biome a region shows is the
// assignment; geometry and collision never change when the assignment does.
using BiomeAssignment = std::array<Biome, static_cast<std::size_t>(Biome::Count)>;
inline constexpr int kRegionCount = static_cast<int>(Biome::Count);
inline constexpr int kCoastRegion = static_cast<int>(Biome::AzureCoast);
BiomeAssignment IdentityAssignment();

class Terrain {
public:
    struct Lake {
        Vector2 center{0.0f, 0.0f};
        float radius = 0.0f;
        Biome biome = Biome::VerdantForest;
    };
    struct Ford {
        Vector2 center{0.0f, 0.0f};
        Vector2 across{1.0f, 0.0f};  // direction of the crossing
        float halfWidth = 60.0f;     // river half width there
    };
    struct Sandbar {                 // shallow walkable strip from the shore to an island
        Vector2 a{0.0f, 0.0f};
        Vector2 b{0.0f, 0.0f};
        float halfWidth = 70.0f;
    };

    void Generate(const WorldConfig& world, Vector2 spawn, Vector2 trainingCenter, float trainingRadius);
    bool Valid() const { return cols_ > 1 && rows_ > 1; }

    // --- Bilinear samples (world units) ---
    float Water(Vector2 p) const;    // water / lava depth: > 0 inside, distance to the shore
    float Edge(Vector2 p) const;     // > 0 inside the playable world, distance to its natural border
    float Verdant(Vector2 p) const;  // > 0 inside the Verdant Forest outline
    float Path(Vector2 p) const;     // < 0 on a trail
    float Forest(Vector2 p) const;   // 0 open .. 1 dense (groves, pines, mushrooms, rocks...)
    float RiverWater(Vector2 p) const { return Sample(riverWater_, p); }  // the river alone
    float BiomeWeight(Vector2 p, Biome biome) const;  // 0..1, the six weights sum to 1 (current, blended mid-shift)
    float RegionWeight(Vector2 p, int region) const;  // fixed region membership, 0..1
    // Biome weight for an explicit assignment (no transition): world generation, minimap bakes.
    float BiomeWeightFor(Vector2 p, Biome biome, const BiomeAssignment& assignment) const;
    int RegionAt(Vector2 p) const;
    float RegionArea(int region) const { return regionArea_[static_cast<std::size_t>(region)]; }
    Rectangle RegionBounds(int region) const { return regionBounds_[static_cast<std::size_t>(region)]; }
    Vector2 RegionLandmark(int region) const { return landmarks_[static_cast<std::size_t>(region)]; }

    // --- Biome rotation state (presentation and gameplay read the blended weights) ---
    const BiomeAssignment& Assignment() const { return assignNew_; }        // current (target while shifting)
    const BiomeAssignment& PreviousAssignment() const { return assignOld_; }
    bool Shifting() const { return shifting_; }
    float ShiftProgress() const { return shiftProgress_; }                  // 0..1 while shifting
    // 0..1: how far the shift has reached this point (an organic, noise-driven front).
    float LocalShift(Vector2 p) const;
    float Wipe(Vector2 p) const { return Sample(wipe_, p); }
    void SetAssignment(const BiomeAssignment& assignment);                 // instant, no transition
    void BeginShift(const BiomeAssignment& next);
    void SetShiftProgress(float t) { shiftProgress_ = t; }
    void EndShift();
    const std::vector<float>& WipeGrid() const { return wipe_; }
    // Collision: > 0 is free ground, the value is the distance to the nearest blocking terrain
    // (deep water, lava or the world border); < 0 is blocked. Frozen water is walkable ice.
    float Free(Vector2 p) const;
    Vector2 FreeGradient(Vector2 p) const;  // points away from blocking terrain (normalised)
    bool IsWater(Vector2 p) const { return Water(p) > 0.0f; }
    Biome BiomeAt(Vector2 p) const;         // biome with the largest weight
    // What the water is here (visual meaning and ambient sound).
    enum class Liquid : std::uint8_t { Water, Ice, Swamp, Sea, Lava };
    Liquid LiquidAt(Vector2 p) const;

    // Closest point with liquid of the wanted kinds within maxDistance. Returns false if none.
    bool NearestWater(Vector2 p, float maxDistance, Vector2& out) const;

    // --- Raw data for the renderer, minimap and tests ---
    int Columns() const { return cols_; }
    int Rows() const { return rows_; }
    float CellSize() const { return cell_; }
    const std::vector<float>& WaterGrid() const { return water_; }
    const std::vector<float>& EdgeGrid() const { return edge_; }
    const std::vector<float>& VerdantGrid() const { return verdant_; }
    const std::vector<float>& PathGrid() const { return path_; }
    const std::vector<float>& ForestGrid() const { return forest_; }
    const std::vector<float>& FreeGrid() const { return free_; }
    const std::vector<float>& RegionGrid(int region) const { return weights_[static_cast<std::size_t>(region)]; }
    const std::vector<Lake>& Lakes() const { return lakes_; }  // every lake / pool, any biome
    const std::vector<Vector2>& River() const { return river_; }
    const std::vector<Ford>& Fords() const { return fords_; }
    const std::vector<Sandbar>& Sandbars() const { return sandbars_; }
    const std::vector<Lake>& Islands() const { return islands_; }
    const std::vector<std::vector<Vector2>>& Paths() const { return paths_; }
    // Landmark of the region that currently shows this biome (where that region's trail ends).
    Vector2 Landmark(Biome biome) const;
    // Named spots for screenshots and the Graphics Preview (--view <name>).
    const std::vector<std::pair<std::string, Vector2>>& Showcase() const { return showcase_; }
    std::uint32_t Seed() const { return seed_; }
    // Phase 4B: the map grew from 14 400^2 to double the area; counts in the data are per 14 400^2.
    float MapScale() const { return mapScale_; }
    float AreaScale() const { return mapScale_ * mapScale_; }

private:
    float Sample(const std::vector<float>& grid, Vector2 p) const;
    float& At(std::vector<float>& grid, int x, int y) { return grid[static_cast<std::size_t>(y * cols_ + x)]; }
    float At(const std::vector<float>& grid, int x, int y) const { return grid[static_cast<std::size_t>(y * cols_ + x)]; }
    Vector2 Point(int x, int y) const { return {static_cast<float>(x) * cell_, static_cast<float>(y) * cell_}; }
    template <typename Fn>
    void ForEachIn(Rectangle area, Fn&& fn);
    void StampPolyline(std::vector<float>& grid, const std::vector<Vector2>& line, const std::vector<float>& halfWidths,
                       bool positiveInside);
    float DistanceToPolyline(const std::vector<Vector2>& line, Vector2 p) const;
    void StampBlob(Vector2 center, float radius, std::uint32_t seed, float lobe, bool land);
    Vector2 FindDry(Vector2 from, Vector2 towards, float clearance) const;

    void BuildBiomeField(Vector2 spawn);
    void BuildBorder();
    void BuildRiver(Vector2 spawn);
    void BuildPaths(Vector2 spawn, Vector2 trainingCenter, float trainingRadius);
    void BuildLakes(Vector2 spawn, Vector2 trainingCenter, float trainingRadius);
    void BuildOuterWater(Vector2 spawn);
    void BuildTrailExtensions(Vector2 spawn);
    void BuildFords();
    void BuildForest(Vector2 spawn);
    void BuildFree();
    void BuildShowcase(Vector2 spawn);
    void BuildRegionStats();
    float WeightOf(Vector2 p, Biome biome, const BiomeAssignment& a) const;

    TerrainConfig cfg_;
    std::uint32_t seed_ = 0;
    float mapScale_ = 1.0f;  // sqrt(map area) / 14 400
    int ScaledCount(int n) const { return std::max(n > 0 ? 1 : 0, static_cast<int>(std::lround(static_cast<float>(n) * mapScale_ * mapScale_))); }
    float width_ = 0.0f;
    float height_ = 0.0f;
    float cell_ = 32.0f;
    int cols_ = 0;
    int rows_ = 0;
    std::vector<float> water_, edge_, verdant_, path_, forest_, free_;
    std::vector<float> riverWater_;  // water from the river alone (fords cut it)
    std::array<std::vector<float>, static_cast<std::size_t>(Biome::Count)> weights_;
    std::vector<std::uint8_t> biome_;
    std::vector<Lake> lakes_;
    std::vector<Lake> islands_;
    std::vector<Vector2> river_;
    std::vector<float> riverHalfWidth_;
    std::vector<std::vector<Vector2>> riverParts_;  // upper (frozen) and lower (estuary) river
    std::vector<std::vector<float>> riverPartWidths_;
    std::vector<Ford> fords_;
    std::vector<Sandbar> sandbars_;
    std::vector<std::vector<Vector2>> paths_;
    std::size_t verdantPaths_ = 0;  // paths_[0..verdantPaths_) are the Verdant trails of 4A-1
    std::array<Vector2, static_cast<std::size_t>(Biome::Count)> landmarks_{};
    std::vector<std::pair<std::string, Vector2>> showcase_;
    std::vector<float> wipe_;
    std::array<float, kRegionCount> regionArea_{};
    std::array<Rectangle, kRegionCount> regionBounds_{};
    BiomeAssignment assignOld_{};
    BiomeAssignment assignNew_{};
    bool shifting_ = false;
    float shiftProgress_ = 1.0f;
};

}  // namespace elymon
