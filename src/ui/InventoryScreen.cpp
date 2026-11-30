#include "ui/InventoryScreen.h"

#include <cstdio>
#include <string>

#include "core/GameSession.h"
#include "core/InputManager.h"
#include "core/MathUtils.h"
#include "gfx/ProceduralArt.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"
#include "ui/ItemIcon.h"

namespace elymon {

using namespace elymon::math;
namespace theme = ui::theme;

namespace {
constexpr float kSlot = 66.0f;
constexpr float kGap = 8.0f;
constexpr int kCols = 8;
constexpr float kPanelW = 760.0f;
constexpr float kPanelH = 520.0f;
}  // namespace

Rectangle InventoryScreen::PanelRect(const ui::Context& ctx) {
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    const float w = ctx.S(kPanelW), h = ctx.S(kPanelH);
    // Above the HUD hotbar, centred.
    return {W * 0.5f - w * 0.5f, H * 0.5f - h * 0.5f - ctx.S(70.0f), w, h};
}

Rectangle InventoryScreen::SlotRect(const ui::Context& ctx, int slot) {
    const Rectangle p = PanelRect(ctx);
    const float s = ctx.S(kSlot), g = ctx.S(kGap);
    if (Inventory::IsHotbar(slot)) {  // hotbar row at the bottom of the panel, 9 slots
        const float rowW = 9.0f * s + 8.0f * g;
        return {p.x + p.width * 0.5f - rowW * 0.5f + static_cast<float>(slot) * (s + g), p.y + p.height - ctx.S(30.0f) - s, s, s};
    }
    const int i = slot - Inventory::kHotbar;
    const float gridW = kCols * s + (kCols - 1) * g;
    return {p.x + p.width * 0.5f - gridW * 0.5f + static_cast<float>(i % kCols) * (s + g),
            p.y + ctx.S(132.0f) + static_cast<float>(i / kCols) * (s + g), s, s};
}

bool InventoryScreen::Matches(ItemId id) const {
    if (filter_ == Filter::All || id == ItemId::None) return true;
    const ItemCategory c = GetItemInfo(id).category;
    switch (filter_) {
        case Filter::Gear: return c == ItemCategory::Tool || c == ItemCategory::Weapon;
        case Filter::Food: return c == ItemCategory::Consumable;
        case Filter::Materials: return c == ItemCategory::Resource || c == ItemCategory::Material || c == ItemCategory::Special;
        case Filter::All: return true;
    }
    return true;
}

InventoryScreen::Request InventoryScreen::Draw(ui::Context& ctx, const InputManager& input, const GameSession& session) {
    (void)input;
    Request request;
    const Inventory& inv = session.GetPlayer().Items();
    const int tier = session.CurrentTier();
    const Rectangle panel = PanelRect(ctx);
    const bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);

    // Tabs on top of the panel (Items / Statistics).
    const float tabW = ctx.S(170.0f), tabH = ctx.S(44.0f);
    const char* tabNames[2] = {"Items", "Statistics"};
    for (int t = 0; t < 2; ++t) {
        const Rectangle r{panel.x + ctx.S(24.0f) + static_cast<float>(t) * (tabW + ctx.S(8.0f)), panel.y - tabH + ctx.S(6.0f), tabW, tabH};
        const bool active = static_cast<int>(tab_) == t;
        ui::DrawPanel(r, ctx.S(12.0f), ctx.S(2.0f), active ? theme::kPanelSolid : theme::kPanel, active ? theme::kBorder : Color{90, 84, 70, 255});
        ui::DrawTextCentered(*ctx.font, tabNames[t], {r.x + r.width * 0.5f, r.y + r.height * 0.45f}, ctx.S(22.0f),
                             active ? theme::kGold : theme::kTextMuted, theme::kOutline, ctx.S(1.5f));
        if (CheckCollisionPointRec(ctx.mouse, r)) {
            ctx.wantsHandCursor = true;
            if (ctx.mousePressed) tab_ = static_cast<Tab>(t);
        }
    }
    if (tab_ == Tab::Statistics) {
        drag_ = -1;
        ui::DrawTextCentered(*ctx.font, "Tab / Esc: close", {panel.x + panel.width * 0.5f, panel.y + panel.height + ctx.S(14.0f)},
                             ctx.S(16.0f), theme::kTextMuted, theme::kOutline, ctx.S(1.5f));
        return request;  // the HUD draws the statistics tables
    }

