#pragma once

#include <array>

#include "core/GameSettings.h"
#include "ui/UI.h"

namespace elymon {

class InputManager;

// Settings screen, two columns:
//   General  - display mode, FPS counter, interface scale, skill casting mode
//   Graphics - VFX quality, screen shake on/off and intensity
//   Audio    - master / SFX / music volume sliders (applied immediately)
// The caller saves the settings when the screen closes and on exit.
class SettingsMenu {
public:
    enum class Action { None, Back, ToggleFullscreen };

    void Reset() { focus_ = 0; }
    Action Draw(ui::Context& ctx, const InputManager& input, GameSettings& settings, bool fullscreen);

private:
    int focus_ = 0;
    std::array<ui::ButtonAnim, 11> anims_{};
    std::array<bool, 4> dragging_{};  // shake intensity, master, sfx, music
};

}  // namespace elymon
