#include "ui/HUD.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "entities/Player.h"
#include "gfx/Palette.h"
#include "gfx/PetArt.h"
#include "gfx/ProceduralArt.h"
#include "systems/CombatSystem.h"
#include "gfx/Shapes.h"
#include "render/PetPortrait.h"
#include "render/SpriteDraw.h"
#include "gfx/SkillIcons.h"
#include "ui/ItemIcon.h"
#include "ui/SkillSlot.h"

namespace elymon {

using namespace elymon::math;
namespace theme = ui::theme;

namespace {
constexpr float kSlotSize = 70.0f;
constexpr float kSlotGap = 10.0f;
constexpr float kPanelPad = 12.0f;
constexpr float kLabelH = 28.0f;
constexpr float kBottomMargin = 14.0f;
constexpr float kSkillSize = 72.0f;
constexpr float kPassiveSize = 58.0f;
constexpr float kSkillGap = 16.0f;
constexpr float kSkillFooter = 26.0f;
constexpr float kSkillPanelPad = 16.0f;
constexpr float kPetPanelY = 140.0f;
constexpr float kPetPanelH = 136.0f;
constexpr Color kSlotFill{30, 33, 40, 235};
constexpr Color kSlotFillSelected{58, 52, 36, 245};
constexpr Color kGoldBorder{255, 200, 70, 255};

std::string FormatValue(const std::string& key, float v, const char* suffix) {
    float shown = v;
    if (key == "attackScaling" || key == "healScaling") shown = v * 100.0f;
    char buf[48];
    if (std::fabs(shown - std::round(shown)) < 0.01f) {
        std::snprintf(buf, sizeof(buf), "%d%s", static_cast<int>(std::lround(shown)), suffix);
    } else {
        std::snprintf(buf, sizeof(buf), "%.2g%s", shown, suffix);
        if (std::fabs(shown) >= 1.0f) std::snprintf(buf, sizeof(buf), "%.1f%s", shown, suffix);
    }
    return buf;
}

// Greedy word wrap for tooltips.
std::vector<std::string> Wrap(const Font& font, const std::string& text, float size, float width) {
    std::vector<std::string> lines;
    std::string line;
    std::string word;
    auto flushWord = [&]() {
        if (word.empty()) return;
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && ui::MeasureText(font, candidate, size).x > width) {
            lines.push_back(line);
            line = word;
        } else {
            line = candidate;
        }
        word.clear();
    };
    for (char c : text) {
        if (c == ' ') {
            flushWord();
        } else {
            word.push_back(c);
        }
    }
    flushWord();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

int SkillIndexToSlot(int index) { return index - 1; }  // 1..4 -> Q..R

const char* PetStateLabel(PetState state, bool hold) {
    switch (state) {
        case PetState::Idle: return hold ? "Holding position" : "Idle";
        case PetState::Follow: return "Following";
        case PetState::MoveToPosition: return "Moving";
        case PetState::AttackTarget: return "Attacking";
        case PetState::Casting: return "Casting";
        case PetState::Return: return "Returning";
        case PetState::KnockedOut: return "Knocked Out";
    }
    return "";
}
}  // namespace

void HUD::Init(const AssetManager& assets) {
    assets_ = &assets;
    portrait_ = assets.Find(sprites::kPlayerBody);
    hand_ = assets.Find(sprites::kPlayerHandRight);
    icons_ = {assets.Find(sprites::kIconWood), assets.Find(sprites::kIconStone), assets.Find(sprites::kIconGold),
              assets.Find(sprites::kIconShard), assets.Find(sprites::kIconCore)};
    for (int t = 0; t < 3; ++t) {
        for (int tier = 0; tier < kTierCount; ++tier) {
            tools_[static_cast<std::size_t>(t)][static_cast<std::size_t>(tier)] =
                assets.Find(sprites::ToolSpriteId(static_cast<ToolKind>(t), tier));
        }
    }
    fist_ = assets.Find(sprites::kFist);
    apple_ = assets.Find(sprites::kApple);
    feeder_ = assets.Find(sprites::kFeeder);
}

SpriteHandle HUD::Lookup(const std::string& id) {
    auto it = cache_.find(id);
    if (it != cache_.end()) return it->second;
    const SpriteHandle h = assets_ != nullptr ? assets_->Find(id) : kInvalidSprite;
    cache_.emplace(id, h);
    return h;
}

Rectangle HUD::HotbarPanelRect(const ui::Context& ctx) {
    const float w = ctx.S(kSlotSize * kHotbarSlots + kSlotGap * (kHotbarSlots - 1) + kPanelPad * 2.0f);
    const float h = ctx.S(kPanelPad + kSlotSize + kLabelH + 4.0f);
    return {static_cast<float>(ctx.screenWidth) * 0.5f - w * 0.5f,
            static_cast<float>(ctx.screenHeight) - ctx.S(kBottomMargin) - h, w, h};
}

Rectangle HUD::HotbarSlotRect(const ui::Context& ctx, int slot) {
    const Rectangle panel = HotbarPanelRect(ctx);
    const float size = ctx.S(kSlotSize);
    return {panel.x + ctx.S(kPanelPad) + static_cast<float>(slot) * (size + ctx.S(kSlotGap)), panel.y + ctx.S(kPanelPad),
            size, size};
}

int HUD::HotbarSlotAt(const ui::Context& ctx, Vector2 point) {
    for (int i = 0; i < kHotbarSlots; ++i) {
        Rectangle r = HotbarSlotRect(ctx, i);
        r.height += ctx.S(kLabelH);  // the label belongs to the slot
        if (CheckCollisionPointRec(point, r)) return i;
    }
    return -1;
}

Rectangle HUD::SkillPanelRect(const ui::Context& ctx) {
    const float w = ctx.S(kPassiveSize + 4.0f * kSkillSize + 4.0f * kSkillGap + kSkillPanelPad * 2.0f);
    const float h = ctx.S(kSkillPanelPad + kSkillSize + kSkillFooter + 4.0f);
    return {static_cast<float>(ctx.screenWidth) - ctx.S(18.0f) - w,
            static_cast<float>(ctx.screenHeight) - ctx.S(kBottomMargin) - h, w, h};
}

Rectangle HUD::SkillSlotRect(const ui::Context& ctx, int index) {
    const Rectangle panel = SkillPanelRect(ctx);
    const float x0 = panel.x + ctx.S(kSkillPanelPad);
    const float y0 = panel.y + ctx.S(kSkillPanelPad);
    if (index <= 0) {
        const float d = ctx.S(kSkillSize - kPassiveSize) * 0.5f;
        return {x0, y0 + d, ctx.S(kPassiveSize), ctx.S(kPassiveSize)};
    }
    const float x = x0 + ctx.S(kPassiveSize + kSkillGap) + static_cast<float>(index - 1) * ctx.S(kSkillSize + kSkillGap);
    return {x, y0, ctx.S(kSkillSize), ctx.S(kSkillSize)};
}

Rectangle HUD::SkillPlusRect(const ui::Context& ctx, SkillSlot slot) {
    const Rectangle r = SkillSlotRect(ctx, static_cast<int>(slot) + 1);
    const float s = ctx.S(26.0f);
    return {r.x + r.width - s * 0.62f, r.y - s * 0.38f, s, s};
}

int HUD::SkillPlusAt(const ui::Context& ctx, Vector2 point, const GameSession& session) {
    if (!session.HasPet()) return -1;
    for (int i = 0; i < kSkillSlotCount; ++i) {
        const SkillSlot slot = static_cast<SkillSlot>(i);
        if (session.ActivePet().CanUpgrade(slot) != UpgradeBlock::None) continue;
        if (CheckCollisionPointRec(point, SkillPlusRect(ctx, slot))) return i;
    }
    return -1;
}

bool HUD::IsOverHud(const ui::Context& ctx, Vector2 point, bool hasPet) {
    if (CheckCollisionPointRec(point, HotbarPanelRect(ctx))) return true;
    if (hasPet) {
        Rectangle skills = SkillPanelRect(ctx);
        skills.y -= ctx.S(16.0f);  // + buttons stick out above the panel
        skills.height += ctx.S(16.0f);
        if (CheckCollisionPointRec(point, skills)) return true;
        if (CheckCollisionPointRec(point, {ctx.S(18.0f), ctx.S(kPetPanelY), ctx.S(400.0f), ctx.S(kPetPanelH)})) return true;
    }
    return CheckCollisionPointRec(point, {ctx.S(18.0f), ctx.S(18.0f), ctx.S(400.0f), ctx.S(112.0f)});
}

void HUD::Draw(ui::Context& ctx, const GameSession& session, const HudInfo& info) {
    hoveredSkill_ = -1;
    DrawPlayerPanel(ctx, session);
    if (session.HasPet()) DrawPetPanel(ctx, session);
    DrawResources(ctx, session, info);
    DrawExperienceBar(ctx, session);
    DrawHotbar(ctx, session);
    if (session.HasPet()) DrawSkillBar(ctx, session);
    float notifyTop = ctx.S(18.0f);
    if (info.hintAlpha > 0.01f) {
        DrawControlsHint(ctx, info.hintAlpha);
        notifyTop += ctx.S(56.0f) * std::min(1.0f, info.hintAlpha);
    }
    DrawNotifications(ctx, session, notifyTop);
    if (info.debug) DrawDebug(ctx, session, info);
    if (info.showStats) DrawStats(ctx, session);
    if (hoveredSkill_ >= 0 && !info.showStats) DrawSkillTooltip(ctx, session, hoveredSkill_);
}

void HUD::DrawToolIcon(ToolKind kind, int tier, Vector2 center, float size, Color tint) const {
    if (assets_ == nullptr) return;
    if (kind == ToolKind::Hands) {
        const Sprite& hand = assets_->Get(hand_);
        DrawSpriteCentered(hand, {center.x - size * 0.16f, center.y + size * 0.06f}, size * 0.2f, 0.0f, tint);
        DrawSpriteCentered(hand, {center.x + size * 0.18f, center.y - size * 0.08f}, size * 0.2f, 0.0f, tint);
        return;
    }
    const Sprite& sprite = assets_->Get(tools_[static_cast<std::size_t>(ToolIndex(kind))]
                                              [static_cast<std::size_t>(std::clamp(tier, 0, kTierCount - 1))]);
    DrawSpriteCentered(sprite, center, size * 0.36f, -45.0f, tint);
}

void HUD::DrawPlayerPanel(ui::Context& ctx, const GameSession& session) {
    const Player& player = session.GetPlayer();
    const Rectangle panel{ctx.S(18.0f), ctx.S(18.0f), ctx.S(400.0f), ctx.S(112.0f)};
    ui::DrawPanel(panel, ctx.S(18.0f), ctx.S(2.0f));

    // Portrait
    const Vector2 pc{panel.x + ctx.S(58.0f), panel.y + panel.height * 0.5f};
    const float pr = ctx.S(40.0f);
    DrawCircleV(pc, pr + ctx.S(4.0f), theme::kOutline);
    DrawCircleV(pc, pr + ctx.S(2.0f), theme::kBorder);
    DrawCircleV(pc, pr, Color{58, 98, 44, 255});
    DrawCircleV({pc.x - pr * 0.2f, pc.y - pr * 0.25f}, pr * 0.7f, Color{70, 116, 52, 255});
    if (assets_ != nullptr) DrawSprite(assets_->Get(portrait_), pc, pr * 0.72f, -60.0f, WHITE);

    // Level badge
    const Vector2 badge{pc.x + pr * 0.78f, pc.y + pr * 0.72f};
    const float br = ctx.S(17.0f);
    gfx::FillCircleOutlined(badge, br, ctx.S(3.0f), theme::kGold, theme::kOutline);
    ui::DrawTextCentered(*ctx.font, std::to_string(player.Level()), badge, ctx.S(player.Level() >= 10 ? 17.0f : 20.0f),
                         theme::kOutline, Color{0, 0, 0, 0}, 0.0f);

    // Name + level text
    const float textX = panel.x + ctx.S(118.0f);
    ui::DrawTextOutlined(*ctx.font, player.Name(), {textX, panel.y + ctx.S(14.0f)}, ctx.S(28.0f), theme::kText,
                         theme::kOutline, ctx.S(2.0f));
    const Vector2 nm = ui::MeasureText(*ctx.font, player.Name(), ctx.S(28.0f));
    ui::DrawTextOutlined(*ctx.font, "Lv " + std::to_string(player.Level()),
                         {textX + nm.x + ctx.S(12.0f), panel.y + ctx.S(20.0f)}, ctx.S(20.0f), theme::kGold,
                         theme::kOutline, ctx.S(1.5f));

    // HP bar
    const Rectangle hp{textX, panel.y + ctx.S(60.0f), panel.x + panel.width - textX - ctx.S(20.0f), ctx.S(28.0f)};
    char hpText[48];
    std::snprintf(hpText, sizeof(hpText), "%d / %d", static_cast<int>(player.Hp() + 0.5f),
                  static_cast<int>(player.MaxHp() + 0.5f));
    const float ratio = player.MaxHp() > 0.0f ? player.Hp() / player.MaxHp() : 0.0f;
    ui::DrawBar(ctx, hp, ratio, theme::kHpFill, theme::kHpBack, hpText + (player.Status().ShieldAmount() > 0 ? " +" + std::to_string(static_cast<int>(std::ceil(player.Status().ShieldAmount()))) + " Shield" : std::string{}), 16.0f, player.Status().ShieldAmount() / std::max(1.0f, player.MaxHp()));
}

void HUD::DrawResources(ui::Context& ctx, const GameSession& session, const HudInfo& info) {
    const Inventory& items = session.GetPlayer().Items();
    const float W = static_cast<float>(ctx.screenWidth);
    const int values[5] = {items.Count(ItemId::Wood), items.Count(ItemId::Stone), items.gold, items.Count(ItemId::ElementalShard),
                           items.Count(ItemId::BossCore)};
    const char* names[5] = {"Wood", "Stone", "Gold", "Elemental Shards", "Boss Cores"};

    const float rowH = ctx.S(38.0f);
    const float pad = ctx.S(10.0f);
    const Rectangle panel{W - ctx.S(18.0f) - ctx.S(190.0f), ctx.S(18.0f), ctx.S(190.0f), rowH * 5.0f + pad * 2.0f};
    ui::DrawPanel(panel, ctx.S(16.0f), ctx.S(2.0f));
    for (int i = 0; i < 5; ++i) {
        const float y = panel.y + pad + rowH * static_cast<float>(i);
        const Vector2 icon{panel.x + ctx.S(30.0f), y + rowH * 0.5f};
        if (assets_ != nullptr) DrawSpriteCentered(assets_->Get(icons_[static_cast<std::size_t>(i)]), icon, ctx.S(14.0f), 0.0f, WHITE);
        const std::string value = std::to_string(values[i]);
        const Vector2 m = ui::MeasureText(*ctx.font, value, ctx.S(24.0f));
        ui::DrawTextOutlined(*ctx.font, value, {panel.x + panel.width - ctx.S(18.0f) - m.x, y + (rowH - m.y) * 0.5f},
                             ctx.S(24.0f), theme::kText, theme::kOutline, ctx.S(2.0f));
        if (CheckCollisionPointRec(ctx.mouse, {panel.x, y, panel.width, rowH})) ctx.tooltip = names[i];
    }

    float y = panel.y + panel.height + ctx.S(10.0f);
    if (info.showFps) {
        char text[32];
        std::snprintf(text, sizeof(text), "FPS %d", info.fps);
        const Color c = info.fps >= 58 ? theme::kGood : (info.fps >= 30 ? theme::kWarn : theme::kBad);
        const Vector2 m = ui::MeasureText(*ctx.font, text, ctx.S(20.0f));
        const Rectangle r{W - ctx.S(18.0f) - m.x - ctx.S(28.0f), y, m.x + ctx.S(28.0f), ctx.S(36.0f)};
        ui::DrawPanel(r, ctx.S(10.0f), ctx.S(1.5f));
        ui::DrawTextCentered(*ctx.font, text, {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, ctx.S(20.0f), c,
                             theme::kOutline, ctx.S(1.5f));
        y += r.height + ctx.S(8.0f);
    }

    const std::string region = BiomeDisplayName(info.biome);
    const Vector2 m = ui::MeasureText(*ctx.font, region, ctx.S(20.0f));
    const Rectangle r{W - ctx.S(18.0f) - m.x - ctx.S(56.0f), y, m.x + ctx.S(56.0f), ctx.S(36.0f)};
    ui::DrawPanel(r, ctx.S(10.0f), ctx.S(1.5f));
    const Vector2 ic{r.x + ctx.S(21.0f), r.y + r.height * 0.5f};
    // Region colour (Phase 4A-2): one tone per biome.
    static const Color kBiomeTone[6] = {{110, 186, 72, 255}, {170, 220, 250, 255}, {150, 104, 220, 255},
                                        {236, 190, 104, 255}, {64, 200, 214, 255}, {255, 122, 48, 255}};
    const Color tone = kBiomeTone[std::min<int>(static_cast<int>(info.biome), 5)];
    gfx::FillCircleOutlined(ic, ctx.S(9.0f), ctx.S(2.5f), tone, theme::kOutline);
    DrawCircleV({ic.x - ctx.S(2.5f), ic.y - ctx.S(2.5f)}, ctx.S(3.5f), gfx::LightTone(tone, 0.6f));
    ui::DrawTextOutlined(*ctx.font, region, {r.x + ctx.S(38.0f), r.y + (r.height - m.y) * 0.5f}, ctx.S(20.0f),
                         theme::kText, theme::kOutline, ctx.S(1.5f));

    // Phase 4A: Dynamic Biome Rotation countdown (never says which biome comes next).
    if (!info.rotationEnabled) return;
    const GameSession::ShiftPhase phase = session.RotationPhase();
    std::string text;
    if (phase == GameSession::ShiftPhase::Shifting) {
        text = "The world is shifting...";
    } else {
        const int s = std::max(0, static_cast<int>(std::ceil(session.SecondsToShift())));
        char buf[48];
        std::snprintf(buf, sizeof(buf), "Next Biome Shift  %02d:%02d", s / 60, s % 60);
        text = buf;
    }
    const bool warn = phase == GameSession::ShiftPhase::Warning;
    const float pulse = warn ? 0.5f + 0.5f * std::sin(ctx.time * 6.0f) : 0.0f;
    const Vector2 tm = ui::MeasureText(*ctx.font, text, ctx.S(18.0f));
    const Rectangle t{W - ctx.S(18.0f) - tm.x - ctx.S(52.0f), r.y + r.height + ctx.S(8.0f), tm.x + ctx.S(52.0f), ctx.S(34.0f)};
    const Color border = warn ? gfx::Mix(theme::kBorder, Color{255, 120, 60, 255}, pulse) : theme::kBorder;
    ui::DrawPanel(t, ctx.S(10.0f), ctx.S(warn ? 2.5f : 1.5f), theme::kPanel, border);
    // Hourglass-like swirl icon: two arcs turning faster while the world shifts.
    const Vector2 c{t.x + ctx.S(20.0f), t.y + t.height * 0.5f};
    const float spin = ctx.time * (phase == GameSession::ShiftPhase::Shifting ? 360.0f : warn ? 180.0f : 40.0f);
    DrawRing(c, ctx.S(6.0f), ctx.S(9.0f), spin, spin + 150.0f, 16, warn ? Color{255, 170, 90, 255} : Color{170, 230, 255, 255});
    DrawRing(c, ctx.S(6.0f), ctx.S(9.0f), spin + 180.0f, spin + 330.0f, 16, theme::kGold);
    if (phase == GameSession::ShiftPhase::Shifting) {
        const Rectangle bar{t.x + ctx.S(36.0f), t.y + t.height - ctx.S(7.0f), (t.width - ctx.S(46.0f)) * session.ShiftProgress(), ctx.S(3.0f)};
        DrawRectangleRec(bar, Color{170, 230, 255, 220});
    }
    ui::DrawTextOutlined(*ctx.font, text, {t.x + ctx.S(36.0f), t.y + (t.height - tm.y) * 0.5f - ctx.S(1.0f)}, ctx.S(18.0f),
                         warn ? gfx::Mix(theme::kText, Color{255, 190, 120, 255}, pulse) : theme::kText, theme::kOutline, ctx.S(1.5f));
}

void HUD::DrawExperienceBar(ui::Context& ctx, const GameSession& session) {
    const Player& player = session.GetPlayer();
    const float W = static_cast<float>(ctx.screenWidth);
    const Rectangle firstSlot = HotbarSlotRect(ctx, 0);
    const float bw = ctx.S(560.0f);
    const Rectangle bar{W * 0.5f - bw * 0.5f, firstSlot.y - ctx.S(34.0f), bw, ctx.S(18.0f)};

    ui::DrawTextCentered(*ctx.font, "Level " + std::to_string(player.Level()), {W * 0.5f, bar.y - ctx.S(22.0f)},
                         ctx.S(28.0f), theme::kText, theme::kOutline, ctx.S(2.5f));
    if (player.IsMaxLevel()) {
        ui::DrawBar(ctx, bar, 1.0f, theme::kGold, theme::kBarBack, "MAX LEVEL", 15.0f);
        return;
    }
    const int need = player.ExperienceToNextLevel();
    const float ratio = need > 0 ? static_cast<float>(player.Experience()) / static_cast<float>(need) : 0.0f;
    const std::string label = std::to_string(player.Experience()) + " / " + std::to_string(need) + " EXP";
    ui::DrawBar(ctx, bar, ratio, theme::kExpFill, theme::kBarBack, label, 15.0f);
}

void HUD::DrawItemIcon(HeldItem item, int tier, Vector2 center, float size, Color tint) const {
    if (assets_ == nullptr) return;
    switch (item) {
        case HeldItem::Hands: DrawSpriteCentered(assets_->Get(fist_), center, size * 0.3f, 0.0f, tint); break;
        case HeldItem::Apple: DrawSpriteCentered(assets_->Get(apple_), center, size * 0.3f, 0.0f, tint); break;
        case HeldItem::Feeder: DrawSpriteCentered(assets_->Get(feeder_), center, size * 0.27f, -40.0f, tint); break;
        default: DrawToolIcon(ToolOf(item), tier, center, size, tint); break;
    }
}

void HUD::DrawHotbar(ui::Context& ctx, const GameSession& session) {
    // Phase 4C-1: nine slots = inventory slots 0-8 (keys 1-9). Empty slot = bare hands. The home slots of
    // tools not crafted yet show a locked hint (Q7); the Apple slot keeps its counter even when empty.
    const EquipmentSystem& equipment = session.Equipment();
    const Player& player = session.GetPlayer();
    const Inventory& inv = player.Items();
    const int level = player.Level();
    const int tier = session.CurrentTier();
    const ItemsConfig& items = session.Items();

    const Rectangle panel = HotbarPanelRect(ctx);
    DrawRectangleRounded({panel.x, panel.y + ctx.S(6.0f), panel.width, panel.height}, ui::Roundness(panel, ctx.S(20.0f)),
                         12, Color{0, 0, 0, 80});
    ui::DrawPanel(panel, ctx.S(20.0f), ctx.S(2.0f), Color{14, 16, 22, 225}, Color{70, 74, 86, 255});

    for (int i = 0; i < kHotbarSlots; ++i) {
        const ItemStack& stack = inv.Slot(i);
        ItemId shown = stack.Empty() ? ItemId::None : stack.id;
        bool locked = false;
        if (stack.Empty()) {
            for (ToolKind kind : {ToolKind::Sword, ToolKind::Axe, ToolKind::Pickaxe}) {
                if (GetItemInfo(ToolItem(kind)).homeSlot == i && !equipment.Owns(kind)) {
                    shown = ToolItem(kind);
                    locked = true;
                }
            }
            if (i == GetItemInfo(ItemId::Apple).homeSlot) shown = ItemId::Apple;  // empty Apple slot: count 0
        }
        const bool selected = session.SelectedSlot() == i;
        float& anim = slotAnim_[static_cast<std::size_t>(i)];
        anim = Approach(anim, selected ? 1.0f : 0.0f, ctx.dt * 9.0f);

        Rectangle r = HotbarSlotRect(ctx, i);
        r.y -= ctx.S(4.0f) * anim;
        const bool hovered = CheckCollisionPointRec(ctx.mouse, r);
        const float radius = ctx.S(14.0f);

        const Color fill = gfx::Mix(locked ? Color{18, 20, 24, 220} : kSlotFill, kSlotFillSelected, anim);
        DrawRectangleRounded(r, ui::Roundness(r, radius), 12, fill);
        DrawRectangleRounded({r.x + ctx.S(3.0f), r.y + ctx.S(3.0f), r.width - ctx.S(6.0f), r.height * 0.42f},
                             ui::Roundness(r, radius), 12, Color{255, 255, 255, static_cast<unsigned char>(hovered ? 18 : 9)});
        if (anim > 0.01f) {
            ui::DrawRoundedBorder({r.x - ctx.S(3.0f), r.y - ctx.S(3.0f), r.width + ctx.S(6.0f), r.height + ctx.S(6.0f)},
                                  radius + ctx.S(3.0f), ctx.S(3.0f), gfx::WithAlpha(kGoldBorder, 0.35f * anim));
        }
        const Color border = selected ? kGoldBorder : (hovered ? Color{140, 144, 156, 255} : Color{74, 78, 90, 255});
        ui::DrawRoundedBorder(r, radius, ctx.S(selected ? 3.5f : 2.0f), border);

        const Vector2 center{r.x + r.width * 0.5f, r.y + r.height * 0.5f + ctx.S(3.0f)};
        const bool dim = locked || (shown == ItemId::Apple && stack.Empty());
        if (shown != ItemId::None && assets_ != nullptr) {
            elymon::DrawItemIcon(*assets_, shown, locked ? 0 : tier, center, r.width, dim ? Color{90, 90, 90, 200} : WHITE);
        } else if (selected) {
            DrawItemIcon(HeldItem::Hands, tier, center, r.width, Color{200, 200, 200, 160});  // empty slot in hand = fists
        }

        // Cooldown sweeps: Apple / Meat (eating) and Feeder.
        float cd = 0.0f, cdTotal = 1.0f;
        if (shown == ItemId::Apple || shown == ItemId::Meat) {
            cd = session.AppleCooldown();
            cdTotal = items.appleCooldown;
        } else if (shown == ItemId::AppleCrossbow) {
            cd = session.FeederCooldown();
            cdTotal = items.feederCooldown;
        } else if (shown == ItemId::Bow) {
            cd = session.BowCooldown();
            cdTotal = items.bowCooldown;
        }
        if (cd > 0.0f && cdTotal > 0.0f) {
            const float k = Clamp(cd / cdTotal, 0.0f, 1.0f);
            DrawRectangleRounded({r.x, r.y + r.height * (1.0f - k), r.width, r.height * k}, ui::Roundness(r, radius), 12,
                                 Color{0, 0, 0, 120});
        }
        if (shown == ItemId::Bow && session.BowDraw() > 0.0f) {  // draw strength
            DrawRectangleRec({r.x + ctx.S(8.0f), r.y + r.height - ctx.S(9.0f), (r.width - ctx.S(16.0f)) * session.BowDraw(), ctx.S(4.0f)},
                             session.BowDraw() >= 1.0f ? theme::kGold : Color{255, 240, 200, 220});
        }
        if (locked) {
            const Vector2 lc{r.x + r.width - ctx.S(16.0f), r.y + r.height - ctx.S(16.0f)};
            DrawRing({lc.x, lc.y - ctx.S(5.0f)}, ctx.S(3.5f), ctx.S(6.0f), 180.0f, 360.0f, 12, theme::kTextMuted);
            DrawRectangleRounded({lc.x - ctx.S(7.0f), lc.y - ctx.S(5.0f), ctx.S(14.0f), ctx.S(11.0f)}, 0.3f, 6, theme::kTextMuted);
        }

        ui::DrawTextOutlined(*ctx.font, std::to_string(i + 1), {r.x + ctx.S(8.0f), r.y + ctx.S(4.0f)}, ctx.S(19.0f),
                             selected ? theme::kGold : theme::kText, theme::kOutline, ctx.S(2.0f));
        // Counts: stacks of more than one, Apples always (0 in red), Arrows always.
        const int count = stack.Empty() ? 0 : stack.count;
        if (count > 1 || shown == ItemId::Apple || (shown == ItemId::Arrow)) {
            const std::string text = std::to_string(count);
            const Vector2 m = ui::MeasureText(*ctx.font, text, ctx.S(19.0f));
            ui::DrawTextOutlined(*ctx.font, text, {r.x + r.width - m.x - ctx.S(7.0f), r.y + r.height - m.y - ctx.S(4.0f)},
                                 ctx.S(19.0f), count > 0 ? theme::kText : theme::kBad, theme::kOutline, ctx.S(2.0f));
        }
        if (shown == ItemId::Bow) {  // arrows left, small, top-right
            const std::string text = std::to_string(inv.Count(ItemId::Arrow));
            const Vector2 m = ui::MeasureText(*ctx.font, text, ctx.S(15.0f));
            ui::DrawTextOutlined(*ctx.font, text, {r.x + r.width - m.x - ctx.S(6.0f), r.y + ctx.S(5.0f)}, ctx.S(15.0f),
                                 inv.Has(ItemId::Arrow) ? Color{236, 214, 176, 255} : theme::kBad, theme::kOutline, ctx.S(1.5f));
        }
        const char* label = shown != ItemId::None ? ItemShortName(shown) : (selected ? "Hands" : "");
        const Vector2 lp{r.x + r.width * 0.5f, HotbarSlotRect(ctx, i).y + r.width + ctx.S(kLabelH * 0.5f + 1.0f)};
        ui::DrawTextCentered(*ctx.font, label, lp, ctx.S(16.0f), selected ? theme::kGold : theme::kTextMuted, theme::kOutline,
                             ctx.S(1.5f));

        if (!hovered) continue;
        ctx.wantsHandCursor = !locked;
        char text[220];
        if (locked) {
            const ToolConfig& cfg = equipment.Config().Tool(ToolOf(HeldOf(shown)));
            ctx.tooltip = cfg.name + " - craft it with " + std::to_string(cfg.recipeWood) + " Wood (C)";
        } else if (shown == ItemId::Apple) {
            std::snprintf(text, sizeof(text), "Apple x%d - LMB: eat to heal %d HP (%.0fs cooldown)", inv.Count(ItemId::Apple),
                          items.appleHeal, items.appleCooldown);
            ctx.tooltip = text;
        } else if (shown == ItemId::AppleCrossbow) {
            std::snprintf(text, sizeof(text), "Apple Crossbow - LMB: shoot an Apple at your pet (+%d HP, +%d Pet EXP)",
                          items.feedHeal, items.feedExp);
            ctx.tooltip = text;
        } else if (shown == ItemId::Meat) {
            std::snprintf(text, sizeof(text), "Meat x%d - LMB: eat to heal %d HP", count, items.meatHeal);
            ctx.tooltip = text;
        } else if (shown == ItemId::Bow) {
            std::snprintf(text, sizeof(text), "Bow - hold LMB to draw, release to shoot (%d-%d damage). Arrows: %d",
                          static_cast<int>(items.bowMinDamage + player.AttackBonus()), static_cast<int>(items.bowMaxDamage + player.AttackBonus()),
                          inv.Count(ItemId::Arrow));
            ctx.tooltip = text;
        } else if (shown == ItemId::Sword || shown == ItemId::Axe || shown == ItemId::Pickaxe) {
            const ToolKind kind = ToolOf(HeldOf(shown));
            const ToolStats stats = equipment.Stats(kind, level);
            if (kind == ToolKind::Sword) {
                std::snprintf(text, sizeof(text), "%s - %d damage", equipment.ToolName(kind, level).c_str(), static_cast<int>(stats.damage));
            } else if (kind == ToolKind::Pickaxe) {
                std::snprintf(text, sizeof(text), "%s - +%d Stone per hit", equipment.ToolName(kind, level).c_str(),
                              static_cast<int>(stats.stoneGathering));
            } else {
                std::snprintf(text, sizeof(text), "%s - +%d Wood per hit", equipment.ToolName(kind, level).c_str(),
                              static_cast<int>(stats.woodGathering));
            }
            ctx.tooltip = text;
        } else if (shown != ItemId::None) {
            ctx.tooltip = GetItemInfo(shown).name + " x" + std::to_string(count) + " - " + GetItemInfo(shown).description;
        } else {
            ctx.tooltip = "Empty slot - bare hands (Tab: Inventory)";
        }
    }
}

void HUD::DrawPetPortrait(const Pet& pet, Vector2 pc, float pr, float time) {
    const Color base = CombatSystem::ElementColor(pet.Data()->element);
    DrawCircleV(pc, pr + pr * 0.1f, theme::kOutline);
    DrawCircleV(pc, pr + pr * 0.05f, theme::kBorder);
    DrawCircleV(pc, pr, gfx::Shade(base, 0.55f));
    DrawCircleV({pc.x - pr * 0.2f, pc.y - pr * 0.25f}, pr * 0.7f, gfx::Shade(base, 0.7f));
    if (assets_ == nullptr) return;
    const float bob = 1.0f + 0.02f * std::sin(time * 3.0f);
    const float scale = pr / sprites::kPetArtRadius * 0.68f;
    const Vector2 body{pc.x, pc.y + pr * 0.08f};
    if (const PetRig* rig = ApprovedPetRig(pet.Data()->id)) {
        // SVG rig: a head-and-shoulders style portrait (head only, facing up).
        DrawPetRigStill(*assets_, *rig, {pc.x, pc.y + pr * 0.06f}, pr * 1.12f, -kPi * 0.5f, time, 0.0f, true);
        return;
    }
    const PetLook& look = PetLookFor(pet.Data()->id);
    const float artR = sprites::kPetArtRadius * scale;
    DrawSprite(assets_->Get(Lookup(sprites::PetTail(pet.Data()->id))), {body.x, body.y - look.tailBase * artR}, artR,
               -90.0f + 10.0f * std::sin(time * 4.0f), WHITE);
    DrawSprite(assets_->Get(Lookup(sprites::PetBody(pet.Data()->id))), body, artR * bob, -90.0f, WHITE);
    if (look.wings && assets_->Has(sprites::PetWing(pet.Data()->id))) {
        const Sprite& wing = assets_->Get(Lookup(sprites::PetWing(pet.Data()->id)));
        // Facing up (-90 deg): the pet's left side is screen -X.
        DrawSpriteEx(wing, {body.x - look.wingRoot.y * artR, body.y - look.wingRoot.x * artR}, artR, -90.0f, WHITE, 1.0f,
                     1.0f, false);
        DrawSpriteEx(wing, {body.x + look.wingRoot.y * artR, body.y - look.wingRoot.x * artR}, artR, -90.0f, WHITE, 1.0f,
                     1.0f, true);
    }
}

void HUD::DrawPetPanel(ui::Context& ctx, const GameSession& session) {
    const Pet& pet = session.ActivePet();
    const Rectangle panel{ctx.S(18.0f), ctx.S(kPetPanelY), ctx.S(400.0f), ctx.S(kPetPanelH)};
    ui::DrawPanel(panel, ctx.S(18.0f), ctx.S(2.0f));
    const Color elem = CombatSystem::ElementColor(pet.Data()->element);

    const Vector2 pc{panel.x + ctx.S(58.0f), panel.y + ctx.S(62.0f)};
    const float pr = ctx.S(40.0f);
    DrawPetPortrait(pet, pc, pr, ctx.time);
    if (pet.IsKnockedOut()) DrawCircleV(pc, pr, Color{0, 0, 0, 140});

    const Vector2 badge{pc.x + pr * 0.78f, pc.y + pr * 0.72f};
    const float br = ctx.S(17.0f);
    gfx::FillCircleOutlined(badge, br, ctx.S(3.0f), Color{120, 220, 110, 255}, theme::kOutline);
    ui::DrawTextCentered(*ctx.font, std::to_string(pet.Level()), badge, ctx.S(pet.Level() >= 10 ? 17.0f : 20.0f),
                         theme::kOutline, Color{0, 0, 0, 0}, 0.0f);

    const float textX = panel.x + ctx.S(118.0f);
    const std::string& name = pet.Data()->name;
    ui::DrawTextOutlined(*ctx.font, name, {textX, panel.y + ctx.S(10.0f)}, ctx.S(26.0f), theme::kText, theme::kOutline,
                         ctx.S(2.0f));
    const Vector2 nm = ui::MeasureText(*ctx.font, name, ctx.S(26.0f));
    ui::DrawTextOutlined(*ctx.font, "Lv " + std::to_string(pet.Level()), {textX + nm.x + ctx.S(10.0f), panel.y + ctx.S(15.0f)},
                         ctx.S(19.0f), Color{150, 235, 130, 255}, theme::kOutline, ctx.S(1.5f));

    // Element pill + stage
    const std::string elemName = ElementName(pet.Data()->element);
    const Vector2 em = ui::MeasureText(*ctx.font, elemName, ctx.S(15.0f));
    const Rectangle pill{textX, panel.y + ctx.S(42.0f), em.x + ctx.S(18.0f), ctx.S(21.0f)};
    DrawRectangleRounded(pill, 1.0f, 10, gfx::Shade(elem, 0.85f));
    ui::DrawRoundedBorder(pill, pill.height * 0.5f, ctx.S(1.5f), theme::kOutline);
    ui::DrawTextCentered(*ctx.font, elemName, {pill.x + pill.width * 0.5f, pill.y + pill.height * 0.5f}, ctx.S(15.0f),
                         WHITE, theme::kOutline, ctx.S(1.5f));
    ui::DrawTextOutlined(*ctx.font, std::string(pet.StageName()) + "  -  " + PetStateLabel(pet.state, pet.holdPosition),
                         {pill.x + pill.width + ctx.S(10.0f), pill.y + ctx.S(1.0f)}, ctx.S(16.0f), theme::kTextMuted,
                         theme::kOutline, 0.0f);

    // HP
    const float barW = panel.x + panel.width - textX - ctx.S(18.0f);
    const Rectangle hp{textX, panel.y + ctx.S(72.0f), barW, ctx.S(24.0f)};
    if (pet.IsKnockedOut()) {
        char text[64];
        std::snprintf(text, sizeof(text), "Knocked Out - back in %ds", static_cast<int>(std::ceil(pet.respawnTimer)));
        ui::DrawBar(ctx, hp, 0.0f, theme::kHpFill, theme::kHpBack, text, 16.0f);
    } else {
        char text[48];
        std::snprintf(text, sizeof(text), "%d / %d", static_cast<int>(pet.Hp() + 0.5f), static_cast<int>(pet.MaxHp() + 0.5f));
        ui::DrawBar(ctx, hp, pet.Hp() / std::max(1.0f, pet.MaxHp()), Color{110, 220, 100, 255}, theme::kHpBack, text + (pet.status.ShieldAmount() > 0 ? " +" + std::to_string(static_cast<int>(std::ceil(pet.status.ShieldAmount()))) + " Shield" : std::string{}), 14.0f, pet.status.ShieldAmount() / std::max(1.0f, pet.MaxHp()));
    }
    // EXP
    const Rectangle xp{textX, panel.y + ctx.S(102.0f), barW, ctx.S(18.0f)};
    if (pet.IsMaxLevel()) {
        ui::DrawBar(ctx, xp, 1.0f, theme::kGold, theme::kBarBack, "MAX LEVEL", 13.0f);
    } else {
        const int need = pet.ExperienceToNextLevel();
        const std::string label = std::to_string(pet.Experience()) + " / " + std::to_string(need) + " EXP";
        ui::DrawBar(ctx, xp, need > 0 ? static_cast<float>(pet.Experience()) / static_cast<float>(need) : 0.0f,
                    Color{150, 210, 255, 255}, theme::kBarBack, label, 13.0f);
    }

    // Skill points badge
    const int points = pet.AvailableSkillPoints();
    if (points > 0) {
        const std::string text = "+" + std::to_string(points) + " SP";
        const Vector2 m = ui::MeasureText(*ctx.font, text, ctx.S(16.0f));
        const float pulse = 0.75f + 0.25f * std::sin(ctx.time * 5.0f);
        const Rectangle r{panel.x + panel.width - m.x - ctx.S(30.0f), panel.y + ctx.S(12.0f), m.x + ctx.S(18.0f), ctx.S(24.0f)};
        DrawRectangleRounded(r, 1.0f, 10, gfx::WithAlpha(theme::kGold, pulse));
        ui::DrawRoundedBorder(r, r.height * 0.5f, ctx.S(1.5f), theme::kOutline);
        ui::DrawTextCentered(*ctx.font, text, {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, ctx.S(16.0f), theme::kOutline,
                             Color{0, 0, 0, 0}, 0.0f);
        if (CheckCollisionPointRec(ctx.mouse, r)) ctx.tooltip = "Skill Points: press Ctrl+Q/E/F or click + to rank up a skill";
    }
}

void HUD::DrawSkillIcon(const std::string& skillId, Vector2 center, float size, Color tint) {
    if (assets_ == nullptr || skillId.empty()) return;
    const Rectangle dst{center.x - size * 0.5f, center.y - size * 0.5f, size, size};
    const float bright = static_cast<float>(tint.r) / 255.0f;
    ui::DrawSkillIconSprite(assets_->Get(Lookup(sprites::SkillIcon(skillId))), dst, IsAuthoredSkillIcon(skillId), 0.0f,
                            bright);
}

void HUD::DrawSkillBar(ui::Context& ctx, const GameSession& session) {
    const Pet& pet = session.ActivePet();
    const SkillSystem& skills = session.Skills();
    const Rectangle panel = SkillPanelRect(ctx);
    const float panelR = ctx.S(22.0f);
    DrawRectangleRounded({panel.x, panel.y + ctx.S(6.0f), panel.width, panel.height}, ui::Roundness(panel, panelR), 12,
                         Color{0, 0, 0, 80});
    ui::DrawPanel(panel, panelR, ctx.S(2.0f), Color{16, 17, 22, 228}, Color{78, 72, 64, 255});
    DrawRectangleRounded({panel.x + ctx.S(3.0f), panel.y + ctx.S(3.0f), panel.width - ctx.S(6.0f), ctx.S(10.0f)}, 1.0f, 12,
                         Color{255, 255, 255, 10});

    const int points = pet.AvailableSkillPoints();
    if (points > 0) {
        const std::string text = "Skill Points: " + std::to_string(points);
        const Vector2 m = ui::MeasureText(*ctx.font, text, ctx.S(18.0f));
        const Rectangle r{panel.x + panel.width - m.x - ctx.S(28.0f), panel.y - ctx.S(40.0f), m.x + ctx.S(24.0f), ctx.S(28.0f)};
        ui::DrawPanel(r, ctx.S(12.0f), ctx.S(1.5f), Color{40, 34, 18, 230}, theme::kGold);
        ui::DrawTextCentered(*ctx.font, text, {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, ctx.S(18.0f), theme::kGold,
                             theme::kOutline, ctx.S(1.5f));
    }

    auto easeHover = [&](int index, bool hovered) {
        float& h = skillHover_[static_cast<std::size_t>(index)];
        h = Lerp(h, hovered ? 1.0f : 0.0f, ExpSmoothing(16.0f, ctx.dt));
        return h;
    };

    // Passive (round)
    {
        const Rectangle r = SkillSlotRect(ctx, 0);
        const SkillData* passive = skills.Passive(pet);
        const bool hovered = CheckCollisionPointRec(ctx.mouse, r);
        ui::SkillSlotView view;
        view.rect = r;
        view.round = true;
        if (passive != nullptr) {
            view.icon = &assets_->Get(Lookup(sprites::SkillIcon(passive->id)));
            view.iconFillsTexture = IsAuthoredSkillIcon(passive->id);
            view.accent = CombatSystem::ElementAccent(passive->element);
        }
        view.knockedOut = pet.IsKnockedOut();
        view.hover = easeHover(0, hovered);
        ui::DrawSkillSlot(ctx, view);
        ui::DrawTextCentered(*ctx.font, "Passive", {r.x + r.width * 0.5f, r.y + r.height + ctx.S(16.0f)}, ctx.S(14.0f),
                             theme::kTextMuted, theme::kOutline, ctx.S(1.0f));
        if (hovered) hoveredSkill_ = 0;
    }

    for (int i = 0; i < kSkillSlotCount; ++i) {
        const SkillSlot slot = static_cast<SkillSlot>(i);
        const int index = i + 1;
        const std::size_t si = static_cast<std::size_t>(index);
        const Rectangle r = SkillSlotRect(ctx, index);
        const SkillData* skill = skills.Skill(pet, slot);
        const int rank = pet.SkillRank(slot);
        const bool locked = skill == nullptr;  // no Ultimate in the pet data
        const bool learned = rank > 0;

        // Visual-only bookkeeping: rank-up flash, "ready" flash when a cooldown ends.
        float& flash = skillFlash_[si];
        int& last = lastRank_[si];
        if (rank > last) flash = 1.0f;
        last = rank;
        flash = std::max(0.0f, flash - ctx.dt * 1.8f);
        const float cd = pet.CooldownRemaining(slot);
        if (lastCooldown_[si] > 0.0f && cd <= 0.0f && learned) readyFlash_[si] = 1.0f;
        lastCooldown_[si] = cd;
        readyFlash_[si] = std::max(0.0f, readyFlash_[si] - ctx.dt * 2.2f);

        const bool hovered = CheckCollisionPointRec(ctx.mouse, r);
        ui::SkillSlotView view;
        view.rect = r;
        view.key = SkillSlotKey(slot);
        view.locked = locked;
        view.learned = learned;
        view.rank = rank;
        view.maxRank = pet.MaxRank(slot);
        view.aiming = session.AimingSlot() == i;
        view.knockedOut = pet.IsKnockedOut();
        view.hover = easeHover(index, hovered);
        view.cooldown = cd;
        view.cooldownTotal = pet.CooldownTotal(slot);
        view.casting = pet.Charging() && pet.chargeSlot == i;
        if (view.casting) view.castProgress = Clamp(1.0f - pet.chargeRemaining / std::max(0.01f, pet.chargeTotal), 0.0f, 1.0f);
        view.blocked = learned && pet.Charging() && pet.chargeSlot != i;
        view.rankFlash = flash;
        view.readyFlash = readyFlash_[si];
        if (!locked) {
            view.icon = &assets_->Get(Lookup(sprites::SkillIcon(skill->id)));
            view.iconFillsTexture = IsAuthoredSkillIcon(skill->id);
            view.accent = CombatSystem::ElementAccent(skill->element);
        }
        const UpgradeBlock block = pet.CanUpgrade(slot);
        if (!learned && !locked && block != UpgradeBlock::None) view.unlockLevel = pet.NextRankLevel(slot);
        if (view.unlockLevel > 0 && pet.Level() >= view.unlockLevel) view.unlockLevel = 0;  // only waiting for a point
        ui::DrawSkillSlot(ctx, view);
        if (hovered) hoveredSkill_ = index;

        // + button
        if (block == UpgradeBlock::None) {
            const Rectangle pr = SkillPlusRect(ctx, slot);
            const bool hot = CheckCollisionPointRec(ctx.mouse, pr);
            ui::DrawSkillPlusButton(ctx, pr, hot);
            if (hot) {
                ctx.wantsHandCursor = true;
                hoveredSkill_ = index;
            }
        }
    }
}

void HUD::DrawSkillTooltip(ui::Context& ctx, const GameSession& session, int index) {
    const Pet& pet = session.ActivePet();
    const SkillSystem& skills = session.Skills();
    const bool passiveSlot = index == 0;
    const SkillSlot slot = passiveSlot ? SkillSlot::Q : static_cast<SkillSlot>(SkillIndexToSlot(index));
    const SkillData* skill = passiveSlot ? skills.Passive(pet) : skills.Skill(pet, slot);

    struct Line {
        std::string left;
        std::string right;
        Color leftColor;
        Color rightColor;
        float size;
    };
    std::vector<Line> lines;
    const float width = ctx.S(400.0f);
    const float pad = ctx.S(16.0f);
    const Color muted = theme::kTextMuted;
    const Color green{140, 235, 120, 255};

    if (skill == nullptr) {
        // Ultimate rank levels come from balance.json (no evolution needed).
        const auto& rl = session.PetRules().rankLevels[static_cast<std::size_t>(SkillSlot::R)];
        std::string levels;
        for (std::size_t k = 0; k < rl.size(); ++k) levels += (k == 0 ? "" : (k + 1 == rl.size() ? " and " : ", ")) + std::to_string(rl[k]);
        lines.push_back({"Ultimate (R)", "Not available yet", theme::kGold, theme::kBad, 24.0f});
        for (const std::string& w : Wrap(*ctx.font,
                                         pet.Data()->name + "'s Ultimate is coming in a later update. Ultimates are learned "
                                             "with Skill Points at Levels " + levels + ".",
                                         ctx.S(18.0f), width - pad * 2.0f)) {
            lines.push_back({w, "", theme::kText, theme::kText, 18.0f});
        }
    } else {
        const int rank = passiveSlot ? 1 : pet.SkillRank(slot);
        const int maxRank = passiveSlot ? 1 : pet.MaxRank(slot);
        lines.push_back({skill->name,
                         passiveSlot ? std::string("Passive") : "Rank " + std::to_string(rank) + "/" + std::to_string(maxRank),
                         theme::kGold, rank > 0 ? theme::kText : muted, 24.0f});
        lines.push_back({passiveSlot ? std::string("Always active") : std::string(SkillSlotKey(slot)) + " Skill",
                         ElementName(skill->element), muted, CombatSystem::ElementAccent(skill->element), 16.0f});
        for (const std::string& w : Wrap(*ctx.font, skill->description, ctx.S(18.0f), width - pad * 2.0f)) {
            lines.push_back({w, "", theme::kText, theme::kText, 18.0f});
        }
        lines.push_back({"", "", muted, muted, 8.0f});

        const bool hasNext = !passiveSlot && rank < maxRank;
        const int cur = std::max(0, rank - 1);
        const int next = rank;  // 0-based index of the next rank
        for (const SkillStatInfo& info : SkillStatRegistry()) {
            if (!info.showInTooltip || !skill->Has(info.key)) continue;
            const float a = skill->Get(info.key, cur);
            std::string value = FormatValue(info.key, a, info.suffix);
            Color valueColor = theme::kText;
            if (rank == 0 && !passiveSlot) valueColor = muted;  // not learned: show Rank 1 values
            if (hasNext && rank > 0) {
                const float b = skill->Get(info.key, next);
                if (std::fabs(b - a) > 0.0001f) {
                    value += "  ->  " + FormatValue(info.key, b, info.suffix);
                    valueColor = green;
                }
            }
            lines.push_back({std::string(info.label) + ":", value, muted, valueColor, 18.0f});
        }

        if (!passiveSlot) {
            lines.push_back({"", "", muted, muted, 8.0f});
            const int need = pet.NextRankLevel(slot);
            if (rank >= maxRank) {
                lines.push_back({"Max Rank", "", theme::kGold, theme::kGold, 18.0f});
            } else if (need > 0) {
                const bool ok = pet.Level() >= need;
                lines.push_back({"Next Rank Requirement: Level " + std::to_string(need), "", ok ? green : theme::kBad,
                                 theme::kText, 18.0f});
            }
            switch (pet.CanUpgrade(slot)) {
                case UpgradeBlock::None:
                    lines.push_back({std::string("Ctrl+") + SkillSlotKey(slot) + " or click + to rank up", "", theme::kGold,
                                     theme::kGold, 16.0f});
                    break;
                case UpgradeBlock::NoPoints:
                    if (rank < maxRank) lines.push_back({"No Skill Points available", "", muted, muted, 16.0f});
                    break;
                default: break;
            }
            if (pet.Charging() && pet.chargeSlot == static_cast<int>(slot)) {
                lines.push_back({"Charging...", "", theme::kGold, theme::kGold, 16.0f});
            } else if (rank > 0 && pet.CooldownRemaining(slot) > 0.0f) {
                char buf[48];
                std::snprintf(buf, sizeof(buf), "Ready in %.1fs", pet.CooldownRemaining(slot));
                lines.push_back({buf, "", muted, muted, 16.0f});
            }
        }
    }

    float height = pad * 1.6f;
    for (const Line& l : lines) height += ctx.S(l.size) * 1.28f;
    const float iconSize = ctx.S(56.0f);
    const bool withIcon = skill != nullptr;
    if (withIcon) height += ctx.S(17.0f);  // header block is taller than the two text lines
    const Rectangle bar = SkillPanelRect(ctx);
    Rectangle r{bar.x + bar.width - width, bar.y - ctx.S(52.0f) - height, width, height};
    r.y = std::max(ctx.S(8.0f), r.y);
    ui::DrawPanel(r, ctx.S(12.0f), ctx.S(2.0f), theme::kPanelSolid, theme::kBorder);
    float y = r.y + pad * 0.8f;
    if (withIcon) {
        // Header: icon on the left of the name / slot lines, element-coloured rule below.
        const Rectangle ir{r.x + pad, y, iconSize, iconSize};
        DrawRectangleRounded({ir.x - ctx.S(2.0f), ir.y - ctx.S(2.0f), ir.width + ctx.S(4.0f), ir.height + ctx.S(4.0f)},
                             passiveSlot ? 1.0f : 0.4f, 12, theme::kOutline);
        const bool learnedIcon = passiveSlot || pet.SkillRank(slot) > 0;
        ui::DrawSkillIconSprite(assets_->Get(Lookup(sprites::SkillIcon(skill->id))), ir, IsAuthoredSkillIcon(skill->id),
                                learnedIcon ? 0.0f : 1.0f, learnedIcon ? 1.0f : 0.7f);
        const float ruleY = y + iconSize + ctx.S(6.0f);
        DrawRectangleRec({r.x + pad, ruleY, r.width - pad * 2.0f, ctx.S(2.0f)},
                         gfx::WithAlpha(CombatSystem::ElementAccent(skill->element), 0.55f));
    }
    for (std::size_t li = 0; li < lines.size(); ++li) {
        const Line& l = lines[li];
        const float size = ctx.S(l.size);
        const bool header = withIcon && li < 2;
        const float lx = r.x + pad + (header ? iconSize + ctx.S(12.0f) : 0.0f);
        if (header && li == 0) y += ctx.S(2.0f);
        if (withIcon && li == 2) y = std::max(y, r.y + pad * 0.8f + iconSize + ctx.S(14.0f));
        if (!l.left.empty()) {
            ui::DrawTextOutlined(*ctx.font, l.left, {lx, y}, size, l.leftColor, theme::kOutline,
                                 l.size >= 22.0f ? ctx.S(1.5f) : 0.0f);
        }
        if (!l.right.empty()) {
            const Vector2 m = ui::MeasureText(*ctx.font, l.right, size);
            ui::DrawTextOutlined(*ctx.font, l.right, {r.x + r.width - pad - m.x, y + (l.size >= 22.0f ? ctx.S(4.0f) : 0.0f)},
                                 l.size >= 22.0f ? ctx.S(18.0f) : size, l.rightColor, theme::kOutline, 0.0f);
        }
        y += size * 1.28f;
    }
}

void HUD::DrawNotifications(ui::Context& ctx, const GameSession& session, float topY) {
    const float W = static_cast<float>(ctx.screenWidth);
    float y = topY;
    const float size = ctx.S(22.0f);
    for (const Notification& n : session.Notifications().Items()) {
        const float fadeIn = std::min(1.0f, n.age / 0.2f);
        const float fadeOut = std::min(1.0f, (n.duration - n.age) / 0.5f);
        const float alpha = Clamp(std::min(fadeIn, fadeOut), 0.0f, 1.0f);
        const Vector2 m = ui::MeasureText(*ctx.font, n.text, size);
        const Rectangle r{W * 0.5f - (m.x + ctx.S(40.0f)) * 0.5f, y - ctx.S(10.0f) * (1.0f - fadeIn),
                          m.x + ctx.S(40.0f), m.y + ctx.S(16.0f)};
        ui::DrawPanel(r, r.height * 0.5f, ctx.S(1.5f), gfx::WithAlpha(theme::kPanelSolid, 0.9f * alpha),
                      gfx::WithAlpha(n.color, 0.8f * alpha));
        ui::DrawTextOutlined(*ctx.font, n.text, {r.x + ctx.S(20.0f), r.y + ctx.S(8.0f)}, size,
                             gfx::WithAlpha(n.color, alpha), gfx::WithAlpha(theme::kOutline, alpha), ctx.S(1.5f));
        y += r.height + ctx.S(8.0f);
    }
}

void HUD::DrawControlsHint(ui::Context& ctx, float alpha) {
    const char* hint =
        "WASD Move   LMB Use   1-9 Items   RMB Command Pet   Space Recall   Q/E/F Skills   Ctrl+Q/E/F Rank Up   "
        "B Build   C Crafting   M Map   Tab Inventory";
    const float W = static_cast<float>(ctx.screenWidth);
    float size = ctx.S(20.0f);
    Vector2 m = ui::MeasureText(*ctx.font, hint, size);
    const float maxWidth = W - ctx.S(2.0f * 440.0f) - ctx.S(32.0f);  // stay clear of the side panels
    if (m.x > maxWidth && m.x > 0.0f) {
        size *= maxWidth / m.x;
        m = ui::MeasureText(*ctx.font, hint, size);
    }
    const Rectangle r{W * 0.5f - (m.x + ctx.S(32.0f)) * 0.5f, ctx.S(18.0f), m.x + ctx.S(32.0f), m.y + ctx.S(20.0f)};
    ui::DrawPanel(r, ctx.S(10.0f), ctx.S(1.5f), gfx::WithAlpha(theme::kPanel, 0.78f * alpha),
                  gfx::WithAlpha(theme::kBorder, alpha));
    ui::DrawTextOutlined(*ctx.font, hint, {r.x + ctx.S(16.0f), r.y + ctx.S(10.0f)}, size,
                         gfx::WithAlpha(theme::kText, alpha), gfx::WithAlpha(theme::kOutline, alpha), ctx.S(1.5f));
}

void HUD::DrawStats(ui::Context& ctx, const GameSession& session) {
    const Player& player = session.GetPlayer();
    const EquipmentSystem& equipment = session.Equipment();
    const ToolKind tool = equipment.Selected();
    const ToolStats stats = session.SelectedToolStats();
    const int level = player.Level();
    const int tier = session.CurrentTier();

    char buf[12][96];
    std::snprintf(buf[0], sizeof(buf[0]), "%d / %d", level, player.MaxLevel());
    if (player.IsMaxLevel()) {
        std::snprintf(buf[1], sizeof(buf[1]), "MAX");
    } else {
        std::snprintf(buf[1], sizeof(buf[1]), "%d / %d", player.Experience(), player.ExperienceToNextLevel());
    }
    std::snprintf(buf[2], sizeof(buf[2]), "%d / %d", static_cast<int>(player.Hp() + 0.5f),
                  static_cast<int>(player.MaxHp() + 0.5f));
    std::snprintf(buf[3], sizeof(buf[3]), "%d", static_cast<int>(stats.damage + player.AttackBonus() + 0.5f));
    std::snprintf(buf[4], sizeof(buf[4]), "%d", static_cast<int>(player.Defense() + 0.5f));
    std::snprintf(buf[5], sizeof(buf[5]), "%d", static_cast<int>(player.MoveSpeed() + 0.5f));
    std::snprintf(buf[6], sizeof(buf[6]), "%.1f swings/s", stats.swingsPerSecond * player.AttackSpeed());
    std::snprintf(buf[7], sizeof(buf[7]), "%s", equipment.ToolName(tool, level).c_str());
    if (tier + 1 < kTierCount) {
        std::snprintf(buf[8], sizeof(buf[8]), "%s  (next: %s at Lv %d)", equipment.Tier(tier).name.c_str(),
                      equipment.Tier(tier + 1).name.c_str(), equipment.Tier(tier + 1).minLevel);
    } else {
        std::snprintf(buf[8], sizeof(buf[8]), "%s  (highest)", equipment.Tier(tier).name.c_str());
    }
    std::snprintf(buf[9], sizeof(buf[9]), "+%d Wood  /  +%d Stone", static_cast<int>(stats.woodGathering),
                  static_cast<int>(stats.stoneGathering));

    const char* labels[10] = {"Level",          "Experience", "Health",       "Attack Damage", "Defense",
                              "Movement Speed", "Attack Speed", "Equipped",   "Tool Tier",     "Gathering per hit"};
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    const float rowH = ctx.S(34.0f);
    const bool pet = session.HasPet();
    auto drawTable = [&](float centerX, const char* title, const char* const* rowLabels, const std::string* values, int rows) {
        const Rectangle panel{centerX - ctx.S(300.0f), H * 0.5f - ctx.S(260.0f), ctx.S(600.0f), ctx.S(110.0f) + rowH * 11.0f};
        ui::DrawPanel(panel, ctx.S(22.0f), ctx.S(2.5f), theme::kPanelSolid);
        ui::DrawTextCentered(*ctx.titleFont, title, {centerX, panel.y + ctx.S(44.0f)}, ctx.S(40.0f), theme::kGold,
                             theme::kOutline, ctx.S(3.0f));
        for (int i = 0; i < rows; ++i) {
            const float y = panel.y + ctx.S(86.0f) + rowH * static_cast<float>(i);
            if (i % 2 == 0) {
                DrawRectangle(static_cast<int>(panel.x + ctx.S(20.0f)), static_cast<int>(y),
                              static_cast<int>(panel.width - ctx.S(40.0f)), static_cast<int>(rowH), Color{255, 255, 255, 10});
            }
            ui::DrawTextOutlined(*ctx.font, rowLabels[i], {panel.x + ctx.S(36.0f), y + ctx.S(6.0f)}, ctx.S(21.0f),
                                 theme::kTextMuted, theme::kOutline, 0.0f);
            const Vector2 m = ui::MeasureText(*ctx.font, values[i], ctx.S(21.0f));
            ui::DrawTextOutlined(*ctx.font, values[i], {panel.x + panel.width - ctx.S(36.0f) - m.x, y + ctx.S(6.0f)},
                                 ctx.S(21.0f), theme::kText, theme::kOutline, ctx.S(1.0f));
        }
    };
    std::string playerValues[10];
    for (int i = 0; i < 10; ++i) playerValues[i] = buf[i];
    drawTable(pet ? W * 0.5f - ctx.S(310.0f) : W * 0.5f, "Statistics", labels, playerValues, 10);
    if (!pet) return;

    const Pet& p = session.ActivePet();
    char v[11][96];
    std::snprintf(v[0], sizeof(v[0]), "%s  (%s, %s)", p.Data()->name.c_str(), ElementName(p.Data()->element), p.StageName());
    std::snprintf(v[1], sizeof(v[1]), "%d / %d", p.Level(), session.PetRules().maxLevel);
    if (p.IsMaxLevel()) {
        std::snprintf(v[2], sizeof(v[2]), "MAX");
    } else {
        std::snprintf(v[2], sizeof(v[2]), "%d / %d", p.Experience(), p.ExperienceToNextLevel());
    }
    std::snprintf(v[3], sizeof(v[3]), "%d / %d", static_cast<int>(p.Hp() + 0.5f), static_cast<int>(p.MaxHp() + 0.5f));
    std::snprintf(v[4], sizeof(v[4]), "%d", static_cast<int>(p.Attack() + 0.5f));
    std::snprintf(v[5], sizeof(v[5]), "%d", static_cast<int>(p.Defense() + 0.5f));
    std::snprintf(v[6], sizeof(v[6]), "%d", static_cast<int>(p.MoveSpeed() + 0.5f));
    std::snprintf(v[7], sizeof(v[7]), "%.2f attacks/s", p.AttackSpeed());
    std::snprintf(v[8], sizeof(v[8]), "%d", static_cast<int>(p.AttackRange() + 0.5f));
    std::snprintf(v[9], sizeof(v[9]), "%d available  (%d earned)", p.AvailableSkillPoints(), p.SkillPointsEarned());
    std::snprintf(v[10], sizeof(v[10]), "Q %d/%d   E %d/%d   F %d/%d   R %s", p.SkillRank(SkillSlot::Q),
                  p.MaxRank(SkillSlot::Q), p.SkillRank(SkillSlot::E), p.MaxRank(SkillSlot::E), p.SkillRank(SkillSlot::F),
                  p.MaxRank(SkillSlot::F), p.Data()->skills[3].empty() ? "n/a" : (std::to_string(p.SkillRank(SkillSlot::R)) + "/" + std::to_string(p.MaxRank(SkillSlot::R))).c_str());
    const char* petLabels[11] = {"Pet",          "Level",        "Experience",   "Health",       "Attack",     "Defense",
                                 "Movement Speed", "Attack Speed", "Attack Range", "Skill Points", "Skill Ranks"};
    std::string petValues[11];
    for (int i = 0; i < 11; ++i) petValues[i] = v[i];
    drawTable(W * 0.5f + ctx.S(310.0f), "Pet", petLabels, petValues, 11);
}

void HUD::DrawDebug(ui::Context& ctx, const GameSession& session, const HudInfo& info) {
    const Player& player = session.GetPlayer();
    char lines[8][96];
    std::snprintf(lines[0], sizeof(lines[0]), "Position  %.0f, %.0f", player.Position().x, player.Position().y);
    std::snprintf(lines[1], sizeof(lines[1]), "Facing  %.0f deg", player.Facing() * kRadToDeg);
    std::snprintf(lines[2], sizeof(lines[2]), "Frame  %.2f ms", info.frameMs);
    std::snprintf(lines[3], sizeof(lines[3]), "Props drawn  %d / %d", info.propsDrawn, info.propsTotal);
    std::snprintf(lines[4], sizeof(lines[4]), "Collision checks  %d", info.collisionTests);
    std::snprintf(lines[5], sizeof(lines[5]), "Particles  %d   Used-up nodes  %d", info.particles, info.depletedNodes);
    std::snprintf(lines[6], sizeof(lines[6]), "Window  %dx%d   Zoom %.2f", ctx.screenWidth, ctx.screenHeight,
                  info.cameraZoom);
    std::snprintf(lines[7], sizeof(lines[7]), "Swing  %.2f", player.SwingProgress());

    const float size = ctx.S(19.0f);
    const float lineH = size * 1.25f;
    const int rows = 11;  // + biome rotation (Phase 4A dev overlay)
    const Rectangle r{ctx.S(18.0f), ctx.S(session.HasPet() ? kPetPanelY + kPetPanelH + 10.0f : 144.0f), ctx.S(470.0f),
                      lineH * static_cast<float>(rows) + ctx.S(24.0f)};
    ui::DrawPanel(r, ctx.S(10.0f), ctx.S(1.5f), Color{10, 12, 16, 210}, Color{120, 200, 255, 255});
    for (int i = 0; i < rows; ++i) {
        const char* line = i < 8 ? lines[i] : info.rotationDebug[i - 8].c_str();
        ui::DrawTextOutlined(*ctx.font, line, {r.x + ctx.S(14.0f), r.y + ctx.S(12.0f) + lineH * static_cast<float>(i)},
                             size, i < 8 ? Color{200, 230, 255, 255} : Color{255, 226, 150, 255}, theme::kOutline, 0.0f);
    }
}

}  // namespace elymon
