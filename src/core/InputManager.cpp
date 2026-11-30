#include "core/InputManager.h"

#include <cmath>
#include <utility>

namespace elymon {
namespace {

InputBinding Key(int code) { return {InputBinding::Device::Keyboard, code}; }
InputBinding Mouse(int code) { return {InputBinding::Device::Mouse, code}; }

}  // namespace

InputManager::InputManager() {
    SetBindings(Action::MoveUp, {Key(KEY_W)});
    SetBindings(Action::MoveLeft, {Key(KEY_A)});
    SetBindings(Action::MoveDown, {Key(KEY_S)});
    SetBindings(Action::MoveRight, {Key(KEY_D)});
    SetBindings(Action::UseTool, {Mouse(MOUSE_BUTTON_LEFT)});
    SetBindings(Action::CommandPet, {Mouse(MOUSE_BUTTON_RIGHT)});
    SetBindings(Action::PetSkill1, {Key(KEY_Q)});
    SetBindings(Action::PetSkill2, {Key(KEY_E)});
    SetBindings(Action::PetSkill3, {Key(KEY_F)});
    SetBindings(Action::PetUltimate, {Key(KEY_R)});
    SetBindings(Action::RecallPet, {Key(KEY_SPACE)});
    SetBindings(Action::SelectSword, {Key(KEY_ONE)});
    SetBindings(Action::SelectAxe, {Key(KEY_TWO)});
    SetBindings(Action::SelectPickaxe, {Key(KEY_THREE)});
    SetBindings(Action::SelectBareHands, {Key(KEY_FOUR)});
    SetBindings(Action::SelectApple, {Key(KEY_FIVE)});
    SetBindings(Action::SelectFeeder, {Key(KEY_SIX)});
    SetBindings(Action::SelectSlot7, {Key(KEY_SEVEN)});
    SetBindings(Action::SelectSlot8, {Key(KEY_EIGHT)});
    SetBindings(Action::SelectSlot9, {Key(KEY_NINE)});
    SetBindings(Action::Statistics, {Key(KEY_TAB)});
    SetBindings(Action::PetCollection, {Key(KEY_P)});
    SetBindings(Action::Crafting, {Key(KEY_C)});
    SetBindings(Action::WorldMap, {Key(KEY_M)});
    SetBindings(Action::Pause, {Key(KEY_ESCAPE)});
    SetBindings(Action::ToggleFullscreen, {Key(KEY_F11)});
    SetBindings(Action::ToggleDebug, {Key(KEY_F3)});
    SetBindings(Action::MenuUp, {Key(KEY_W), Key(KEY_UP)});
    SetBindings(Action::MenuDown, {Key(KEY_S), Key(KEY_DOWN)});
    SetBindings(Action::MenuLeft, {Key(KEY_A), Key(KEY_LEFT)});
    SetBindings(Action::MenuRight, {Key(KEY_D), Key(KEY_RIGHT)});
    SetBindings(Action::MenuConfirm, {Key(KEY_ENTER), Key(KEY_KP_ENTER), Key(KEY_SPACE)});
    SetBindings(Action::MenuBack, {Key(KEY_ESCAPE)});
}

void InputManager::Update() {
    mouse_ = GetMousePosition();
    altDown_ = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);
    ctrlDown_ = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
}

bool InputManager::IsDown(Action action) const {
    for (const InputBinding& b : bindings_[Index(action)]) {
        if (b.device == InputBinding::Device::Keyboard ? IsKeyDown(b.code) : IsMouseButtonDown(b.code)) return true;
    }
    return false;
}

bool InputManager::IsPressed(Action action) const {
    const bool enterPressed = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    if (action == Action::ToggleFullscreen && altDown_ && enterPressed) return true;
    if (action == Action::MenuConfirm && altDown_) return false;  // Alt+Enter is reserved for fullscreen

    for (const InputBinding& b : bindings_[Index(action)]) {
        if (b.device == InputBinding::Device::Keyboard ? IsKeyPressed(b.code) : IsMouseButtonPressed(b.code)) {
            return true;
        }
    }
    return false;
}

bool InputManager::IsReleased(Action action) const {
    for (const InputBinding& b : bindings_[Index(action)]) {
        if (b.device == InputBinding::Device::Keyboard ? IsKeyReleased(b.code) : IsMouseButtonReleased(b.code)) {
            return true;
        }
    }
    return false;
}

Vector2 InputManager::MoveVector() const {
    return NormalizeMoveInput(IsDown(Action::MoveUp), IsDown(Action::MoveDown), IsDown(Action::MoveLeft),
                              IsDown(Action::MoveRight));
}

void InputManager::SetBindings(Action action, std::vector<InputBinding> bindings) {
    bindings_[Index(action)] = std::move(bindings);
}

const std::vector<InputBinding>& InputManager::Bindings(Action action) const { return bindings_[Index(action)]; }

Vector2 InputManager::NormalizeMoveInput(bool up, bool down, bool left, bool right) {
    float x = 0.0f;
    float y = 0.0f;
    if (left) x -= 1.0f;
    if (right) x += 1.0f;
    if (up) y -= 1.0f;
    if (down) y += 1.0f;
    const float lengthSq = x * x + y * y;
    if (lengthSq <= 0.0f) return {0.0f, 0.0f};
    const float inv = 1.0f / std::sqrt(lengthSq);
    return {x * inv, y * inv};
}

}  // namespace elymon
