#pragma once

#include <cstdint>
#include <functional>
#include <random>
#include <vector>

#include "core/Config.h"
#include "raylib.h"
#include "world/Biome.h"
#include "world/Building.h"
#include "world/Scenery.h"
#include "world/SpatialGrid.h"
#include "world/Terrain.h"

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
    // Phase 4A (decoration only, no gameplay):
    Reed,         // shore reeds / cattails, sway
    LilyPad,      // floating on lakes
    BerryBush,    // walk-through bush with berries (gatherable from Phase 4C)
    WallTree,     // dense canopy along the world border of the Shadow Woods (no trunk, unreachable)
    Scenery,      // Phase 4A-2: outer-biome decoration / obstacle, `style` indexes SceneryTable()
    Count
};

enum class RenderLayer : std::uint8_t { Ground, Object, Canopy };

RenderLayer LayerOf(PropKind kind);
bool IsSolidPlacement(PropKind kind);  // may not overlap other solid-placement props
int VariantCount(PropKind kind);

// Phase 4A rotation: where a prop is in a biome shift.
enum class PropShift : std::uint8_t {
    None,
    Growing,    // new ecology: appears when the shift front reaches it (and nothing stands there)
    Withering,  // old ecology: fades out when the front passes, then is removed
    Lingering,  // old resource node still being harvested near the player: kept until done
};

struct WorldProp {
    PropKind kind = PropKind::GrassTuft;
    std::uint8_t variant = 0;
    Vector2 position{0.0f, 0.0f};
    float radius = 10.0f;          // visual radius
    float colliderRadius = 0.0f;   // 0 = no collision
    float rotation = 0.0f;         // degrees
    float phase = 0.0f;            // animation offset
    bool active = true;            // false while a resource node is used up (no collision)
    std::uint16_t style = 0;       // PropKind::Scenery: index into SceneryTable()
    bool ecology = false;          // belongs to the biome layer (replaced on a biome shift)
    PropShift shift = PropShift::None;
    float fade = 1.0f;             // 0..1 visibility during a shift (the renderer grows / shrinks it)
};

RenderLayer LayerOf(const WorldProp& prop);   // Scenery: its own layer
bool IsSolidProp(const WorldProp& prop);
bool IsResourceProp(const WorldProp& prop);   // tree / log / rock nodes, and biome trees / rocks (R3)

// A circle that a biome shift must keep clear (camp, Training Ground, landmarks; buildings from 4C)
// or must not drop a new obstacle onto (player, pet, units).
struct ClearCircle {
    Vector2 center{0.0f, 0.0f};
    float radius = 0.0f;
};

// The world: bounds, terrain, props and spatial lookups.
// Props come in two layers: static props tied to the terrain (camp logs, ford stones) and the
// ecology of each region, generated for the biome the region currently shows (Phase 4A rotation).
class World {
public:
    void Generate(const WorldConfig& config);
    void SetBuildingsConfig(const BuildingsConfig& buildings) { buildingsConfig_ = buildings; }
    const BuildingsConfig& BuildingRules() const { return buildingsConfig_; }
    const BuildingSpec& BuildingSpecOf(BuildingKind kind) const { return buildingsConfig_.Spec(kind); }
    const std::vector<Building>& Buildings() const { return buildings_; }
    std::vector<Building>& Buildings() { return buildings_; }
    const Building* FindBuilding(int id) const;

    const std::vector<WorldProp>& Props() const { return props_; }
    const WorldConfig& Config() const { return config_; }
    Rectangle Bounds() const { return {0.0f, 0.0f, config_.width, config_.height}; }
    Vector2 SpawnPoint() const { return spawn_; }
    // Centre of the training ground clearing (Phase 3 test targets).
    Vector2 TrainingCenter() const;
    bool HasTrainingGround() const { return config_.training.enabled; }
    Biome BiomeAt(Vector2 position) const;
    const Terrain& GetTerrain() const { return terrain_; }

    float MaxVisualRadius() const { return maxVisualRadius_; }
    float MaxColliderRadius() const { return maxColliderRadius_; }

    // Candidate props whose visuals may intersect `area`. Clears `out` first.
    void QueryVisible(Rectangle area, std::vector<int>& out) const;
    // Candidate solid props near a circle. Clears `out` first.
    void QueryColliders(Vector2 center, float radius, std::vector<int>& out) const;

    int CountOf(PropKind kind) const;

    // Resource nodes disappear when used up and come back later.
    void SetPropActive(int id, bool active);

    // --- Biome rotation (Phase 4A) ---
    // Layout of rotation `index`: index 0 is the original layout; every later one moves every biome
    // except the Azure Coast (pinned to the sea) to another region. Deterministic per world seed.
    BiomeAssignment AssignmentFor(int index) const;
    // Areas a shift never fills with solid props.
    std::vector<ClearCircle> ProtectedAreas() const;
    // Ecology props of every region for an assignment. Pure function of the terrain, the config and
    // the static props: safe to run on a worker thread (see GameSession's rotation).
    static std::vector<WorldProp> BuildEcology(const WorldConfig& config, const Terrain& terrain, Vector2 spawn,
                                               const std::vector<WorldProp>& statics,
                                               const std::vector<ClearCircle>& protectedAreas,
                                               const BiomeAssignment& assignment, int index);
    std::vector<WorldProp> StaticProps() const { return {props_.begin(), props_.begin() + static_cast<long>(staticCount_)}; }
    // Replace the ecology at once (new game, dev jumps). Prop ids change: rebuild id-keyed systems.
    void SetEcology(std::vector<WorldProp> ecology, const BiomeAssignment& assignment);
    // A shift: new ecology grows in while the old one withers as the front passes.
    void BeginShift(std::vector<WorldProp> next, const BiomeAssignment& assignment);
    // `occupied`: circles of moving things; a new obstacle waits until its spot is clear.
    // `busy(id)`: an old resource node still being harvested (it lingers near the player).
    void UpdateShift(float progress, const std::vector<ClearCircle>& occupied, Vector2 player,
                     const std::function<bool(int)>& busy);
    // Ends the shift and drops the withered props. Returns old id -> new id (-1 = removed).
    std::vector<int> EndShift();
    // After a shift: reveals new obstacles whose spot became clear and drops lingering props once
    // they are done. Returns a remap when props were removed (empty otherwise).
    std::vector<int> SettleShift(const std::vector<ClearCircle>& occupied, Vector2 player, const std::function<bool(int)>& busy);
    bool Settled() const { return pendingProps_ == 0; }
    int ShiftRevision() const { return shiftRevision_; }
    int StaticCount() const { return static_cast<int>(staticCount_); }

private:
    void PlaceStatics();
    std::vector<int> Compact();
    void RebuildGrids();
    void AddToGrids(int id);

    WorldConfig config_;
    BuildingsConfig buildingsConfig_ = BuildingsConfig::Defaults();
    Terrain terrain_;
    std::vector<Building> buildings_;
    std::vector<WorldProp> props_;
    std::size_t staticCount_ = 0;
    SpatialGrid visualGrid_;
    SpatialGrid colliderGrid_;
    Vector2 spawn_{0.0f, 0.0f};
    float maxVisualRadius_ = 0.0f;
    float maxColliderRadius_ = 0.0f;
    int pendingProps_ = 0;   // growing props still waiting for a clear spot, or lingering ones
    int shiftRevision_ = 0;
};

}  // namespace elymon
