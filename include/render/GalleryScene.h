#pragma once

#include <string>
#include <vector>

#include "core/AssetManager.h"
#include "core/Config.h"
#include "entities/Pet.h"
#include "entities/Player.h"
#include "raylib.h"
#include "systems/UnitSystem.h"
#include "ui/UI.h"

namespace elymon {

class InputManager;
class PetDatabase;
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
    Action Update(float dt, const InputManager& input);
    void Draw(ui::Context& ctx, WorldRenderer& renderer, float time, float dt);

    static constexpr int kPageCount = 4;

private:
    void DrawCharacters(WorldRenderer& renderer, float time);
    void DrawEnvironment(WorldRenderer& renderer, float time);
    void DrawItems(float time);
    void DrawGround(Rectangle view);
    void Label(const std::string& text, Vector2 worldPos, float size = 18.0f);

    const AssetManager* assets_ = nullptr;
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
};

}  // namespace elymon
