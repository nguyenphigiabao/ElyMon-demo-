#pragma once

#include <array>

#include "core/GameSettings.h"
#include "ui/UI.h"

namespace elymon {

class InputManager;

// Phase 1 settings: display mode, FPS counter and UI scale. Audio, cast mode and
// effect options are added in Phase 8 together with saving settings to disk.
class SettingsMenu {
public:
    enum class Action { None, Back, ToggleFullscreen };

    void Reset() { focus_ = 0; }
    Action Draw(ui::Context& ctx, const InputManager& input, GameSettings& settings, bool fullscreen);

private:
    int focus_ = 0;
    std::array<ui::ButtonAnim, 6> anims_{};
};

}  // namespace elymon
