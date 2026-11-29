#pragma once

#include <array>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "core/AssetManager.h"
#include "core/Config.h"
#include "core/GameTypes.h"
#include "entities/Pet.h"
#include "gfx/PetRig.h"
#include "render/TerrainRenderer.h"
#include "render/VfxAtlas.h"
#include "systems/EffectsSystem.h"
#include "world/World.h"

namespace elymon {

class CameraController;
class EffectsSystem;
class GameSession;
class Pet;
class Player;
class ResourceSystem;
class StatusEffects;
struct Unit;
struct WildSpecies;
struct Projectile;
struct GroundZone;

struct WorldRenderStats {
    int candidates = 0;  // props returned by the spatial grid
    int drawn = 0;       // props actually drawn
};

// What to draw on top of the static world. Every pointer may be null
// (the main menu background shows the forest only).
struct RenderScene {
    const Player* player = nullptr;
    const ResourceSystem* resources = nullptr;
    const EffectsSystem* effects = nullptr;
    const Font* font = nullptr;
    const GameSession* session = nullptr;  // pet, training targets, projectiles, aiming
    HeldItem item = HeldItem::Hands;
    int toolTier = 0;
};

// Draws the world from the camera's point of view. Reads gameplay state only;
// the per-tree canopy fade is purely visual state kept here.
class WorldRenderer {
public:
    void Init(const AssetManager& assets, const GreenForestConfig& forest);

    void Render(const World& world, const CameraController& camera, const RenderScene& scene, float time, float dt,
                bool debug);

    const WorldRenderStats& Stats() const { return stats_; }

    // Graphics Preview (GalleryScene): single pieces drawn through the same code paths as the world.
    // Call inside BeginMode2D.
    void PreviewProp(const WorldProp& prop, float time, bool withShadow = true);
    void PreviewPlayer(const Player& player, HeldItem item, int tier, float time);
    void PreviewPet(const Pet& pet, float time, PetAnimState* anim = nullptr, float scaleMul = 1.0f);

    // Which art a pet uses: "classic" (Phase 3.5 procedural) or an SVG rig variant ("a", "b", "c").
    void SetPetVariant(const std::string& petId, const std::string& variant);
    std::string PetVariant(const std::string& petId) const;
    void PreviewUnit(const Unit& unit, float time);
    void PreviewShadow(Vector2 position, float radius, float alpha) { DrawShadow(position, radius, alpha); }

    // Phase 4A: ground shader for the generated terrain (call once after World::Generate).
    void InitTerrain(const World& world, const TerrainConfig& config) { ground_.Init(world.GetTerrain(), config); }
    void UnloadTerrain() { ground_.Unload(); }
    const TerrainRenderer& Ground() const { return ground_; }

private:
    void DrawGroundProp(const WorldProp& prop, float time);
    void DrawShadow(Vector2 position, float radius, float alpha);
    // Props drawn in layers: shadow -> object (rocks, logs, bushes, trunks) -> canopy.
    void DrawPropShadow(const WorldProp& prop, float grow);
    void DrawObjectProp(const WorldProp& prop, Vector2 position, float grow, float time);
    void DrawCanopy(const WorldProp& prop, Vector2 position, float grow, float alpha, float time, float shake);
    void DrawPlayer(const Player& player, HeldItem item, int tier, const GameSession* session);
    void DrawEffectsBelowCanopy(const EffectsSystem& effects);
    // VFX v2 (VfxRenderer.cpp): decals, shockwaves and textured particles of one layer,
    // alpha-blended first, then additive.
    void DrawVfx(const EffectsSystem& effects, VfxLayer layer);
    // Fire (Red Fox, D3): layered fireballs, hot ground under fire zones, burning targets,
    // Ultimate charge telegraph.
    void DrawVfxSprite(VfxSprite sprite, Vector2 position, float height, float rotationDeg, Color tint,
                       Vector2 origin = {0.5f, 0.5f});
    void DrawElementProjectile(const Projectile& projectile, float time);
    void DrawStormZone(const GroundZone& zone, float fade, float time);
    void DrawElementStatus(const StatusEffects& status, Vector2 position, float radius, float time, Element element);
    void DrawIceProjectile(const Projectile& projectile, float time);
    void DrawIceZone(const GroundZone& zone, float fade, float time);
    void DrawIced(Vector2 position, float radius, float time, bool frozen, float remaining);
    void DrawFireProjectile(const Projectile& projectile, float time);
    void DrawFireZone(const GroundZone& zone, float fade, float time);
    void DrawIgnitedProps(const GameSession& session, const World& world);
    void DrawBurning(Vector2 position, float radius, float time, bool inferno);
    void DrawChargeTelegraph(const GameSession& session, float time);
    // Poison (Cobra, D4): venom globs and orb, Toxic Pool surface, poisoned / cursed targets,
    // Petrify stone shell (solid, inked).
    void DrawVenomProjectile(const Projectile& projectile, float time);
    void DrawPoisonZone(const GroundZone& zone, float fade, float time);
    void DrawPoisoned(Vector2 position, float radius, float time, int stacks);
    void DrawCursed(Vector2 position, float radius, float time);
    void DrawPetrified(Vector2 position, float radius, float time, float duration, float remaining);
    void DrawFloatingTexts(const EffectsSystem& effects, const Font& font);

