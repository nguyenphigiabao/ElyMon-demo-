#pragma once

#include <array>

#include "ui/UI.h"

namespace elymon {

class InputManager;
class GameSession;

// Phase 4B Death Screen (PHASE_4_PLAN section 14.1): "YOU DIED" over the dimmed world, what was
// lost and what was kept, RESPAWN, and SAVE GAME & RETURN TO MENU (Demo Save System: the run is
// saved right after the penalty, so loading never brings lost items back).
class DeathScreen {
public:
    enum class Action { None, Respawn, SaveAndQuit };

    void Reset() {
        time_ = 0.0f;
        focus_ = 0;
    }
    // `canSave` false (dev test runs): the save button stays locked.
    Action Draw(ui::Context& ctx, const InputManager& input, const GameSession& session, bool canSave);

private:
    float time_ = 0.0f;
    int focus_ = 0;
    std::array<ui::ButtonAnim, 2> anims_{};
};

}  // namespace elymon
