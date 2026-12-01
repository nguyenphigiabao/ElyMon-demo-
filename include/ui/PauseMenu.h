#pragma once

#include <array>

#include "ui/UI.h"

namespace elymon {

class InputManager;

// Pause menu. Pet Collection, Pet Shop and Save & Exit are added to this menu
// by the phases that implement them.
class PauseMenu {
public:
    enum class Action { None, Resume, Crafting, Settings, MainMenu };

    void Reset() { focus_ = 0; }
    Action Draw(ui::Context& ctx, const InputManager& input);

private:
    int focus_ = 0;
    std::array<ui::ButtonAnim, 4> anims_{};
};

}  // namespace elymon
