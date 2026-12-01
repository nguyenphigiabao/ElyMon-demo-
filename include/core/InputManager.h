#pragma once

#include <array>
#include <vector>

#include "raylib.h"

namespace elymon {

// Every input action of the game (GAME_DESIGN.md section 8). Actions that belong to
// later phases are bound now so the control scheme stays in one place.
enum class Action {
    MoveUp,
    MoveLeft,
    MoveDown,
    MoveRight,
    UseTool,          // Left mouse button
    CommandPet,       // Right mouse button
    PetSkill1,        // Q
    PetSkill2,        // E
    PetSkill3,        // F
    PetUltimate,      // R
    RecallPet,        // Space
    SelectSword,      // 1
    SelectAxe,        // 2
    SelectPickaxe,    // 3
    SelectBareHands,  // 4
    SelectApple,      // 5
    SelectFeeder,     // 6
    SelectSlot7,      // 7 (Phase 4C-1: hotbar 1-9)
    SelectSlot8,      // 8
    SelectSlot9,      // 9
    Statistics,       // TAB: Inventory (its Statistics tab shows the old tables)
    PetCollection,    // P
    Crafting,         // C
    WorldMap,         // M
    Pause,            // ESC
    ToggleFullscreen, // F11 or Alt+Enter
    ToggleDebug,      // F3
    MenuUp,
    MenuDown,
    MenuLeft,
    MenuRight,
    MenuConfirm,
    MenuBack,
    Count
};

struct InputBinding {
    enum class Device { Keyboard, Mouse };
    Device device = Device::Keyboard;
    int code = 0;
};

class InputManager {
public:
    InputManager();

    // Call once per frame before any query.
    void Update();

    bool IsDown(Action action) const;
    bool IsPressed(Action action) const;
    bool IsReleased(Action action) const;

    // WASD direction, normalized so diagonals are not faster.
    Vector2 MoveVector() const;
    Vector2 MouseScreen() const { return mouse_; }
    bool CtrlDown() const { return ctrlDown_; }  // Ctrl+Q/E/F/R spends a pet Skill Point

    void SetBindings(Action action, std::vector<InputBinding> bindings);
    const std::vector<InputBinding>& Bindings(Action action) const;

    // Pure helper (unit tested): converts four direction flags into a unit vector.
    static Vector2 NormalizeMoveInput(bool up, bool down, bool left, bool right);

private:
    static std::size_t Index(Action action) { return static_cast<std::size_t>(action); }

    std::array<std::vector<InputBinding>, static_cast<std::size_t>(Action::Count)> bindings_{};
    Vector2 mouse_{0.0f, 0.0f};
    bool altDown_ = false;
    bool ctrlDown_ = false;
};

}  // namespace elymon
