#pragma once

#include <array>
#include <string>

#include "ui/UI.h"

namespace elymon {

class InputManager;

class MainMenu {
public:
    enum class Action { None, NewGame, Continue, Settings, Exit };

    void ResetIntro();
    // Draws the menu on top of the animated forest background and handles input.
    // With a saved game, New Game first asks for confirmation (the save is replaced).
    Action Draw(ui::Context& ctx, const InputManager& input, bool hasSaveGame);
    void OpenNewGameConfirm() {  // screenshots (--confirm-new-game)
        confirm_ = true;
        confirmFocus_ = 1;
    }
    // A message under the buttons (a damaged save, a failed load...), shown for `seconds`.
    void SetNotice(std::string text, float seconds = 8.0f) {
        notice_ = std::move(text);
        noticeTime_ = seconds;
    }

private:
    void DrawLogo(ui::Context& ctx, float appear);
    Action DrawConfirm(ui::Context& ctx, const InputManager& input);

    int focus_ = 0;
    float intro_ = 0.0f;
    std::array<ui::ButtonAnim, 4> anims_{};
    bool confirm_ = false;
    int confirmFocus_ = 1;  // Cancel first: a stray Enter never replaces the save
    std::array<ui::ButtonAnim, 2> confirmAnims_{};
    std::string notice_;
    float noticeTime_ = 0.0f;
};

}  // namespace elymon
