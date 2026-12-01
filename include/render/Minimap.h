#pragma once

#include <cstdint>
#include <vector>

#include "core/Config.h"
#include "raylib.h"
#include "world/World.h"

namespace elymon {

class World;
class GameSession;
namespace ui {
struct Context;
}

// Phase 4A-1 minimap (temporary, top-right under the region badge): the terrain baked once into a
// small texture (meadow, groves, trees, trails, water, the dense forest past the edge) plus
// markers for the camp, the Training Ground, the pet and the player. The full World Map (M)
// arrives in Phase 4A-2.
class Minimap {
public:
    Minimap() = default;
    ~Minimap();
    Minimap(const Minimap&) = delete;
    Minimap& operator=(const Minimap&) = delete;

    void Init(const World& world, const TerrainConfig& config);

    // Phase 4A rotation: the map picture of a layout. Pure CPU work (worker thread safe): `trees` are
    // the canopy centres / radii of that layout's ecology.
    struct Picture {
        std::vector<Color> pixels;
        int width = 0;
        int height = 0;
    };
    struct TreeDot {
        Vector2 position;
        float radius;
    };
    static Picture Bake(const Terrain& terrain, Rectangle bounds, const TerrainConfig& config, const BiomeAssignment& assignment,
                        const std::vector<TreeDot>& trees);
    static std::vector<TreeDot> TreesOf(const std::vector<WorldProp>& props);
    void Upload(const Picture& picture);
    void Unload();
    bool Ready() const { return texture_.id != 0; }

    struct Markers {
        Vector2 player{0.0f, 0.0f};
        float playerFacing = 0.0f;
        bool hasPet = false;
        Vector2 pet{0.0f, 0.0f};
        Vector2 camp{0.0f, 0.0f};
        Vector2 training{0.0f, 0.0f};
        bool hasTraining = false;
    };
    // `area` in screen pixels; `span` = world units shown across the map.
    void Draw(const ui::Context& ctx, Rectangle area, const Markers& markers, float span) const;

    // Phase 4A-2 World Map (M): the whole world, unexplored land under fog, biome names and markers.
    // Returns true when the close button was clicked.
    void UpdateFog(const std::vector<std::uint8_t>& explored, int columns, int revision);
    bool DrawWorldMap(ui::Context& ctx, const World& world, const GameSession& session, const Markers& markers) const;

private:
    Texture2D texture_{};
    Texture2D fog_{};
    int fogRevision_ = -1;
    int fogColumns_ = 0;
    float unitsPerPixel_ = 16.0f;
};

}  // namespace elymon
