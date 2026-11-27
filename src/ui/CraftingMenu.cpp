#include "ui/CraftingMenu.h"

#include <cmath>
#include <string>

#include "core/GameSession.h"
#include "core/InputManager.h"
#include "core/MathUtils.h"
#include "gfx/ProceduralArt.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"

namespace elymon {

using namespace elymon::math;
namespace theme = ui::theme;

void CraftingMenu::Init(const AssetManager& assets) {
    assets_ = &assets;
    for (int t = 0; t < 3; ++t) {
        for (int tier = 0; tier < kTierCount; ++tier) {
            tools_[static_cast<std::size_t>(t)][static_cast<std::size_t>(tier)] =
                assets.Find(sprites::ToolSpriteId(static_cast<ToolKind>(t), tier));
        }
    }
    woodIcon_ = assets.Find(sprites::kIconWood);
}

CraftingMenu::Result CraftingMenu::Draw(ui::Context& ctx, const InputManager& input, const GameSession& session) {
    constexpr int kCards = 3;
    const ToolKind kinds[kCards] = {ToolKind::Sword, ToolKind::Axe, ToolKind::Pickaxe};
    const EquipmentSystem& equipment = session.Equipment();
    const Inventory& items = session.GetPlayer().Items();
    const int level = session.GetPlayer().Level();
    const int tier = session.CurrentTier();

    ui::DimScreen(ctx, 0.5f);
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    const float cardW = ctx.S(320.0f);
    const float cardH = ctx.S(380.0f);
    const float gap = ctx.S(24.0f);
    const float panelW = cardW * kCards + gap * (kCards + 1);
    const float panelH = cardH + ctx.S(230.0f);
    const Rectangle panel{W * 0.5f - panelW * 0.5f, H * 0.5f - panelH * 0.5f, panelW, panelH};
    ui::DrawPanel(panel, ctx.S(26.0f), ctx.S(2.5f), theme::kPanelSolid);
    ui::DrawTextCentered(*ctx.titleFont, "Crafting", {W * 0.5f, panel.y + ctx.S(50.0f)}, ctx.S(54.0f), theme::kGold,
                         theme::kOutline, ctx.S(3.0f));

    // Wood owned
    {
        const std::string text = "You have " + std::to_string(items.wood) + " Wood";
        const Vector2 m = ui::MeasureText(*ctx.font, text, ctx.S(24.0f));
        const float x = W * 0.5f - (m.x + ctx.S(34.0f)) * 0.5f;
        if (assets_ != nullptr) {
            DrawSpriteCentered(assets_->Get(woodIcon_), {x + ctx.S(12.0f), panel.y + ctx.S(102.0f)}, ctx.S(13.0f), 0.0f, WHITE);
        }
        ui::DrawTextOutlined(*ctx.font, text, {x + ctx.S(34.0f), panel.y + ctx.S(102.0f) - m.y * 0.5f}, ctx.S(24.0f),
                             theme::kText, theme::kOutline, ctx.S(1.5f));
    }

    if (input.IsPressed(elymon::Action::MenuRight)) focus_ = (focus_ + 1) % (kCards + 1);
    if (input.IsPressed(elymon::Action::MenuLeft)) focus_ = (focus_ + kCards) % (kCards + 1);
    if (input.IsPressed(elymon::Action::MenuDown)) focus_ = kCards;
    if (input.IsPressed(elymon::Action::MenuUp) && focus_ == kCards) focus_ = 0;
    const bool confirm = input.IsPressed(elymon::Action::MenuConfirm);

    Result result;
    for (int i = 0; i < kCards; ++i) {
        const ToolKind kind = kinds[i];
        const ToolConfig& cfg = equipment.Config().Tool(kind);
        const bool owned = equipment.Owns(kind);
        const bool affordable = items.wood >= cfg.recipeWood;
        const Rectangle card{panel.x + gap + static_cast<float>(i) * (cardW + gap), panel.y + ctx.S(136.0f), cardW, cardH};
        const bool hovered = CheckCollisionPointRec(ctx.mouse, card);
        if (hovered) focus_ = i;
        float& h = cardHover_[static_cast<std::size_t>(i)];
        h = Approach(h, focus_ == i ? 1.0f : 0.0f, ctx.dt * 8.0f);

        const Color border = owned ? theme::kGood : gfx::Mix(theme::kBorder, theme::kBorderHover, h);
        ui::DrawPanel(card, ctx.S(18.0f), ctx.S(2.0f + h), gfx::Mix(Color{30, 34, 40, 235}, Color{44, 46, 50, 245}, h),
                      border);

        // Tool art on a soft spotlight.
        const Vector2 art{card.x + cardW * 0.5f, card.y + ctx.S(112.0f)};
        DrawCircleV(art, ctx.S(80.0f), Color{255, 255, 255, 14});
        DrawCircleV(art, ctx.S(58.0f), Color{255, 255, 255, 14});
        if (assets_ != nullptr) {
            const Sprite& sprite = assets_->Get(tools_[static_cast<std::size_t>(ToolIndex(kind))]
                                                      [static_cast<std::size_t>(owned ? tier : 0)]);
            const float bob = std::sin(ctx.time * 2.0f + static_cast<float>(i)) * ctx.S(4.0f) * h;
            DrawSpriteCentered(sprite, {art.x, art.y + bob}, ctx.S(58.0f), -45.0f, WHITE);
        }

        const std::string name = owned ? equipment.ToolName(kind, level) : equipment.Tier(0).name + " " + cfg.name;
        ui::DrawTextCentered(*ctx.font, name, {art.x, card.y + ctx.S(214.0f)}, ctx.S(28.0f), theme::kText,
                             theme::kOutline, ctx.S(2.0f));
        ui::DrawTextCentered(*ctx.font, cfg.description, {art.x, card.y + ctx.S(250.0f)}, ctx.S(18.0f),
                             theme::kTextMuted, theme::kOutline, 0.0f);

        // Cost
        const std::string cost = std::to_string(cfg.recipeWood) + " Wood";
        const Vector2 cm = ui::MeasureText(*ctx.font, cost, ctx.S(22.0f));
        const float cx = art.x - (cm.x + ctx.S(30.0f)) * 0.5f;
        const float cy = card.y + ctx.S(290.0f);
        if (assets_ != nullptr) DrawSpriteCentered(assets_->Get(woodIcon_), {cx + ctx.S(10.0f), cy}, ctx.S(11.0f), 0.0f, WHITE);
        ui::DrawTextOutlined(*ctx.font, cost, {cx + ctx.S(30.0f), cy - cm.y * 0.5f}, ctx.S(22.0f),
                             owned || affordable ? theme::kText : theme::kBad, theme::kOutline, ctx.S(1.5f));

        const Rectangle button{card.x + ctx.S(40.0f), card.y + cardH - ctx.S(70.0f), cardW - ctx.S(80.0f), ctx.S(52.0f)};
        const char* label = owned ? "Crafted" : "Craft";
        const char* tip = owned ? "This tool upgrades automatically as you level up."
                                : (affordable ? nullptr : "Gather more Wood: punch trees and logs.");
        const bool clicked = ui::Button(ctx, button, label, anims_[static_cast<std::size_t>(i)], focus_ == i,
                                        !owned && affordable, tip, 24.0f);
        if (clicked || (confirm && focus_ == i && !owned && affordable)) {
            result.kind = Result::Kind::Craft;
            result.tool = kind;
        }
    }

    ui::DrawTextCentered(*ctx.font, "Crafted tools upgrade to Stone, Iron, Golden and Diamond as you level up.",
                         {W * 0.5f, panel.y + panel.height - ctx.S(84.0f)}, ctx.S(19.0f), theme::kTextMuted,
                         theme::kOutline, 0.0f);
    const float bw = ctx.S(240.0f);
    const Rectangle close{W * 0.5f - bw * 0.5f, panel.y + panel.height - ctx.S(66.0f), bw, ctx.S(50.0f)};
    if (CheckCollisionPointRec(ctx.mouse, close)) focus_ = kCards;
    if (ui::Button(ctx, close, "Close", anims_[3], focus_ == kCards, true, nullptr, 24.0f) ||
        (confirm && focus_ == kCards)) {
        result.kind = Result::Kind::Close;
    }
    return result;
}

}  // namespace elymon
