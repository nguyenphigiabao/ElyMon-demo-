#pragma once

#include <array>

#include "core/AssetManager.h"
#include "core/GameTypes.h"
#include "ui/UI.h"

namespace elymon {

class GameSession;
class InputManager;

// Crafting screen (key C or Pause Menu > Crafting). The three wooden tools (they upgrade on their own
// as the player levels up), the Bow and Arrows (Phase 4C-1).
class CraftingMenu {
public:
    struct Result {
        enum class Kind { None, Close, Craft } kind = Kind::None;
        ToolKind tool = ToolKind::Sword;
        ItemId item = ItemId::None;  // Bow / Arrow (ItemId::None = the tool above)
    };

    void Init(const AssetManager& assets);
    void Reset() { focus_ = 0; }
    Result Draw(ui::Context& ctx, const InputManager& input, const GameSession& session);

private:
    const AssetManager* assets_ = nullptr;
    std::array<std::array<SpriteHandle, kTierCount>, 3> tools_{};
    SpriteHandle woodIcon_ = kInvalidSprite;
    int focus_ = 0;
    SpriteHandle stoneIcon_ = kInvalidSprite;
    std::array<ui::ButtonAnim, 6> anims_{};
    std::array<float, 5> cardHover_{};
};

}  // namespace elymon
