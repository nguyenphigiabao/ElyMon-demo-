#pragma once

#include <array>

#include "core/AssetManager.h"
#include "core/GameTypes.h"
#include "ui/UI.h"

namespace elymon {

class GameSession;
class InputManager;

// Phase 4C-1 inventory (Tab). The world keeps running (survival game) but mouse clicks on the panel never
// reach gameplay. Backpack 3 x 8 + the hotbar row (the same 33 slots as the HUD hotbar).
//  - drag a stack onto another slot: move / merge / swap      - Shift + click: hotbar <-> backpack
//  - right click a stack: split it in half                     - Sort: tidy the backpack
//  - filter tabs dim what does not match                       - Statistics tab: player and pet tables
class InventoryScreen {
public:
    enum class Tab { Items, Statistics };
    enum class Filter { All, Gear, Food, Materials };
    struct Request {
        enum class Kind { None, Move, QuickMove, Split, Sort, Close } kind = Kind::None;
        int from = -1;
        int to = -1;
    };

    void Init(const AssetManager& assets) { assets_ = &assets; }
    void Reset() {
        drag_ = -1;
        tab_ = Tab::Items;
    }
    Request Draw(ui::Context& ctx, const InputManager& input, const GameSession& session);
    Tab CurrentTab() const { return tab_; }
    bool Dragging() const { return drag_ >= 0; }
    // Whole panel (gameplay ignores mouse clicks inside it).
    static Rectangle PanelRect(const ui::Context& ctx);

private:
    static Rectangle SlotRect(const ui::Context& ctx, int slot);
    bool Matches(ItemId id) const;

    const AssetManager* assets_ = nullptr;
    Tab tab_ = Tab::Items;
    Filter filter_ = Filter::All;
    int drag_ = -1;
    std::array<ui::ButtonAnim, 8> anims_{};
};

}  // namespace elymon