    // Phase 3 (CombatRenderer.cpp)
    void InitCombatArt(const AssetManager& assets);
    void DrawTrainingGround(const World& world, const Font* font);
    void DrawZones(const GameSession& session, float time);
    void DrawIndicators(const GameSession& session, float time);
    void DrawUnits(const GameSession& session, float time);
    void DrawUnit(const Unit& unit, float time);
    // Phase 4B wild animals: the SVG rig of their species through a proxy Pet (one per unit slot).
    void DrawWildUnit(const Unit& unit, const WildSpecies& species, float time);
    void DrawWildTelegraph(const Unit& unit, const WildSpecies& species, float time);
    struct WildDraw {
        Pet proxy;
        PetAnimState anim;
        int generation = -1;
        const void* data = nullptr;
        float windupMax = 0.0f;
    };
    std::vector<WildDraw> wild_;
    Color rigTint_ = WHITE;   // multiplies every rig part (wild animals fading in / out, stone / ice tints)
    Rectangle view_{0.0f, 0.0f, 0.0f, 0.0f};
    void DrawPet(const Pet& pet, float time, PetAnimState* anim = nullptr, float scaleMul = 1.0f);
    void DrawRiggedPet(const Pet& pet, const PetRig& rig, float time, PetAnimState& state, float scaleMul);
    void DrawPetAura(const Pet& pet, Vector2 ground, float radius, float time);
    void DrawProjectiles(const GameSession& session, float time);
    void DrawCombatEffects(const EffectsSystem& effects);
    void DrawStatusVisuals(const StatusEffects& status, Vector2 position, float radius, float time, bool iceChill = false, Element element = Element::Neutral);
    void DrawOverheadBars(const GameSession& session, const Font* font, float time);
    void DrawMarkers(const GameSession& session, float time);
    SpriteHandle PropSprite(const WorldProp& prop) const;

    const AssetManager* assets_ = nullptr;
    GreenForestConfig forest_;
    std::array<std::array<SpriteHandle, 4>, static_cast<std::size_t>(PropKind::Count)> propSprites_{};
    std::array<std::array<SpriteHandle, kTierCount>, 3> toolSprites_{};
    SpriteHandle shadow_ = kInvalidSprite;
    SpriteHandle softGlow_ = kInvalidSprite;
    SpriteHandle trunk_ = kInvalidSprite;
    SpriteHandle birchTrunk_ = kInvalidSprite;
    std::array<SpriteHandle, 2> fallingLeaf_{};
    std::array<SpriteHandle, 3> butterflyWing_{};
    SpriteHandle playerBody_ = kInvalidSprite;
    SpriteHandle playerHandLeft_ = kInvalidSprite;
    SpriteHandle playerHandRight_ = kInvalidSprite;

    SpriteHandle dummy_ = kInvalidSprite;
    SpriteHandle sparringDummy_ = kInvalidSprite;
    SpriteHandle movingTarget_ = kInvalidSprite;
    SpriteHandle apple_ = kInvalidSprite;
    SpriteHandle feeder_ = kInvalidSprite;
    struct PetSprites {
        SpriteHandle body = kInvalidSprite;
        SpriteHandle tail = kInvalidSprite;
        SpriteHandle paw = kInvalidSprite;
        SpriteHandle wing = kInvalidSprite;
    };
    std::unordered_map<std::string, PetSprites> petSprites_;
    std::unordered_map<std::string, std::string> petVariants_;
    PetAnimState sessionPetAnim_;

    // Phase 4A ambient life (visual only, own RNG): leaves drifting down from canopies and
    // butterflies over the meadows. Spawned around the camera, never stored in the world.
    struct FallingLeaf {
        Vector2 position{0.0f, 0.0f};
        Vector2 drift{0.0f, 0.0f};
        float life = 0.0f, maxLife = 1.0f, spin = 0.0f, angle = 0.0f, size = 8.0f;
        int variant = 0;
    };
    struct Butterfly {
        Vector2 position{0.0f, 0.0f};
        Vector2 velocity{0.0f, 0.0f};
        float life = 0.0f, maxLife = 1.0f, phase = 0.0f, turn = 0.0f;
        int variant = 0;
    };
    // Phase 4A-2: outer-biome scenery (data-driven, world/Scenery) and biome ambient motes.
    struct ScenerySprites {
        std::array<SpriteHandle, 4> variants{};
        SpriteHandle trunk = kInvalidSprite;
    };
    std::vector<ScenerySprites> scenery_;
    SpriteHandle snowflake_ = kInvalidSprite;
    SpriteHandle seagull_ = kInvalidSprite;
    void DrawScenery(const WorldProp& p, float time, SceneryLayer layer, float alpha = 1.0f, bool depleted = false);
    void DrawSceneryGlow(const WorldProp& p, float time);
    enum class MoteKind : std::uint8_t { Snow, Firefly, Sand, Ember, Ash, Spore, Gull };
    struct Mote {
        Vector2 position{0.0f, 0.0f};
        Vector2 velocity{0.0f, 0.0f};
        float life = 0.0f, maxLife = 1.0f, size = 4.0f, phase = 0.0f;
        MoteKind kind = MoteKind::Snow;
    };
    std::vector<Mote> motes_;
    float drawAlpha_ = 1.0f;  // biome shift: fade of the prop being drawn (multiplies its alpha)
    float moteSpawn_ = 0.0f;
    void UpdateMotes(const World& world, Rectangle view, float dt);
    void DrawMotes(float time);
    void DrawAtmosphere(const World& world, const CameraController& camera);
    void UpdateAmbient(const World& world, Rectangle view, float dt);
    void DrawLeaves();
    void DrawButterflies(float time);
    std::vector<FallingLeaf> leaves_;
    std::vector<Butterfly> butterflies_;
    float leafSpawn_ = 0.0f;
    float butterflySpawn_ = 0.0f;
    std::uint32_t ambientRng_ = 0x5EEDu;
    TerrainRenderer ground_;

    std::vector<int> visible_;
    std::vector<float> canopyAlpha_;
    WorldRenderStats stats_;
    VfxAtlas vfxAtlas_;

public:
    const VfxAtlas& Vfx() const { return vfxAtlas_; }
};

}  // namespace elymon
