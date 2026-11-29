#pragma once

#include <cstdint>
#include <vector>

#include "raylib.h"
#include "world/Biome.h"

namespace elymon {

// Phase 4A-2: decoration and obstacles of the outer biomes, described by data instead of one
// PropKind per object. A WorldProp with kind == PropKind::Scenery uses `style` as an index into
// SceneryTable(). Main trees / rocks are Wood / Stone nodes (R3); other biome resources arrive in 4C.
enum class SceneryLayer : std::uint8_t { Ground, Object, Canopy };
enum class SceneryWater : std::uint8_t { Dry, Shore, Shallow, NearWater };
enum class SceneryAnim : std::uint8_t { None, Sway, Breathe, Pulse, Bob };
// R3 (rotation): the main trees and rocks of every biome are Wood / Stone nodes with the same numbers
// as the Verdant tree / log / rock nodes, so the camp always has resources whatever biome it shows.
enum class SceneryResource : std::uint8_t { None, Tree, Log, Rock };

struct SceneryDef {
    const char* name;      // readable name (Graphics Preview)
    const char* sprite;    // sprite base id; variants are "<sprite>_<n>"
    Biome biome;
    SceneryLayer layer;
    int variants;
    int count;             // placed in the whole biome (x world.sceneryDensity)
    float minRadius;
    float maxRadius;
    float colliderRatio;   // 0 = walk-through
    bool solid;            // takes room: no overlap with other solid props
    float forestBias;      // -1 prefers open ground .. +1 prefers dense stands
    SceneryWater water;
    SceneryAnim anim;
    Color glow;            // alpha > 0: additive glow drawn with it
    const char* trunk;     // canopy only: sprite drawn at ground level under the crown (or nullptr)
    bool rotates;          // false = lit from the top-left, drawn upright (rocks, crystals)
    SceneryResource resource = SceneryResource::None;
};

const std::vector<SceneryDef>& SceneryTable();
inline const SceneryDef& Scenery(std::uint16_t style) { return SceneryTable()[style < SceneryTable().size() ? style : 0]; }

}  // namespace elymon
