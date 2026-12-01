#pragma once

#include <array>

#include "ui/UI.h"

namespace elymon {

class InputManager;

// Pause menu. Pet Collection, Pet Shop and Save & Exit are added to this menu
// by the phases that implement them.
class PauseMenu {
public:
    enum class Action { None, Resume, Save, Crafting, Settings, SaveAndMenu };

    void Reset() { focus_ = 0; }
    // `canSave` false: Save Game is locked and the last entry is a plain "Main Menu".
    Action Draw(ui::Context& ctx, const InputManager& input, bool canSave);

private:
    int focus_ = 0;
    std::array<ui::ButtonAnim, 5> anims_{};
};

}  // namespace elymon
