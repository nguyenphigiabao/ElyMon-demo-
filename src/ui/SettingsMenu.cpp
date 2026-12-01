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

// Keyboard navigation follows the two columns, then Back.
enum Row {
    kDisplay = 0,
    kFps,
    kUnlock,
    kScale,
    kCasting,
    kVfx,
    kShake,
    kShakeIntensity,
    kMaster,
    kSfx,
    kMusic,
    kBack,
    kRowCount
};
}  // namespace

SettingsMenu::Action SettingsMenu::Draw(ui::Context& ctx, const InputManager& input, GameSettings& settings,
                                        bool fullscreen) {
    ui::DimScreen(ctx, 0.5f);

    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    const float rowH = ctx.S(54.0f);
    const float gap = ctx.S(12.0f);
    const float sectionH = ctx.S(36.0f);
    const float panelW = ctx.S(1180.0f);
    const float panelH = ctx.S(120.0f) + sectionH * 2.0f + 6.0f * (rowH + gap) + rowH + ctx.S(40.0f);
    const Rectangle panel{W * 0.5f - panelW * 0.5f, H * 0.5f - panelH * 0.5f, panelW, panelH};
    ui::DrawPanel(panel, ctx.S(24.0f), ctx.S(2.5f), ui::theme::kPanelSolid);
    ui::DrawTextCentered(*ctx.titleFont, "Settings", {W * 0.5f, panel.y + ctx.S(54.0f)}, ctx.S(52.0f), ui::theme::kGold,
                         ui::theme::kOutline, ctx.S(3.0f));

    if (input.IsPressed(elymon::Action::MenuDown)) focus_ = (focus_ + 1) % kRowCount;
    if (input.IsPressed(elymon::Action::MenuUp)) focus_ = (focus_ + kRowCount - 1) % kRowCount;
    const bool confirm = input.IsPressed(elymon::Action::MenuConfirm);
    const bool left = input.IsPressed(elymon::Action::MenuLeft);
    const bool right = input.IsPressed(elymon::Action::MenuRight);

    Action result = Action::None;
    const float colW = (panel.width - ctx.S(120.0f)) * 0.5f;
    const float colX[2] = {panel.x + ctx.S(40.0f), panel.x + ctx.S(80.0f) + colW};
    const float controlW = ctx.S(250.0f);
    const float labelSize = ctx.S(24.0f);
    const float top = panel.y + ctx.S(104.0f);

    // Each row: column, y. The right column has a second section header (Audio) before Master volume.
    auto rowRect = [&](int row) -> Rectangle {
        const int col = row >= kVfx ? 1 : 0;
        const int index = col == 0 ? row : row - kVfx;
        float y = top + sectionH + static_cast<float>(index) * (rowH + gap);
        if (row >= kMaster) y += sectionH;
        return {colX[col] + colW - controlW, y, controlW, rowH};
    };
    auto label = [&](int row, const char* text) {
        const Rectangle r = rowRect(row);
        const int col = row >= kVfx ? 1 : 0;
        const Color c = focus_ == row ? ui::theme::kGold : ui::theme::kText;
        ui::DrawTextOutlined(*ctx.font, text, {colX[col], r.y + (rowH - labelSize) * 0.5f}, labelSize, c,
                             ui::theme::kOutline, ctx.S(2.0f));
        if (CheckCollisionPointRec(ctx.mouse, {colX[col], r.y, colW, rowH})) focus_ = row;
    };
    auto section = [&](float x, float y, const char* text) {
        ui::DrawTextOutlined(*ctx.font, text, {x, y + ctx.S(4.0f)}, ctx.S(20.0f), ui::theme::kGold, ui::theme::kOutline,
                             ctx.S(1.5f));
        DrawRectangleRec({x, y + ctx.S(30.0f), colW, ctx.S(2.0f)}, ui::theme::kBorder);
    };
    section(colX[0], top, "General");
    section(colX[1], top, "Graphics");
    section(colX[1], rowRect(kMaster).y - sectionH - gap * 0.5f, "Audio");

    auto toggle = [&](int row, int anim, const char* text, const std::string& value, const char* tip) {
        label(row, text);
        const bool clicked = ui::Button(ctx, rowRect(row), value, anims_[static_cast<std::size_t>(anim)], focus_ == row,
                                        true, tip, 22.0f);
        return clicked || (focus_ == row && (confirm || left || right));
    };

    // General
    if (toggle(kDisplay, 0, "Display Mode", fullscreen ? "Fullscreen" : "Windowed",
               "F11 or Alt+Enter also switches the display mode.")) {
        result = Action::ToggleFullscreen;
    }
    if (toggle(kFps, 1, "Show FPS", settings.showFps ? "On" : "Off", nullptr)) settings.showFps = !settings.showFps;
    if (toggle(kUnlock, 10, "Unlock FPS", settings.unlockFps ? "On" : "Off",
               "Let the game render as fast as your computer allows.")) settings.unlockFps = !settings.unlockFps;
    {
        label(kScale, "Interface Scale");
        const Rectangle r = rowRect(kScale);
        const float small = rowH;
        if (ui::Button(ctx, {r.x, r.y, small, rowH}, "-", anims_[2], false, settings.uiScale > kMinUiScale + 0.001f,
                       nullptr, 28.0f) ||
            (focus_ == kScale && left)) {
            settings.uiScale = StepScale(settings.uiScale, -1.0f);
        }
        if (ui::Button(ctx, {r.x + r.width - small, r.y, small, rowH}, "+", anims_[3], false,
                       settings.uiScale < kMaxUiScale - 0.001f, nullptr, 28.0f) ||
            (focus_ == kScale && right)) {
            settings.uiScale = StepScale(settings.uiScale, 1.0f);
        }
        const std::string value = std::to_string(static_cast<int>(std::lround(settings.uiScale * 100.0f))) + "%";
        ui::DrawTextCentered(*ctx.font, value, {r.x + r.width * 0.5f, r.y + rowH * 0.5f}, ctx.S(24.0f),
                             focus_ == kScale ? ui::theme::kGoldLight : ui::theme::kText, ui::theme::kOutline,
                             ctx.S(2.0f));
    }
    if (toggle(kCasting, 7, "Skill Casting", settings.castWithIndicator ? "Indicator" : "Instant",
               settings.castWithIndicator ? "Hold Q/E/F/R to aim with an indicator, release to cast."
                                          : "Q/E/F/R cast immediately at the mouse cursor.")) {
        settings.castWithIndicator = !settings.castWithIndicator;
    }

    // Graphics
    {
        label(kVfx, "VFX Quality");
        const bool clicked = ui::Button(ctx, rowRect(kVfx), VfxQualityName(settings.vfxQuality), anims_[4], focus_ == kVfx,
                                        true, "Amount of particles, glow and decals. Never changes damage or skill areas.",
                                        22.0f);
        int q = static_cast<int>(settings.vfxQuality);
        if (clicked || (focus_ == kVfx && (confirm || right))) q = (q + 1) % 4;
        if (focus_ == kVfx && left) q = (q + 3) % 4;
        settings.vfxQuality = static_cast<VfxQuality>(q);
    }
    if (toggle(kShake, 8, "Screen Shake", settings.screenShake ? "On" : "Off",
               "Camera shake on explosions, ground slams and Ultimates (visual only).")) {
        settings.screenShake = !settings.screenShake;
    }
    auto slider = [&](int row, const char* text, float& value, bool& drag) {
        label(row, text);
        const Rectangle r = rowRect(row);
        const float valueW = ctx.S(64.0f);
        ui::Slider(ctx, {r.x - valueW * 0.2f, r.y, r.width - valueW, rowH}, value, drag, focus_ == row,
                   focus_ == row && left, focus_ == row && right);
        const std::string pct = std::to_string(static_cast<int>(std::lround(value * 100.0f))) + "%";
        ui::DrawTextCentered(*ctx.font, pct, {r.x + r.width - valueW * 0.45f, r.y + rowH * 0.5f}, ctx.S(22.0f),
                             focus_ == row ? ui::theme::kGoldLight : ui::theme::kText, ui::theme::kOutline, ctx.S(1.5f));
    };
    slider(kShakeIntensity, "Shake Intensity", settings.shakeIntensity, dragging_[0]);
    slider(kMaster, "Master Volume", settings.masterVolume, dragging_[1]);
    slider(kSfx, "SFX Volume", settings.sfxVolume, dragging_[2]);
    slider(kMusic, "Music Volume", settings.musicVolume, dragging_[3]);

    // Back
    {
        const float bw = ctx.S(300.0f);
        const Rectangle r{W * 0.5f - bw * 0.5f, panel.y + panel.height - rowH - ctx.S(28.0f), bw, rowH};
        if (CheckCollisionPointRec(ctx.mouse, r)) focus_ = kBack;
        if (ui::Button(ctx, r, "Back", anims_[9], focus_ == kBack) || (focus_ == kBack && confirm)) result = Action::Back;
    }
    return result;
}

}  // namespace elymon
