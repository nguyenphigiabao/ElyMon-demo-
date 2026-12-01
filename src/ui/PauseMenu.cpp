#include "ui/PauseMenu.h"

#include "core/InputManager.h"

namespace elymon {

PauseMenu::Action PauseMenu::Draw(ui::Context& ctx, const InputManager& input, bool canSave) {
    constexpr int kCount = 5;
    // Demo Save System: Save Game, and Save & Return to Menu (plain "Main Menu" when saving is
    // off, e.g. dev test runs that must never touch the player's save).
    const char* labels[kCount] = {"Resume Game", "Save Game", "Crafting", "Settings",
                                  canSave ? "Save & Return to Menu" : "Main Menu"};
    const bool enabled[kCount] = {true, canSave, true, true, true};
    constexpr Action kActions[kCount] = {Action::Resume, Action::Save, Action::Crafting, Action::Settings, Action::SaveAndMenu};

    ui::DimScreen(ctx, 0.45f);
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    const float bw = ctx.S(380.0f);
    const float bh = ctx.S(62.0f);
    const float gap = ctx.S(16.0f);
    const float panelH = ctx.S(130.0f) + kCount * (bh + gap);
    const Rectangle panel{W * 0.5f - ctx.S(240.0f), H * 0.5f - panelH * 0.5f, ctx.S(480.0f), panelH};
    ui::DrawPanel(panel, ctx.S(24.0f), ctx.S(2.5f), ui::theme::kPanelSolid);
    ui::DrawTextCentered(*ctx.titleFont, "Paused", {W * 0.5f, panel.y + ctx.S(56.0f)}, ctx.S(54.0f),
                         ui::theme::kGold, ui::theme::kOutline, ctx.S(3.0f));

    auto step = [&](int dir) {
        for (int i = 0; i < kCount; ++i) {
            focus_ = (focus_ + dir + kCount) % kCount;
            if (enabled[focus_]) break;
        }
    };
    if (input.IsPressed(elymon::Action::MenuDown)) step(1);
    if (input.IsPressed(elymon::Action::MenuUp)) step(-1);

    Action result = Action::None;
    for (int i = 0; i < kCount; ++i) {
        const Rectangle r{W * 0.5f - bw * 0.5f, panel.y + ctx.S(110.0f) + static_cast<float>(i) * (bh + gap), bw, bh};
        if (CheckCollisionPointRec(ctx.mouse, r) && enabled[i]) focus_ = i;
        const char* tip = enabled[i] ? nullptr : "Saving is off in this test run.";
        if (ui::Button(ctx, r, labels[i], anims_[static_cast<std::size_t>(i)], focus_ == i, enabled[i], tip,
                       i == kCount - 1 ? 27.0f : 30.0f)) {
            result = kActions[i];
        }
    }
    if (result == Action::None && input.IsPressed(elymon::Action::MenuConfirm) && enabled[focus_]) result = kActions[focus_];
    return result;
}

}  // namespace elymon
