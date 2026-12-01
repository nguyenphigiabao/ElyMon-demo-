#include "ui/DeathScreen.h"

#include <algorithm>
#include <string>
#include <vector>

#include "core/GameSession.h"
#include "core/InputManager.h"
#include "core/MathUtils.h"
#include "gfx/Shapes.h"

namespace elymon {

using namespace elymon::math;

namespace {
constexpr Color kDeathRed{226, 84, 72, 255};
constexpr Color kLost{255, 140, 124, 255};
constexpr Color kKept{150, 226, 140, 255};

std::string Count(int n, const char* what) { return std::to_string(n) + " " + what; }
}  // namespace

DeathScreen::Action DeathScreen::Draw(ui::Context& ctx, const InputManager& input, const GameSession& session, bool canSave) {
    time_ += ctx.dt;
    const float in = Clamp(time_ / 0.9f, 0.0f, 1.0f);      // the world dims first,
    const float ui = Clamp((time_ - 0.5f) / 0.6f, 0.0f, 1.0f);  // then the panel fades in
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);

    ui::DimScreen(ctx, 0.62f * in);
    // A dark red vignette at the edges.
    const Color edge = gfx::WithAlpha(Color{70, 8, 6, 255}, 0.55f * in);
    DrawRectangleGradientV(0, 0, static_cast<int>(W), static_cast<int>(H * 0.28f), edge, BLANK);
    DrawRectangleGradientV(0, static_cast<int>(H * 0.72f), static_cast<int>(W), static_cast<int>(H * 0.28f) + 1, BLANK, edge);

    const GameSession::DeathReport& d = session.LastDeath();
    const float titleY = H * 0.5f - ctx.S(300.0f) - ctx.S(18.0f) * (1.0f - in);
    ui::DrawTextCentered(*ctx.titleFont, "YOU DIED", {W * 0.5f, titleY}, ctx.S(104.0f),
                         gfx::WithAlpha(kDeathRed, in), gfx::WithAlpha(ui::theme::kOutline, in), ctx.S(4.0f));
    ui::DrawTextCentered(*ctx.font, "Defeated by " + std::string(d.killer == "the wild" ? "the wild" : "a " + d.killer),
                         {W * 0.5f, titleY + ctx.S(76.0f)}, ctx.S(26.0f), gfx::WithAlpha(ui::theme::kTextMuted, in),
                         gfx::WithAlpha(ui::theme::kOutline, in), ctx.S(2.0f));
    if (ui <= 0.0f) return Action::None;

    // --- What was lost / what was kept ---
    std::vector<std::string> lost;
    lost.push_back("Player Level " + std::to_string(d.level) + "  ->  1");
    lost.push_back("Player EXP " + std::to_string(d.experience) + "  ->  0");
    lost.push_back("Gold " + std::to_string(d.items.gold) + "  ->  0");
    std::string inv;
    auto add = [&inv](int n, const char* what) {
        if (n <= 0) return;
        if (!inv.empty()) inv += ", ";
        inv += Count(n, what);
    };
    // Every item carried (tools are listed on their own line below; the Apple Crossbow is kept).
    for (int i = 1; i < kItemCount; ++i) {
        const ItemId id = static_cast<ItemId>(i);
        if (id == ItemId::Sword || id == ItemId::Axe || id == ItemId::Pickaxe || id == ItemId::AppleCrossbow) continue;
        add(d.items.Count(id), GetItemInfo(id).name.c_str());
    }
    lost.push_back(inv.empty() ? "Inventory (it was empty)" : "Inventory: " + inv);
    if (d.tools.empty()) {
        lost.push_back("No crafted tools");
    } else {
        std::string tools;
        for (const std::string& t : d.tools) tools += (tools.empty() ? "" : ", ") + t;
        lost.push_back("Tools: " + tools);
    }

    std::vector<std::string> kept;
    if (!d.petName.empty()) {
        kept.push_back(d.petName + "  -  Level " + std::to_string(d.petLevel) + (d.petKnockedOut ? " (resting)" : ""));
        kept.push_back("Pet skills, ranks and Skill Points");
    }
    kept.push_back("Apple Crossbow (starter item)");
    kept.push_back("World map: " + std::to_string(d.discoveredBiomes) + " / 6 biomes discovered");
    kept.push_back("Buildings and stored items");
    kept.push_back("Biome Rotation timer and Settings");

