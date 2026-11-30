#pragma once

#include <string>
#include <vector>

#include "core/AssetManager.h"
#include "core/Config.h"
#include "entities/Pet.h"
#include "entities/Player.h"
#include "gfx/PetRig.h"
#include "raylib.h"
#include "systems/UnitSystem.h"
#include "ui/UI.h"

namespace elymon {

class InputManager;
class PetDatabase;
class WildlifeDatabase;
class WorldRenderer;

// Graphics Preview / Asset Gallery (development only, `ELYMON.exe --gallery`).
// Shows every piece of art on its own, animated, at 1x or zoomed, using the same
// draw code as the game. It owns throw-away Player/Pet/Unit copies and never
// touches the real game session.
class GalleryScene {
public:
    enum class Action { None, Exit };

    void Init(const AssetManager& assets, const PetDatabase& pets, const GameConfig& config,
              const EquipmentConfig& equipment);
    void SetView(int page, float zoom, Vector2 pan = {0.0f, 0.0f});
    void SetForcedExpression(int expression) { forcedExpression_ = expression < -1 || expression > 3 ? -1 : expression; }
    Action Update(float dt, const InputManager& input);
    void Draw(ui::Context& ctx, WorldRenderer& renderer, float time, float dt);

    static constexpr int kPageCount = 8;
    // Phase 4B: the Wildlife page shows every species that has art (idle, running, close-up).
    void SetWildlife(const WildlifeDatabase* db);
    // Phase 4A: the Biomes page shows real terrain from the generated world.
    void SetWorld(const World* world) { world_ = world; }

private:
    void DrawCharacters(WorldRenderer& renderer, float time);
    void DrawEnvironment(WorldRenderer& renderer, float time);
    void DrawItems(float time);
    void DrawPetVariants(WorldRenderer& renderer, float time);
    void DrawSkillIcons(ui::Context& ctx);  // page 6, screen space: every skill icon + HUD slot states
    void DrawGround(Rectangle view);
    void DrawBiomes(WorldRenderer& renderer, float time);  // page 7: Verdant Forest terrain + new props
    void DrawWildlife(WorldRenderer& renderer, float time); // page 8: wild animals (Phase 4B)
    void Label(const std::string& text, Vector2 worldPos, float size = 18.0f);

    const AssetManager* assets_ = nullptr;
    const World* world_ = nullptr;
    const PetDatabase* db_ = nullptr;
    bool iconsGray_ = false;  // G: grayscale test on the Skill Icons page
    int iconPet_ = 0;         // Skill Icons page at zoom 2x/3x: one pet's icons at review size (keys 1-6)
public:
    void SetIconPet(int index) { iconPet_ = index < 0 || index > 5 ? 0 : index; }
    void SetIconsGray(bool gray) { iconsGray_ = gray; }
private:
    GameConfig config_;
    EquipmentConfig equipment_;
    std::vector<Pet> pets_;
    std::vector<std::string> skillIcons_;
    Player player_;
    Unit units_[3];
    int page_ = 0;
    float zoom_ = 1.0f;
    float zoomShown_ = 1.0f;
    Vector2 pan_{0.0f, 0.0f};
    float simTime_ = 0.0f;
    const Font* font_ = nullptr;
    float labelScale_ = 1.0f;
    // Page 5 (pet design variants): one animation memory per drawn instance.
    PetAnimState variantAnim_[4][5];
    PetAnimState listAnim_[3][8];  // pages 1 and 4: idle row, run row, close-ups
    int forcedExpression_ = -1;
    std::vector<Pet> wild_;
    std::vector<std::string> wildInfo_;
    std::vector<PetAnimState> wildAnim_;  // X cycles Auto / Open / Closed / Happy / Focus
};

}  // namespace elymon
