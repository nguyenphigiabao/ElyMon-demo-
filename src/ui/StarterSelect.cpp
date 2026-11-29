#include "ui/StarterSelect.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "core/InputManager.h"
#include "core/MathUtils.h"
#include "data/PetDatabase.h"
#include "gfx/PetArt.h"
#include "gfx/Shapes.h"
#include "render/PetPortrait.h"
#include "render/SpriteDraw.h"
#include "systems/CombatSystem.h"

namespace elymon {

using namespace elymon::math;
namespace theme = ui::theme;

namespace {
constexpr float kCardW = 290.0f;
constexpr float kCardH = 228.0f;
constexpr float kCardGap = 22.0f;
constexpr float kLeftX = 90.0f;
constexpr float kTopY = 176.0f;
constexpr const char* kDefaultName = "Explorer";

std::vector<std::string> Wrap(const Font& font, const std::string& text, float size, float width) {
    std::vector<std::string> lines;
    std::string line;
    std::string word;
    auto flush = [&]() {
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
        if (c == ' ') flush();
        else word.push_back(c);
    }
    flush();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

Rectangle CardRect(const ui::Context& ctx, int i) {
    const int col = i % 3;
    const int row = i / 3;
    return {ctx.S(kLeftX + static_cast<float>(col) * (kCardW + kCardGap)),
            ctx.S(kTopY + static_cast<float>(row) * (kCardH + kCardGap)), ctx.S(kCardW), ctx.S(kCardH)};
}

void ElementPill(ui::Context& ctx, Element e, Vector2 center, float size) {
    const std::string name = ElementName(e);
    const Vector2 m = ui::MeasureText(*ctx.font, name, ctx.S(size));
    const Rectangle r{center.x - m.x * 0.5f - ctx.S(10.0f), center.y - ctx.S(size * 0.7f), m.x + ctx.S(20.0f),
                      ctx.S(size * 1.4f)};
    DrawRectangleRounded(r, 1.0f, 10, gfx::Shade(CombatSystem::ElementColor(e), 0.85f));
    ui::DrawRoundedBorder(r, r.height * 0.5f, ctx.S(1.5f), theme::kOutline);
    ui::DrawTextCentered(*ctx.font, name, center, ctx.S(size), WHITE, theme::kOutline, ctx.S(1.5f));
}
}  // namespace

void StarterSelect::Init(const AssetManager& assets, const PetDatabase& pets) {
    assets_ = &assets;
    db_ = &pets;
    starters_ = pets.Starters();
    if (starters_.size() > cardAnim_.size()) starters_.resize(cardAnim_.size());
}

void StarterSelect::Reset() {
    selected_ = 0;
    name_.clear();
    nameFocused_ = false;
    appear_ = 0.0f;
    cardAnim_.fill(0.0f);
}

std::string StarterSelect::SelectedPetId() const {
    if (starters_.empty()) return {};
    return starters_[static_cast<std::size_t>(std::clamp(selected_, 0, static_cast<int>(starters_.size()) - 1))]->id;
}

std::string StarterSelect::PlayerName() const {
    std::size_t a = name_.find_first_not_of(' ');
    if (a == std::string::npos) return kDefaultName;
    const std::size_t b = name_.find_last_not_of(' ');
    return name_.substr(a, b - a + 1);
}

SpriteHandle StarterSelect::Lookup(const std::string& id) {
    auto it = cache_.find(id);
    if (it != cache_.end()) return it->second;
    const SpriteHandle h = assets_->Find(id);
    cache_.emplace(id, h);
    return h;
}

void StarterSelect::HandleTyping() {
    for (int c = GetCharPressed(); c > 0; c = GetCharPressed()) {
        if (c >= 32 && c < 127 && name_.size() < kMaxNameLength) {
            if (c == ' ' && name_.empty()) continue;
            name_.push_back(static_cast<char>(c));
        }
    }
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !name_.empty()) name_.pop_back();
}

void StarterSelect::DrawPet(const PetData& pet, Vector2 center, float radius, float time, float facingDeg, float run) {
    const float scale = radius / sprites::kPetArtRadius;
    const float bob = 1.0f + 0.035f * std::sin(time * (3.0f + 9.0f * run));
    const float facing = facingDeg * kDegToRad;
    if (const PetRig* rig = ApprovedPetRig(pet.id)) {
        // Body centre sits a little behind the head so the whole pet fits the card.
        DrawPetRigStill(*assets_, *rig, Add(center, Scale(FromAngle(facing), radius * 0.25f)), radius * 0.92f, facing, time,
                        run);
        return;
    }
    const PetLook& look = PetLookFor(pet.id);
    const Vector2 forward = FromAngle(facing);
    const Vector2 side{-forward.y, forward.x};
    auto local = [&](float x, float y) { return Add(center, Add(Scale(forward, x * radius), Scale(side, y * radius))); };
    // Same part layout as the in-game pet (WorldRenderer::DrawPet): paws, tail, body, wings.
    if (look.legs == 4 && assets_->Has(sprites::PetPaw(pet.id))) {
        const Sprite& paw = assets_->Get(Lookup(sprites::PetPaw(pet.id)));
        const float step = std::sin(time * 12.0f) * look.stride * run;
        for (float s : {-1.0f, 1.0f}) {
            DrawSprite(paw, local(look.frontPaw.x + step * s, s * look.frontPaw.y), look.pawRadius * radius, facingDeg, WHITE);
            DrawSprite(paw, local(look.backPaw.x - step * s, s * look.backPaw.y), look.pawRadius * radius, facingDeg, WHITE);
        }
    }
    const float sway = std::sin(time * (4.0f + 6.0f * run)) * (12.0f + 10.0f * run) * look.tailSway;
    DrawSprite(assets_->Get(Lookup(sprites::PetTail(pet.id))), local(look.tailBase, 0.0f), sprites::kPetArtRadius * scale,
               facingDeg + sway, WHITE);
    DrawSprite(assets_->Get(Lookup(sprites::PetBody(pet.id))), center, sprites::kPetArtRadius * scale * bob, facingDeg,
               WHITE);
    if (look.wings && assets_->Has(sprites::PetWing(pet.id))) {
        const Sprite& wing = assets_->Get(Lookup(sprites::PetWing(pet.id)));
        const float open = (0.06f + 0.30f * run) * (1.0f + std::sin(time * (3.0f + 12.0f * run))) * kRadToDeg;
        DrawSpriteEx(wing, local(look.wingRoot.x, -look.wingRoot.y), radius, facingDeg + open, WHITE, 1.0f, 1.0f, false);
        DrawSpriteEx(wing, local(look.wingRoot.x, look.wingRoot.y), radius, facingDeg - open, WHITE, 1.0f, 1.0f, true);
    }
}

void StarterSelect::DrawCard(ui::Context& ctx, int i, Rectangle r) {
    const PetData& pet = *starters_[static_cast<std::size_t>(i)];
    const bool selected = i == selected_;
    const bool hovered = CheckCollisionPointRec(ctx.mouse, r);
    float& anim = cardAnim_[static_cast<std::size_t>(i)];
    anim = Approach(anim, selected ? 1.0f : (hovered ? 0.45f : 0.0f), ctx.dt * 8.0f);

    const Color elem = CombatSystem::ElementColor(pet.element);
    r.y -= ctx.S(6.0f) * anim;
    DrawRectangleRounded({r.x, r.y + ctx.S(8.0f), r.width, r.height}, ui::Roundness(r, ctx.S(20.0f)), 12, Color{0, 0, 0, 90});
    ui::DrawPanel(r, ctx.S(20.0f), ctx.S(selected ? 3.5f : 2.0f), gfx::Mix(Color{18, 22, 28, 225}, gfx::Shade(elem, 0.35f), 0.35f + 0.4f * anim),
                  selected ? Color{255, 200, 70, 255} : (hovered ? theme::kBorderHover : Color{90, 94, 104, 255}));

    // Spotlight behind the pet
    const Vector2 spot{r.x + r.width * 0.5f, r.y + ctx.S(74.0f)};
    DrawCircleV(spot, ctx.S(62.0f), gfx::WithAlpha(elem, 0.18f + 0.18f * anim));
    DrawCircleV(spot, ctx.S(46.0f), gfx::WithAlpha(elem, 0.16f + 0.14f * anim));
    // Side view of the top-down sprite: facing right, tail trailing to the left.
    const float facing = selected ? 8.0f * std::sin(ctx.time * 1.6f) : 0.0f;
    DrawPet(pet, {spot.x + ctx.S(22.0f), spot.y}, ctx.S(40.0f) * (1.0f + 0.08f * anim),
            ctx.time + static_cast<float>(i) * 0.7f, facing, selected ? 0.4f : 0.0f);

    const float cx = r.x + r.width * 0.5f;
    ui::DrawTextCentered(*ctx.font, pet.name, {cx, r.y + r.height - ctx.S(80.0f)}, ctx.S(26.0f),
                         selected ? theme::kGold : theme::kText, theme::kOutline, ctx.S(2.0f));
    ElementPill(ctx, pet.element, {cx, r.y + r.height - ctx.S(48.0f)}, 15.0f);
    ui::DrawTextCentered(*ctx.font, pet.role, {cx, r.y + r.height - ctx.S(20.0f)}, ctx.S(16.0f), theme::kTextMuted,
                         theme::kOutline, ctx.S(1.0f));

    if (hovered) {
        ctx.wantsHandCursor = true;
        if (ctx.mousePressed) {
            selected_ = i;
            nameFocused_ = false;
        }
    }
}

void StarterSelect::DrawDetails(ui::Context& ctx, Rectangle r) {
    const PetData& pet = *starters_[static_cast<std::size_t>(selected_)];
    const Color elem = CombatSystem::ElementColor(pet.element);
    ui::DrawPanel(r, ctx.S(22.0f), ctx.S(2.5f), theme::kPanelSolid);

    // Header: big preview + name, element, role, description
    const Vector2 pc{r.x + ctx.S(100.0f), r.y + ctx.S(100.0f)};
    DrawCircleV(pc, ctx.S(78.0f), gfx::WithAlpha(elem, 0.22f));
    gfx::FillCircleOutlined(pc, ctx.S(66.0f), ctx.S(3.0f), gfx::Shade(elem, 0.45f), theme::kOutline);
    DrawPet(pet, {pc.x + ctx.S(10.0f), pc.y + ctx.S(10.0f)}, ctx.S(44.0f), ctx.time,
            -45.0f + 10.0f * std::sin(ctx.time * 1.2f), 0.2f);

    const float tx = r.x + ctx.S(196.0f);
    ui::DrawTextOutlined(*ctx.titleFont, pet.name, {tx, r.y + ctx.S(22.0f)}, ctx.S(46.0f), theme::kGold, theme::kOutline,
                         ctx.S(3.0f));
    const Vector2 nm = ui::MeasureText(*ctx.titleFont, pet.name, ctx.S(46.0f));
    ElementPill(ctx, pet.element, {tx + nm.x + ctx.S(54.0f), r.y + ctx.S(48.0f)}, 17.0f);
    ui::DrawTextOutlined(*ctx.font, pet.role, {tx, r.y + ctx.S(78.0f)}, ctx.S(20.0f), theme::kTextMuted, theme::kOutline, 0.0f);
    float y = r.y + ctx.S(108.0f);
    for (const std::string& line : Wrap(*ctx.font, pet.description, ctx.S(18.0f), r.x + r.width - tx - ctx.S(24.0f))) {
        ui::DrawTextOutlined(*ctx.font, line, {tx, y}, ctx.S(18.0f), theme::kText, theme::kOutline, 0.0f);
        y += ctx.S(23.0f);
    }

    // Stats (Level 1), two columns of bars scaled against generous maxima.
    struct StatRow {
        const char* label;
        float value;
        float max;
        const char* fmt;
    };
    const StatRow rows[6] = {{"Health", pet.base.hp, 160.0f, "%.0f"},          {"Attack", pet.base.atk, 20.0f, "%.0f"},
                             {"Defense", pet.base.def, 14.0f, "%.0f"},         {"Move Speed", pet.base.moveSpeed, 280.0f, "%.0f"},
                             {"Attack Speed", pet.base.attackSpeed, 1.6f, "%.2f/s"}, {"Range", pet.base.attackRange, 500.0f, "%.0f"}};
    const float statsY = r.y + ctx.S(192.0f);
    ui::DrawTextOutlined(*ctx.font, "Level 1 Stats", {r.x + ctx.S(28.0f), statsY}, ctx.S(20.0f), theme::kGold,
                         theme::kOutline, ctx.S(1.0f));
    const float colW = (r.width - ctx.S(56.0f) - ctx.S(24.0f)) * 0.5f;
    for (int i = 0; i < 6; ++i) {
        const float x = r.x + ctx.S(28.0f) + static_cast<float>(i % 2) * (colW + ctx.S(24.0f));
        const float yy = statsY + ctx.S(32.0f) + static_cast<float>(i / 2) * ctx.S(34.0f);
        ui::DrawTextOutlined(*ctx.font, rows[i].label, {x, yy}, ctx.S(17.0f), theme::kTextMuted, theme::kOutline, 0.0f);
        char value[24];
        std::snprintf(value, sizeof(value), rows[i].fmt, rows[i].value);
        const Vector2 vm = ui::MeasureText(*ctx.font, value, ctx.S(17.0f));
        ui::DrawTextOutlined(*ctx.font, value, {x + colW - vm.x, yy}, ctx.S(17.0f), theme::kText, theme::kOutline, 0.0f);
        const Rectangle bar{x + ctx.S(122.0f), yy + ctx.S(5.0f), colW - ctx.S(122.0f) - vm.x - ctx.S(12.0f), ctx.S(10.0f)};
        DrawRectangleRounded(bar, 1.0f, 8, theme::kBarBack);
        DrawRectangleRounded({bar.x, bar.y, bar.width * Clamp(rows[i].value / rows[i].max, 0.05f, 1.0f), bar.height}, 1.0f, 8,
                             gfx::Mix(elem, WHITE, 0.2f));
    }

    // Skill kit
    const float kitY = statsY + ctx.S(132.0f);
    ui::DrawTextOutlined(*ctx.font, "Skills", {r.x + ctx.S(28.0f), kitY}, ctx.S(20.0f), theme::kGold, theme::kOutline,
                         ctx.S(1.0f));
    const char* slotNames[6] = {"Basic", "Passive", "Q", "E", "F", "R"};
    const std::string ids[6] = {pet.basicAttack, pet.passive, pet.skills[0], pet.skills[1], pet.skills[2], pet.skills[3]};
    const float rowH = ctx.S(59.0f);  // six rows, the last one with two description lines
    for (int i = 0; i < 6; ++i) {
        const float yy = kitY + ctx.S(30.0f) + rowH * static_cast<float>(i);
        const SkillData* skill = ids[i].empty() ? nullptr : db_->Skill(ids[i]);
        const Vector2 ic{r.x + ctx.S(56.0f), yy + ctx.S(26.0f)};
        if (skill != nullptr) {
            DrawSpriteCentered(assets_->Get(Lookup(sprites::SkillIcon(skill->id))), ic, ctx.S(24.0f), 0.0f, WHITE);
        } else {
            DrawRectangleRounded({ic.x - ctx.S(25.0f), ic.y - ctx.S(25.0f), ctx.S(50.0f), ctx.S(50.0f)}, 0.3f, 8,
                                 Color{40, 42, 50, 255});
            ui::DrawTextCentered(*ctx.font, "?", ic, ctx.S(26.0f), theme::kTextMuted, theme::kOutline, 0.0f);
        }
        const float tx2 = r.x + ctx.S(96.0f);
        const std::string title = skill != nullptr ? skill->name : std::string("Ultimate");
        const Vector2 slotM = ui::MeasureText(*ctx.font, slotNames[i], ctx.S(15.0f));
        const Rectangle tag{tx2, yy + ctx.S(2.0f), slotM.x + ctx.S(14.0f), ctx.S(21.0f)};
        DrawRectangleRounded(tag, 1.0f, 8, Color{50, 54, 64, 255});
        ui::DrawTextCentered(*ctx.font, slotNames[i], {tag.x + tag.width * 0.5f, tag.y + tag.height * 0.5f}, ctx.S(15.0f),
                             theme::kText, theme::kOutline, 0.0f);
        ui::DrawTextOutlined(*ctx.font, title, {tag.x + tag.width + ctx.S(10.0f), yy}, ctx.S(20.0f),
                             skill != nullptr ? theme::kText : theme::kTextMuted, theme::kOutline, ctx.S(1.0f));
        const std::string desc = skill != nullptr ? skill->description
                                                  : "Ultimate coming in a later update (learned from Level 10).";
        const char* unlock = i == 2 ? "Unlocks at Lv 1" : i == 3 ? "Unlocks at Lv 5" : i == 4 ? "Unlocks at Lv 10"
                                                       : i == 5 ? (skill != nullptr ? "Unlocks at Lv 10" : "Coming soon") : "";
        if (unlock[0] != '\0') {
            const Vector2 um = ui::MeasureText(*ctx.font, unlock, ctx.S(15.0f));
            ui::DrawTextOutlined(*ctx.font, unlock, {r.x + r.width - ctx.S(24.0f) - um.x, yy + ctx.S(3.0f)}, ctx.S(15.0f),
                                 skill == nullptr ? theme::kBad : theme::kGoldLight, theme::kOutline, 0.0f);
        }
        auto lines = Wrap(*ctx.font, desc, ctx.S(15.0f), r.x + r.width - tx2 - ctx.S(24.0f));
        if (lines.size() > 2) {  // long Ultimate texts: say that more follows (full text in the HUD tooltip)
            lines[1] += " ...";
        }
        for (std::size_t k = 0; k < std::min<std::size_t>(2, lines.size()); ++k) {
            ui::DrawTextOutlined(*ctx.font, lines[k], {tx2, yy + ctx.S(26.0f) + ctx.S(17.0f) * static_cast<float>(k)},
                                 ctx.S(15.0f), theme::kTextMuted, theme::kOutline, 0.0f);
        }
    }
}

void StarterSelect::DrawNameBox(ui::Context& ctx, Rectangle r) {
    ui::DrawTextOutlined(*ctx.font, "Explorer Name", {r.x, r.y - ctx.S(32.0f)}, ctx.S(22.0f), theme::kGold, theme::kOutline,
                         ctx.S(1.5f));
    const bool hovered = CheckCollisionPointRec(ctx.mouse, r);
    if (hovered) ctx.wantsHandCursor = true;
    if (ctx.mousePressed) nameFocused_ = hovered;
    ui::DrawPanel(r, ctx.S(14.0f), ctx.S(nameFocused_ ? 3.0f : 2.0f), Color{10, 12, 16, 230},
                  nameFocused_ ? Color{255, 200, 70, 255} : (hovered ? theme::kBorderHover : theme::kBorder));
    const float size = ctx.S(26.0f);
    const bool empty = name_.empty();
    const std::string shown = empty && !nameFocused_ ? std::string(kDefaultName) : name_;
    const Vector2 m = ui::MeasureText(*ctx.font, shown.empty() ? std::string("A") : shown, size);
    const Vector2 pos{r.x + ctx.S(18.0f), r.y + (r.height - m.y) * 0.5f};
    ui::DrawTextOutlined(*ctx.font, shown, pos, size, empty ? theme::kTextMuted : theme::kText, theme::kOutline, 0.0f);
    if (nameFocused_ && std::fmod(caret_, 1.0f) < 0.55f) {
        const float cx = pos.x + (shown.empty() ? 0.0f : ui::MeasureText(*ctx.font, shown, size).x) + ctx.S(3.0f);
        DrawRectangleRec({cx, pos.y + ctx.S(2.0f), ctx.S(3.0f), m.y - ctx.S(4.0f)}, theme::kGold);
    }
    char counter[16];
    std::snprintf(counter, sizeof(counter), "%d/%d", static_cast<int>(name_.size()), static_cast<int>(kMaxNameLength));
    const Vector2 cm = ui::MeasureText(*ctx.font, counter, ctx.S(16.0f));
    ui::DrawTextOutlined(*ctx.font, counter, {r.x + r.width - cm.x - ctx.S(16.0f), r.y + (r.height - cm.y) * 0.5f},
                         ctx.S(16.0f), theme::kTextMuted, theme::kOutline, 0.0f);
    if (!nameFocused_ && hovered) ctx.tooltip = "Click to type your name";
}

StarterSelect::Action StarterSelect::Draw(ui::Context& ctx, const InputManager& input) {
    if (starters_.empty()) return Action::Back;
    appear_ = std::min(1.0f, appear_ + ctx.dt * 3.0f);
    caret_ += ctx.dt;
    const int count = static_cast<int>(starters_.size());

    Action result = Action::None;
    if (nameFocused_) {
        HandleTyping();
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) result = Action::Confirm;
        if (IsKeyPressed(KEY_ESCAPE)) nameFocused_ = false;
    } else {
        if (input.IsPressed(elymon::Action::MenuLeft)) selected_ = (selected_ + count - 1) % count;
        if (input.IsPressed(elymon::Action::MenuRight)) selected_ = (selected_ + 1) % count;
        if (input.IsPressed(elymon::Action::MenuUp) || input.IsPressed(elymon::Action::MenuDown)) selected_ = (selected_ + 3) % count;
        if (input.IsPressed(elymon::Action::MenuConfirm)) result = Action::Confirm;
        if (input.IsPressed(elymon::Action::MenuBack)) result = Action::Back;
    }

