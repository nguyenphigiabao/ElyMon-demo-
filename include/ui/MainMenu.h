#pragma once

#include <array>

#include "ui/UI.h"

namespace elymon {

class InputManager;

class MainMenu {
public:
    enum class Action { None, NewGame, Continue, Settings, Exit };

    void ResetIntro();
    // Draws the menu on top of the animated forest background and handles input.
    Action Draw(ui::Context& ctx, const InputManager& input, bool hasSaveGame);

private:
    void DrawLogo(ui::Context& ctx, float appear);

    int focus_ = 0;
    float intro_ = 0.0f;
    std::array<ui::ButtonAnim, 4> anims_{};
};

}  // namespace elymon
