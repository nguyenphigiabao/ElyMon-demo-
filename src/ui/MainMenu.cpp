#include "ui/MainMenu.h"

#include <algorithm>
#include <cmath>

#include "core/InputManager.h"
#include "core/MathUtils.h"
#include "gfx/Palette.h"
#include "gfx/Shapes.h"

#ifndef ELYMON_VERSION_STRING
#define ELYMON_VERSION_STRING "0.1.0"
#endif

namespace elymon {

using namespace elymon::math;

namespace {

constexpr int kItemCount = 4;
constexpr const char* kLabels[kItemCount] = {"New Game", "Continue", "Settings", "Exit Game"};

float EaseOutBack(float t) {
    t = Clamp(t, 0.0f, 1.0f);
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    return 1.0f + c3 * std::pow(t - 1.0f, 3.0f) + c1 * std::pow(t - 1.0f, 2.0f);
}

}  // namespace

void MainMenu::ResetIntro() {
    intro_ = 0.0f;
    focus_ = 0;
    confirm_ = false;
}

MainMenu::Action MainMenu::DrawConfirm(ui::Context& ctx, const InputManager& input) {
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    ui::DimScreen(ctx, 0.55f);
    const Rectangle panel{W * 0.5f - ctx.S(330.0f), H * 0.5f - ctx.S(150.0f), ctx.S(660.0f), ctx.S(300.0f)};
    ui::DrawPanel(panel, ctx.S(24.0f), ctx.S(2.5f), ui::theme::kPanelSolid);
    ui::DrawTextCentered(*ctx.titleFont, "Start a New Game?", {W * 0.5f, panel.y + ctx.S(54.0f)}, ctx.S(44.0f), ui::theme::kGold,
                         ui::theme::kOutline, ctx.S(3.0f));
    ui::DrawTextCentered(*ctx.font, "Your saved game will be replaced by the new one.", {W * 0.5f, panel.y + ctx.S(112.0f)},
                         ctx.S(22.0f), ui::theme::kText, ui::theme::kOutline, ctx.S(1.5f));
    ui::DrawTextCentered(*ctx.font, "(The previous save stays in the backup until the next save.)",
                         {W * 0.5f, panel.y + ctx.S(144.0f)}, ctx.S(18.0f), ui::theme::kTextMuted, ui::theme::kOutline,
                         ctx.S(1.5f));
    if (input.IsPressed(elymon::Action::MenuDown) || input.IsPressed(elymon::Action::MenuUp) ||
        IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_A) || IsKeyPressed(KEY_D)) {
        confirmFocus_ = 1 - confirmFocus_;
    }
    const float bw = ctx.S(270.0f);
    const float bh = ctx.S(62.0f);
    const float by = panel.y + panel.height - bh - ctx.S(34.0f);
    const Rectangle yes{W * 0.5f - bw - ctx.S(12.0f), by, bw, bh};
    const Rectangle no{W * 0.5f + ctx.S(12.0f), by, bw, bh};
    if (CheckCollisionPointRec(ctx.mouse, yes)) confirmFocus_ = 0;
    if (CheckCollisionPointRec(ctx.mouse, no)) confirmFocus_ = 1;
    bool accept = ui::Button(ctx, yes, "New Game", confirmAnims_[0], confirmFocus_ == 0);
    bool cancel = ui::Button(ctx, no, "Cancel", confirmAnims_[1], confirmFocus_ == 1);
    if (!accept && !cancel && input.IsPressed(elymon::Action::MenuConfirm)) (confirmFocus_ == 0 ? accept : cancel) = true;
    if (input.IsPressed(elymon::Action::MenuBack)) cancel = true;
    if (accept || cancel) confirm_ = false;
    return accept ? Action::NewGame : Action::None;
}

void MainMenu::DrawLogo(ui::Context& ctx, float appear) {
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    const float bob = std::sin(ctx.time * 1.4f) * ctx.S(4.0f);
    const Vector2 center{W * 0.5f, H * 0.29f + bob - (1.0f - appear) * ctx.S(40.0f)};
    const unsigned char a = static_cast<unsigned char>(Clamp(appear, 0.0f, 1.0f) * 255.0f);

    // Six element orbs in an arc above the title.
    const Color elements[6] = {palette::kFire,  palette::kIce,       palette::kWater,
                               palette::kEarth, palette::kLightning, palette::kPoison};
    for (int i = 0; i < 6; ++i) {
        const float t = (static_cast<float>(i) - 2.5f) / 2.5f;  // -1..1
        const float angle = -kPi * 0.5f + t * 0.25f;
        const float pulse = 1.0f + 0.08f * std::sin(ctx.time * 3.0f + static_cast<float>(i));
        const Vector2 p = Add({center.x, center.y + ctx.S(900.0f)}, Scale(FromAngle(angle), ctx.S(1060.0f)));
        const float r = ctx.S(14.0f) * pulse * appear;
        DrawCircleV(p, r * 2.0f, gfx::WithAlpha(elements[i], 0.18f * appear));
        gfx::FillCircleOutlined(p, r, ctx.S(3.5f), gfx::WithAlpha(elements[i], appear),
                                gfx::WithAlpha(ui::theme::kOutline, appear));
        DrawCircleV({p.x - r * 0.35f, p.y - r * 0.35f}, r * 0.32f, gfx::WithAlpha(WHITE, 0.7f * appear));
    }

    const Font& font = *ctx.titleFont;
    const float size = ctx.S(168.0f);
    const char* title = "ELYMON";
    const Vector2 m = ui::MeasureText(font, title, size);
    const Vector2 pos{center.x - m.x * 0.5f, center.y - m.y * 0.5f};

    // Drop shadow, thick outline, then a two-tone gold fill (lighter upper half).
    ui::DrawTextOutlined(font, title, {pos.x, pos.y + ctx.S(10.0f)}, size, Color{0, 0, 0, static_cast<unsigned char>(a * 0.45f)},
                         Color{0, 0, 0, static_cast<unsigned char>(a * 0.45f)}, ctx.S(8.0f));
    ui::DrawTextOutlined(font, title, pos, size, Color{255, 196, 72, a}, Color{40, 24, 10, a}, ctx.S(8.0f));
    BeginScissorMode(0, static_cast<int>(pos.y), ctx.screenWidth, static_cast<int>(m.y * 0.52f));
    ui::DrawTextOutlined(font, title, pos, size, Color{255, 232, 150, a}, Color{0, 0, 0, 0}, 0.0f);
    EndScissorMode();

    const char* tagline = "Explore. Survive. Evolve.";
    ui::DrawTextCentered(*ctx.font, tagline, {center.x, center.y + m.y * 0.5f + ctx.S(26.0f)}, ctx.S(34.0f),
                         Color{255, 246, 226, a}, Color{22, 16, 10, a}, ctx.S(3.0f));
}

