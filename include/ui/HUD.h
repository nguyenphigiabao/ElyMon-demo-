#pragma once

#include <array>
#include <string>
#include <unordered_map>

#include "core/AssetManager.h"
#include "core/GameTypes.h"
#include "ui/UI.h"
#include "world/Biome.h"

namespace elymon {

class GameSession;
class Pet;
struct SkillData;

struct HudInfo {
    int fps = 0;
    float frameMs = 0.0f;
    bool showFps = true;
    bool debug = false;
    bool showStats = false;  // inventory open (Tab): the statistics tables are part of it
    Biome biome = Biome::VerdantForest;
    float hintAlpha = 0.0f;  // controls reminder, fades out after a few seconds
    int propsDrawn = 0;
    int propsTotal = 0;
    int collisionTests = 0;
    int particles = 0;
    int depletedNodes = 0;
    float cameraZoom = 1.0f;
    bool rotationEnabled = true;     // Phase 4A biome rotation countdown
    std::string rotationDebug[3];    // F3 overlay: layout index / phase / region -> biome
};

class HUD {
public:
    // Keys 1-9 = inventory slots 0-8 (Phase 4C-1).
    static constexpr int kHotbarSlots = kHotbarSlotCount;

    void Init(const AssetManager& assets);
    void Draw(ui::Context& ctx, const GameSession& session, const HudInfo& info);

    // Layout helpers shared with input handling (clicks on the HUD never swing a tool).
    static Rectangle HotbarPanelRect(const ui::Context& ctx);
    static Rectangle HotbarSlotRect(const ui::Context& ctx, int slot);
    static int HotbarSlotAt(const ui::Context& ctx, Vector2 point);  // -1 when none
    static Rectangle SkillPanelRect(const ui::Context& ctx);
    static Rectangle SkillSlotRect(const ui::Context& ctx, int index);  // 0 = passive, 1-4 = Q, E, F, R
    static Rectangle SkillPlusRect(const ui::Context& ctx, SkillSlot slot);
    // Slot whose "+" button is under the point and can be upgraded right now, or -1.
    static int SkillPlusAt(const ui::Context& ctx, Vector2 point, const GameSession& session);
    static bool IsOverHud(const ui::Context& ctx, Vector2 point, bool hasPet);

private:
    void DrawPlayerPanel(ui::Context& ctx, const GameSession& session);
    void DrawResources(ui::Context& ctx, const GameSession& session, const HudInfo& info);
    void DrawExperienceBar(ui::Context& ctx, const GameSession& session);
    void DrawHotbar(ui::Context& ctx, const GameSession& session);
    void DrawPetPanel(ui::Context& ctx, const GameSession& session);
    void DrawSkillBar(ui::Context& ctx, const GameSession& session);
    void DrawSkillTooltip(ui::Context& ctx, const GameSession& session, int index);
    void DrawItemIcon(HeldItem item, int tier, Vector2 center, float size, Color tint) const;
    void DrawSkillIcon(const std::string& skillId, Vector2 center, float size, Color tint);
    void DrawPetPortrait(const Pet& pet, Vector2 center, float radius, float time);
    void DrawNotifications(ui::Context& ctx, const GameSession& session, float topY);
    void DrawControlsHint(ui::Context& ctx, float alpha);
    void DrawStats(ui::Context& ctx, const GameSession& session);
    void DrawDebug(ui::Context& ctx, const GameSession& session, const HudInfo& info);
    void DrawToolIcon(ToolKind kind, int tier, Vector2 center, float size, Color tint) const;

    const AssetManager* assets_ = nullptr;
    SpriteHandle portrait_ = kInvalidSprite;
    SpriteHandle hand_ = kInvalidSprite;
    std::array<SpriteHandle, 5> icons_{};
    std::array<std::array<SpriteHandle, kTierCount>, 3> tools_{};
    SpriteHandle fist_ = kInvalidSprite;
    SpriteHandle apple_ = kInvalidSprite;
    SpriteHandle feeder_ = kInvalidSprite;
    std::unordered_map<std::string, SpriteHandle> cache_;
    SpriteHandle Lookup(const std::string& id);
    std::array<float, kHotbarSlots> slotAnim_{};
    std::array<float, 5> skillFlash_{};
    std::array<int, 5> lastRank_{};
    std::array<float, 5> skillHover_{};     // eased 0..1 hover per slot (visual only)
    std::array<float, 5> readyFlash_{};     // 1 -> 0 when a cooldown has just finished
    std::array<float, 5> lastCooldown_{};
    int hoveredSkill_ = -1;
};

}  // namespace elymon
