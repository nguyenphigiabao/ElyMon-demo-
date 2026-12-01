#include "ui/PauseMenu.h"

#include "core/InputManager.h"

namespace elymon {

PauseMenu::Action PauseMenu::Draw(ui::Context& ctx, const InputManager& input) {
    constexpr int kCount = 4;
    constexpr const char* kLabels[kCount] = {"Resume Game", "Crafting", "Settings", "Main Menu"};

    ui::DimScreen(ctx, 0.45f);
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    const float bw = ctx.S(360.0f);
    const float bh = ctx.S(62.0f);
    const float gap = ctx.S(16.0f);
    const float panelH = ctx.S(130.0f) + kCount * (bh + gap);
    const Rectangle panel{W * 0.5f - ctx.S(230.0f), H * 0.5f - panelH * 0.5f, ctx.S(460.0f), panelH};
    ui::DrawPanel(panel, ctx.S(24.0f), ctx.S(2.5f), ui::theme::kPanelSolid);
    ui::DrawTextCentered(*ctx.titleFont, "Paused", {W * 0.5f, panel.y + ctx.S(56.0f)}, ctx.S(54.0f),
                         ui::theme::kGold, ui::theme::kOutline, ctx.S(3.0f));

    if (input.IsPressed(elymon::Action::MenuDown)) focus_ = (focus_ + 1) % kCount;
    if (input.IsPressed(elymon::Action::MenuUp)) focus_ = (focus_ + kCount - 1) % kCount;

    Action result = Action::None;
    for (int i = 0; i < kCount; ++i) {
        const Rectangle r{W * 0.5f - bw * 0.5f, panel.y + ctx.S(110.0f) + static_cast<float>(i) * (bh + gap), bw, bh};
        if (CheckCollisionPointRec(ctx.mouse, r)) focus_ = i;
        if (ui::Button(ctx, r, kLabels[i], anims_[static_cast<std::size_t>(i)], focus_ == i)) {
            result = static_cast<Action>(i + 1);
        }
    }
    if (result == Action::None && input.IsPressed(elymon::Action::MenuConfirm)) result = static_cast<Action>(focus_ + 1);
    return result;
}

}  // namespace elymon