    ui::DrawPanel(panel, ctx.S(22.0f), ctx.S(2.5f), Color{20, 24, 30, 238});
    ui::DrawTextOutlined(*ctx.titleFont, "Inventory", {panel.x + ctx.S(30.0f), panel.y + ctx.S(18.0f)}, ctx.S(40.0f), theme::kGold,
                         theme::kOutline, ctx.S(2.5f));
    // Gold balance (top right).
    {
        const std::string gold = std::to_string(inv.gold) + " Gold";
        const Vector2 m = ui::MeasureText(*ctx.font, gold, ctx.S(24.0f));
        const Vector2 at{panel.x + panel.width - ctx.S(30.0f) - m.x, panel.y + ctx.S(30.0f)};
        gfx::FillCircleOutlined({at.x - ctx.S(18.0f), at.y + m.y * 0.5f}, ctx.S(10.0f), ctx.S(2.0f), Color{240, 182, 40, 255},
                                Color{110, 70, 14, 255});
        ui::DrawTextOutlined(*ctx.font, gold, at, ctx.S(24.0f), theme::kGold, theme::kOutline, ctx.S(1.5f));
    }
    // Filter tabs + Sort.
    const char* filterNames[4] = {"All", "Gear", "Food", "Materials"};
    float fx = panel.x + ctx.S(30.0f);
    const float fy = panel.y + ctx.S(80.0f);
    for (int f = 0; f < 4; ++f) {
        const Vector2 m = ui::MeasureText(*ctx.font, filterNames[f], ctx.S(18.0f));
        const Rectangle r{fx, fy, m.x + ctx.S(28.0f), ctx.S(34.0f)};
        const bool active = static_cast<int>(filter_) == f;
        ui::DrawPanel(r, ctx.S(10.0f), ctx.S(1.5f), active ? Color{58, 52, 36, 245} : Color{30, 33, 40, 235},
                      active ? theme::kBorder : Color{74, 78, 90, 255});
        ui::DrawTextCentered(*ctx.font, filterNames[f], {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, ctx.S(18.0f),
                             active ? theme::kGold : theme::kText, theme::kOutline, ctx.S(1.2f));
        if (CheckCollisionPointRec(ctx.mouse, r)) {
            ctx.wantsHandCursor = true;
            if (ctx.mousePressed) filter_ = static_cast<Filter>(f);
        }
        fx += r.width + ctx.S(8.0f);
    }
    const Rectangle sortBtn{panel.x + panel.width - ctx.S(30.0f) - ctx.S(120.0f), fy, ctx.S(120.0f), ctx.S(34.0f)};
    if (ui::Button(ctx, sortBtn, "Sort", anims_[0], false, true, "Tidy the backpack: merge stacks and group by kind.", 18.0f)) {
        request.kind = Request::Kind::Sort;
    }
    ui::DrawTextOutlined(*ctx.font, "Hotbar (keys 1-9)", {SlotRect(ctx, 0).x, SlotRect(ctx, 0).y - ctx.S(26.0f)}, ctx.S(17.0f),
                         theme::kTextMuted, theme::kOutline, ctx.S(1.2f));

    // Slots.
    int hovered = -1;
    for (int i = 0; i < Inventory::kSlots; ++i) {
        const Rectangle r = SlotRect(ctx, i);
        const ItemStack& st = inv.Slot(i);
        const bool over = CheckCollisionPointRec(ctx.mouse, r);
        if (over) hovered = i;
        const bool selected = Inventory::IsHotbar(i) && session.SelectedSlot() == i;
        const bool match = st.Empty() || Matches(st.id);
        DrawRectangleRounded(r, ui::Roundness(r, ctx.S(12.0f)), 10,
                             over ? Color{48, 52, 62, 245} : (Inventory::IsHotbar(i) ? Color{36, 34, 30, 240} : Color{30, 33, 40, 235}));
        ui::DrawRoundedBorder(r, ctx.S(12.0f), ctx.S(selected ? 3.0f : 1.6f),
                              selected ? theme::kGold : (over ? Color{150, 150, 160, 255} : Color{74, 78, 90, 255}));
        if (st.Empty() || i == drag_ || assets_ == nullptr) continue;
        DrawItemIcon(*assets_, st.id, tier, {r.x + r.width * 0.5f, r.y + r.height * 0.5f + ctx.S(2.0f)}, r.width,
                     match ? WHITE : Color{80, 80, 80, 160});
        if (st.count > 1) {
            const std::string n = std::to_string(st.count);
            const Vector2 m = ui::MeasureText(*ctx.font, n, ctx.S(17.0f));
            ui::DrawTextOutlined(*ctx.font, n, {r.x + r.width - m.x - ctx.S(6.0f), r.y + r.height - m.y - ctx.S(3.0f)}, ctx.S(17.0f),
                                 match ? theme::kText : theme::kTextDisabled, theme::kOutline, ctx.S(1.8f));
        }
    }
    for (int i = 0; i < Inventory::kHotbar; ++i) {
        const Rectangle r = SlotRect(ctx, i);
        ui::DrawTextOutlined(*ctx.font, std::to_string(i + 1), {r.x + ctx.S(6.0f), r.y + ctx.S(3.0f)}, ctx.S(15.0f), theme::kTextMuted,
                             theme::kOutline, ctx.S(1.2f));
    }

    // Mouse: drag & drop, Shift-click, right-click split.
    if (hovered >= 0 && !inv.Slot(hovered).Empty()) {
        ctx.wantsHandCursor = true;
        if (ctx.mousePressed && shift) {
            request = {Request::Kind::QuickMove, hovered, -1};
        } else if (ctx.mousePressed) {
            drag_ = hovered;
        } else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && inv.Slot(hovered).count > 1) {
            request = {Request::Kind::Split, hovered, -1};
        }
        if (drag_ < 0) {
            const ItemStack& st = inv.Slot(hovered);
            const ItemInfo& info = GetItemInfo(st.id);
            char text[320];
            std::snprintf(text, sizeof(text), "%s x%d  (%s) - %s", info.name.c_str(), st.count, ItemCategoryName(info.category),
                          info.description.c_str());
            ctx.tooltip = text;
        }
    }
    if (drag_ >= 0) {
        const ItemStack& st = inv.Slot(drag_);
        if (st.Empty()) {
            drag_ = -1;
        } else {
            if (assets_ != nullptr) DrawItemIcon(*assets_, st.id, tier, ctx.mouse, ctx.S(kSlot) * 1.1f, WHITE);
            if (!ctx.mouseDown) {
                if (hovered >= 0 && hovered != drag_) request = {Request::Kind::Move, drag_, hovered};
                drag_ = -1;
            }
        }
    }
    ui::DrawTextCentered(*ctx.font, "Drag to move   Shift+click: hotbar <-> backpack   Right click: split   Tab / Esc: close",
                         {panel.x + panel.width * 0.5f, panel.y + panel.height + ctx.S(14.0f)}, ctx.S(16.0f), theme::kTextMuted,
                         theme::kOutline, ctx.S(1.5f));
    return request;
}

}  // namespace elymon
