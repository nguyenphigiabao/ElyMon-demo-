#pragma once

#include <array>

#include "core/AssetManager.h"
#include "core/GameTypes.h"
#include "ui/UI.h"

namespace elymon {

class GameSession;
class InputManager;

// Crafting screen (key C or Pause Menu > Crafting). Shows the three wooden
// tool recipes; crafted tools then upgrade on their own as the player levels up.
class CraftingMenu {
public:
    struct Result {
        enum class Kind { None, Close, Craft } kind = Kind::None;
        ToolKind tool = ToolKind::Sword;
    };

    void Init(const AssetManager& assets);
    void Reset() { focus_ = 0; }
    Result Draw(ui::Context& ctx, const InputManager& input, const GameSession& session);

private:
    const AssetManager* assets_ = nullptr;
    std::array<std::array<SpriteHandle, kTierCount>, 3> tools_{};
    SpriteHandle woodIcon_ = kInvalidSprite;
    int focus_ = 0;
    std::array<ui::ButtonAnim, 4> anims_{};
    std::array<float, 3> cardHover_{};
};

}  // namespace elymon
