#pragma once

#include "core/AssetManager.h"
#include "raylib.h"
#include "ui/UI.h"

namespace elymon::ui {

// Everything needed to draw one skill slot of the pet skill bar (Phase 3.5H-C).
// Pure presentation: the HUD fills it from the game session, the Graphics Preview fills it
// with fixed values to show every state side by side.
struct SkillSlotView {
    Rectangle rect{};                // slot bounds in screen pixels (before the hover lift)
    bool round = false;              // passive slot
    const Sprite* icon = nullptr;
    bool iconFillsTexture = true;    // SVG icons; procedural fallbacks have a 10% margin
    Color accent{255, 160, 80, 255}; // element accent (cooldown edge, ready flash, hover glow)
    const char* key = nullptr;       // "Q", "E", "F", "R"; nullptr for the passive
    int rank = 0;
    int maxRank = 0;                 // 0 hides the rank pips
    bool learned = true;
    bool locked = false;             // pet without an Ultimate in its data
    bool casting = false;            // this Ultimate is charging right now
    float castProgress = 0.0f;       // 0..1 while casting
    bool blocked = false;            // another skill is charging: this one is refused
    bool aiming = false;             // skill indicator held
    bool knockedOut = false;
    float hover = 0.0f;              // 0..1, eased by the caller
    float cooldown = 0.0f;           // seconds left
    float cooldownTotal = 0.0f;
    float rankFlash = 0.0f;          // 1 -> 0 after a rank up
    float readyFlash = 0.0f;         // 1 -> 0 when the cooldown has just finished
    int unlockLevel = 0;             // unlearned slot waiting for a level: shows "Lv N"
};

void DrawSkillSlot(Context& ctx, const SkillSlotView& view);

// Gold "+" coin that spends a Skill Point (drawn on top of the slot's corner).
void DrawSkillPlusButton(Context& ctx, Rectangle rect, bool hot);

// Draws an icon sprite into `dst`, optionally desaturated (0..1) and darkened (brightness 0..1).
void DrawSkillIconSprite(const Sprite& icon, Rectangle dst, bool fillsTexture, float desaturate, float brightness);

}  // namespace elymon::ui
