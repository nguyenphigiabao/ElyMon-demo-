#pragma once

#include "core/Config.h"
#include "raylib.h"
#include "world/Terrain.h"

namespace elymon {

// Phase 4A ground: one shader pass draws the whole visible ground from the terrain grid
// (meadow tones, grove floor, dirt trails, shores, animated water, foam, the dark forest past
// the edge). The grid is uploaded once as a float texture when the world is generated;
// nothing is baked or loaded in the game loop. If the shader cannot be built, the old flat
// ground colour is drawn instead.
class TerrainRenderer {
public:
    TerrainRenderer() = default;
    ~TerrainRenderer();
    TerrainRenderer(const TerrainRenderer&) = delete;
    TerrainRenderer& operator=(const TerrainRenderer&) = delete;

    void Init(const Terrain& terrain, const TerrainConfig& config);
    void Unload();
    bool Ready() const { return ready_; }

    // Draws the ground of `worldArea` (inside BeginMode2D, world coordinates).
    void Draw(Rectangle worldArea, float time) const;
    // Graphics Preview: draws the ground of `worldSource` into `dest` (any coordinates).
    // `preview`: draw with this biome layout instead of the world's (rotation preview).
    void DrawRegion(Rectangle worldSource, Rectangle dest, float time, const BiomeAssignment* preview = nullptr) const;

private:
    Texture2D grid_{};
    Texture2D weightsA_{};  // biome weights (Phase 4A-2)
    Texture2D weightsB_{};
    Shader shader_{};
    bool ready_ = false;
    float cell_ = 32.0f;
    int cols_ = 0;
    int rows_ = 0;
    int timeLoc_ = -1;
    int weightsALoc_ = -1;
    int weightsBLoc_ = -1;
    int assignOldLoc_ = -1;
    int assignNewLoc_ = -1;
    int shiftLoc_ = -1;
    const Terrain* terrain_ = nullptr;
};

}  // namespace elymon