    const float a = ui;
    const float panelW = ctx.S(1040.0f);
    const float rowH = ctx.S(34.0f);
    const int rows = static_cast<int>(std::max(lost.size(), kept.size()));
    const float panelH = ctx.S(96.0f) + rowH * static_cast<float>(rows) + ctx.S(160.0f);
    const Rectangle panel{W * 0.5f - panelW * 0.5f, titleY + ctx.S(130.0f), panelW, panelH};
    ui::DrawPanel(panel, ctx.S(22.0f), ctx.S(2.5f), gfx::WithAlpha(ui::theme::kPanelSolid, 0.94f * a),
                  gfx::WithAlpha(Color{150, 74, 60, 255}, a));
    const float colW = panelW * 0.5f;
    const float headY = panel.y + ctx.S(40.0f);
    const Color outline = gfx::WithAlpha(ui::theme::kOutline, a);
    ui::DrawTextCentered(*ctx.font, "LOST", {panel.x + colW * 0.5f, headY}, ctx.S(30.0f), gfx::WithAlpha(kLost, a), outline,
                         ctx.S(2.0f));
    ui::DrawTextCentered(*ctx.font, "KEPT", {panel.x + colW * 1.5f, headY}, ctx.S(30.0f), gfx::WithAlpha(kKept, a), outline,
                         ctx.S(2.0f));
    DrawLineEx({panel.x + colW, panel.y + ctx.S(22.0f)}, {panel.x + colW, panel.y + ctx.S(86.0f) + rowH * static_cast<float>(rows)},
               ctx.S(1.5f), gfx::WithAlpha(ui::theme::kBorder, 0.35f * a));
    for (std::size_t i = 0; i < lost.size(); ++i) {
        const Vector2 at{panel.x + ctx.S(40.0f), panel.y + ctx.S(76.0f) + rowH * static_cast<float>(i)};
        DrawCircleV({at.x - ctx.S(14.0f), at.y + ctx.S(12.0f)}, ctx.S(4.0f), gfx::WithAlpha(kLost, a));
        ui::DrawTextOutlined(*ctx.font, lost[i], at, ctx.S(22.0f), gfx::WithAlpha(ui::theme::kText, a), outline, ctx.S(1.5f));
    }
    for (std::size_t i = 0; i < kept.size(); ++i) {
        const Vector2 at{panel.x + colW + ctx.S(40.0f), panel.y + ctx.S(76.0f) + rowH * static_cast<float>(i)};
        DrawCircleV({at.x - ctx.S(14.0f), at.y + ctx.S(12.0f)}, ctx.S(4.0f), gfx::WithAlpha(kKept, a));
        ui::DrawTextOutlined(*ctx.font, kept[i], at, ctx.S(22.0f), gfx::WithAlpha(ui::theme::kText, a), outline, ctx.S(1.5f));
    }

    // --- Buttons ---
    if (input.IsPressed(elymon::Action::MenuDown) || input.IsPressed(elymon::Action::MenuUp) || IsKeyPressed(KEY_LEFT) ||
        IsKeyPressed(KEY_RIGHT)) {
        focus_ = canSave ? 1 - focus_ : 0;
    }
    const float bw = ctx.S(430.0f);
    const float bh = ctx.S(62.0f);
    const float by = panel.y + panel.height - ctx.S(124.0f);
    const Rectangle respawn{W * 0.5f - bw - ctx.S(14.0f), by, bw, bh};
    const Rectangle save{W * 0.5f + ctx.S(14.0f), by, bw, bh};
    Action result = Action::None;
    if (ui >= 1.0f) {
        if (CheckCollisionPointRec(ctx.mouse, respawn)) focus_ = 0;
        if (canSave && CheckCollisionPointRec(ctx.mouse, save)) focus_ = 1;
        if (ui::Button(ctx, respawn, "RESPAWN", anims_[0], focus_ == 0, true, nullptr, 30.0f)) result = Action::Respawn;
        // The run was already saved after the death penalty; this saves again and leaves.
        if (ui::Button(ctx, save, "SAVE GAME & RETURN TO MENU", anims_[1], focus_ == 1, canSave,
                       canSave ? nullptr : "Saving is off in this test run.", 22.0f)) {
            result = Action::SaveAndQuit;
        }
        if (result == Action::None && input.IsPressed(elymon::Action::MenuConfirm)) {
            result = focus_ == 1 && canSave ? Action::SaveAndQuit : Action::Respawn;
        }
    } else {
        // Fading in: drawn but not clickable yet (a held mouse button must not respawn by accident).
        ui::DrawPanel(respawn, ctx.S(14.0f), ctx.S(2.0f), gfx::WithAlpha(ui::theme::kPanel, a), gfx::WithAlpha(ui::theme::kBorder, a));
        ui::DrawTextCentered(*ctx.font, "RESPAWN", {respawn.x + bw * 0.5f, respawn.y + bh * 0.5f}, ctx.S(30.0f),
                             gfx::WithAlpha(ui::theme::kText, a), outline, ctx.S(2.0f));
        ui::DrawPanel(save, ctx.S(14.0f), ctx.S(2.0f), gfx::WithAlpha(ui::theme::kPanel, a),
                      gfx::WithAlpha(ui::theme::kTextDisabled, a));
        ui::DrawTextCentered(*ctx.font, "SAVE GAME & RETURN TO MENU", {save.x + bw * 0.5f, save.y + bh * 0.5f}, ctx.S(22.0f),
                             gfx::WithAlpha(ui::theme::kTextDisabled, a), outline, 0.0f);
    }
    ui::DrawTextCentered(*ctx.font, "You wake up at the camp with full health and the starter items.",
                         {W * 0.5f, by + bh + ctx.S(26.0f)}, ctx.S(18.0f), gfx::WithAlpha(ui::theme::kTextMuted, a), outline,
                         ctx.S(1.5f));
    return result;
}

}  // namespace elymon