MainMenu::Action MainMenu::Draw(ui::Context& ctx, const InputManager& input, bool hasSaveGame) {
    intro_ = std::min(1.0f, intro_ + ctx.dt * 1.4f);
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);

    // Vignette so the logo and buttons read clearly over the forest.
    DrawRectangleGradientV(0, 0, ctx.screenWidth, static_cast<int>(H * 0.5f), Color{8, 14, 6, 170},
                           Color{8, 14, 6, 60});
    DrawRectangleGradientV(0, static_cast<int>(H * 0.5f), ctx.screenWidth, static_cast<int>(H * 0.5f) + 1,
                           Color{8, 14, 6, 60}, Color{8, 14, 6, 200});

    DrawLogo(ctx, EaseOutBack(intro_));

    const bool modal = confirm_;  // the New Game confirmation owns the input while open
    const bool enabled[kItemCount] = {true, hasSaveGame, true, true};

    // Keyboard navigation (skips disabled entries).
    auto step = [&](int dir) {
        for (int i = 0; i < kItemCount; ++i) {
            focus_ = (focus_ + dir + kItemCount) % kItemCount;
            if (enabled[focus_]) break;
        }
    };
    if (!modal && input.IsPressed(elymon::Action::MenuDown)) step(1);
    if (!modal && input.IsPressed(elymon::Action::MenuUp)) step(-1);
    if (!enabled[focus_]) step(1);

    const float bw = ctx.S(380.0f);
    const float bh = ctx.S(66.0f);
    const float gap = ctx.S(18.0f);
    const float startY = H * 0.52f;
    Action result = Action::None;

    for (int i = 0; i < kItemCount; ++i) {
        const float appear = EaseOutBack(Clamp(intro_ * 1.6f - 0.15f * static_cast<float>(i), 0.0f, 1.0f));
        const Rectangle r{W * 0.5f - bw * 0.5f + (1.0f - appear) * ctx.S(60.0f),
                          startY + static_cast<float>(i) * (bh + gap), bw, bh};
        if (!modal && CheckCollisionPointRec(ctx.mouse, r) && enabled[i]) focus_ = i;
        const char* tip = (i == 1 && !hasSaveGame) ? "No saved game found." : nullptr;
        if (ui::Button(ctx, r, kLabels[i], anims_[static_cast<std::size_t>(i)], focus_ == i, enabled[i], tip)) {
            result = static_cast<Action>(i + 1);
        }
    }
    if (!modal && result == Action::None && input.IsPressed(elymon::Action::MenuConfirm) && enabled[focus_]) {
        result = static_cast<Action>(focus_ + 1);
    }
    if (modal) result = Action::None;  // the dialog owns the input
    if (result == Action::NewGame && hasSaveGame) {
        confirm_ = true;  // replacing a save asks first
        confirmFocus_ = 1;
        result = Action::None;
    }

    noticeTime_ = std::max(0.0f, noticeTime_ - ctx.dt);
    if (noticeTime_ > 0.0f && !notice_.empty()) {
        const float a = std::min(1.0f, noticeTime_);
        ui::DrawTextCentered(*ctx.font, notice_, {W * 0.5f, startY + kItemCount * (bh + gap) + ctx.S(16.0f)}, ctx.S(22.0f),
                             gfx::WithAlpha(Color{255, 190, 140, 255}, a), gfx::WithAlpha(ui::theme::kOutline, a), ctx.S(2.0f));
    }

    // Footer
    const std::string version = std::string("Version ") + ELYMON_VERSION_STRING + "  -  Phase 1 Prototype";
    const Vector2 vm = ui::MeasureText(*ctx.font, version, ctx.S(20.0f));
    ui::DrawTextOutlined(*ctx.font, version, {W - vm.x - ctx.S(24.0f), H - vm.y - ctx.S(18.0f)}, ctx.S(20.0f),
                         ui::theme::kTextMuted, ui::theme::kOutline, ctx.S(1.5f));
    ui::DrawTextOutlined(*ctx.font, "W/S or Arrows to navigate  -  Enter to select",
                         {ctx.S(24.0f), H - vm.y - ctx.S(18.0f)}, ctx.S(20.0f), ui::theme::kTextMuted,
                         ui::theme::kOutline, ctx.S(1.5f));
    if (modal) return DrawConfirm(ctx, input);
    return result;
}

}  // namespace elymon