    ui::DimScreen(ctx, 0.55f * appear_);
    const float W = static_cast<float>(ctx.screenWidth);
    const float slide = std::pow(1.0f - appear_, 3.0f) * ctx.S(30.0f);
    ui::DrawTextCentered(*ctx.titleFont, "Choose Your Starter Pet", {W * 0.5f, ctx.S(74.0f) - slide}, ctx.S(64.0f),
                         theme::kGold, theme::kOutline, ctx.S(4.0f));
    ui::DrawTextCentered(*ctx.font, "Your first companion follows you everywhere. More pets can be collected later.",
                         {W * 0.5f, ctx.S(128.0f) - slide}, ctx.S(22.0f), theme::kText, theme::kOutline, ctx.S(1.5f));

    for (int i = 0; i < count; ++i) DrawCard(ctx, i, CardRect(ctx, i));
    DrawDetails(ctx, {ctx.S(1040.0f), ctx.S(kTopY), ctx.S(800.0f), ctx.S(720.0f)});
    DrawNameBox(ctx, {ctx.S(kLeftX), ctx.S(732.0f), ctx.S(3.0f * kCardW + 2.0f * kCardGap), ctx.S(64.0f)});

    const float by = ctx.S(940.0f);
    const float bw = ctx.S(300.0f);
    const float bh = ctx.S(74.0f);
    if (ui::Button(ctx, {W * 0.5f - bw - ctx.S(16.0f), by, bw, bh}, "Back", buttons_[0], false)) result = Action::Back;
    const std::string label = "Select " + starters_[static_cast<std::size_t>(selected_)]->name;
    if (ui::Button(ctx, {W * 0.5f + ctx.S(16.0f), by, bw, bh}, label, buttons_[1], true)) result = Action::Confirm;
    return result;
}

}  // namespace elymon
