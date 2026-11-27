#include "ui/SettingsMenu.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "core/InputManager.h"

namespace elymon {

namespace {
constexpr float kMinUiScale = 0.8f;
constexpr float kMaxUiScale = 1.3f;
constexpr float kUiScaleStep = 0.1f;

float StepScale(float value, float dir) {
    const float next = std::round((value + dir * kUiScaleStep) * 10.0f) / 10.0f;
    return std::clamp(next, kMinUiScale, kMaxUiScale);
}
}  // namespace

SettingsMenu::Action SettingsMenu::Draw(ui::Context& ctx, const InputManager& input, GameSettings& settings,
                                        bool fullscreen) {
    constexpr int kRows = 5;  // display, fps, ui scale, skill casting, back
    ui::DimScreen(ctx, 0.5f);

    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    const float panelW = ctx.S(640.0f);
    const float rowH = ctx.S(62.0f);
    const float gap = ctx.S(16.0f);
    const float panelH = ctx.S(140.0f) + kRows * (rowH + gap) + ctx.S(10.0f);
    const Rectangle panel{W * 0.5f - panelW * 0.5f, H * 0.5f - panelH * 0.5f, panelW, panelH};
    ui::DrawPanel(panel, ctx.S(24.0f), ctx.S(2.5f), ui::theme::kPanelSolid);
    ui::DrawTextCentered(*ctx.titleFont, "Settings", {W * 0.5f, panel.y + ctx.S(58.0f)}, ctx.S(54.0f),
                         ui::theme::kGold, ui::theme::kOutline, ctx.S(3.0f));

    if (input.IsPressed(elymon::Action::MenuDown)) focus_ = (focus_ + 1) % kRows;
    if (input.IsPressed(elymon::Action::MenuUp)) focus_ = (focus_ + kRows - 1) % kRows;
    const bool confirm = input.IsPressed(elymon::Action::MenuConfirm);
    const bool left = input.IsPressed(elymon::Action::MenuLeft);
    const bool right = input.IsPressed(elymon::Action::MenuRight);

    Action result = Action::None;
    const float labelX = panel.x + ctx.S(40.0f);
    const float controlW = ctx.S(250.0f);
    const float controlX = panel.x + panel.width - ctx.S(40.0f) - controlW;
    const float labelSize = ctx.S(26.0f);

    auto rowY = [&](int row) { return panel.y + ctx.S(118.0f) + static_cast<float>(row) * (rowH + gap); };
    auto label = [&](int row, const char* text) {
        const Color c = focus_ == row ? ui::theme::kGold : ui::theme::kText;
        ui::DrawTextOutlined(*ctx.font, text, {labelX, rowY(row) + (rowH - labelSize) * 0.5f}, labelSize, c,
                             ui::theme::kOutline, ctx.S(2.0f));
    };

    // Row 0: display mode
    label(0, "Display Mode");
    {
        const Rectangle r{controlX, rowY(0), controlW, rowH};
        if (CheckCollisionPointRec(ctx.mouse, r)) focus_ = 0;
        const bool clicked = ui::Button(ctx, r, fullscreen ? "Fullscreen" : "Windowed", anims_[0], focus_ == 0, true,
                                        "F11 or Alt+Enter also switches the display mode.", 24.0f);
        if (clicked || (focus_ == 0 && (confirm || left || right))) result = Action::ToggleFullscreen;
    }

    // Row 1: FPS counter
    label(1, "Show FPS");
    {
        const Rectangle r{controlX, rowY(1), controlW, rowH};
        if (CheckCollisionPointRec(ctx.mouse, r)) focus_ = 1;
        const bool clicked = ui::Button(ctx, r, settings.showFps ? "On" : "Off", anims_[1], focus_ == 1, true,
                                        nullptr, 24.0f);
        if (clicked || (focus_ == 1 && (confirm || left || right))) settings.showFps = !settings.showFps;
    }

    // Row 2: UI scale with - / + buttons
    label(2, "Interface Scale");
    {
        const float small = rowH;
        const Rectangle minus{controlX, rowY(2), small, rowH};
        const Rectangle plus{controlX + controlW - small, rowY(2), small, rowH};
        const Rectangle valueRect{controlX + small, rowY(2), controlW - small * 2.0f, rowH};
        if (CheckCollisionPointRec(ctx.mouse, {controlX, rowY(2), controlW, rowH})) focus_ = 2;
        if (ui::Button(ctx, minus, "-", anims_[2], false, settings.uiScale > kMinUiScale + 0.001f, nullptr, 30.0f) ||
            (focus_ == 2 && left)) {
            settings.uiScale = StepScale(settings.uiScale, -1.0f);
        }
        if (ui::Button(ctx, plus, "+", anims_[3], false, settings.uiScale < kMaxUiScale - 0.001f, nullptr, 30.0f) ||
            (focus_ == 2 && right)) {
            settings.uiScale = StepScale(settings.uiScale, 1.0f);
        }
        const std::string value = std::to_string(static_cast<int>(std::lround(settings.uiScale * 100.0f))) + "%";
        ui::DrawTextCentered(*ctx.font, value, {valueRect.x + valueRect.width * 0.5f, valueRect.y + rowH * 0.5f},
                             ctx.S(26.0f), focus_ == 2 ? ui::theme::kGoldLight : ui::theme::kText,
                             ui::theme::kOutline, ctx.S(2.0f));
    }

    // Row 3: pet skill casting mode
    label(3, "Skill Casting");
    {
        const Rectangle r{controlX, rowY(3), controlW, rowH};
        if (CheckCollisionPointRec(ctx.mouse, r)) focus_ = 3;
        const bool clicked = ui::Button(ctx, r, settings.castWithIndicator ? "Indicator" : "Instant", anims_[5],
                                        focus_ == 3, true,
                                        settings.castWithIndicator
                                            ? "Hold Q/E/F to aim with an indicator, release to cast."
                                            : "Q/E/F cast immediately at the mouse cursor.",
                                        24.0f);
        if (clicked || (focus_ == 3 && (confirm || left || right))) {
            settings.castWithIndicator = !settings.castWithIndicator;
        }
    }

    // Row 4: back
    {
        const float bw = ctx.S(300.0f);
        const Rectangle r{W * 0.5f - bw * 0.5f, rowY(4) + ctx.S(10.0f), bw, rowH};
        if (CheckCollisionPointRec(ctx.mouse, r)) focus_ = 4;
        if (ui::Button(ctx, r, "Back", anims_[4], focus_ == 4) || (focus_ == 4 && confirm)) result = Action::Back;
    }

    return result;
}

}  // namespace elymon
