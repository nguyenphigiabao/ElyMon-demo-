#pragma once

#include <array>
#include <string>

#include "core/Config.h"
#include "core/GameTypes.h"

namespace elymon {

// Effective numbers for a tool at the player's current level.
struct ToolStats {
    int tier = 0;
    float damage = 0.0f;
    float woodGathering = 0.0f;
    float stoneGathering = 0.0f;
    float swingsPerSecond = 1.0f;
    float reach = 30.0f;
    float hitRadius = 30.0f;
    float impactTime = 0.5f;

    float Gathering(ResourceType type) const { return type == ResourceType::Wood ? woodGathering : stoneGathering; }
};

enum class CraftResult { Crafted, AlreadyOwned, NotEnoughWood, NotCraftable, NotEnoughStone, LevelTooLow, NoSpace };

// Tool ownership, selection, crafting and automatic tier upgrades (GAME_DESIGN.md section 7).
// Only tools the player has crafted exist; levelling up never hands out a free tool.
class EquipmentSystem {
public:
    void Init(const EquipmentConfig& config);
    void Reset();  // new run: bare hands only

    const EquipmentConfig& Config() const { return config_; }

    bool Owns(ToolKind kind) const;
    void SetOwned(ToolKind kind, bool owned);
    bool HasAnyCraftedTool() const;

    // The tool in hand (Bare Hands while holding an Apple or the Apple Crossbow).
    ToolKind Selected() const { return ToolOf(selectedItem_); }
    HeldItem SelectedItem() const { return selectedItem_; }
    bool Select(ToolKind kind);       // false when the tool is not owned
    bool SelectItem(HeldItem item);   // Apple and Apple Crossbow are always available
    bool OwnsItem(HeldItem item) const;
    // Phase 4C-1: what is in hand follows the selected hotbar slot (GameSession decides).
    void SetHeld(HeldItem item) { selectedItem_ = item; }
    // Tools are inventory items: owned while one sits in the inventory.
    void SyncOwnership(const Inventory& inventory);

    int TierIndexForLevel(int level) const;
    const TierConfig& Tier(int index) const;
    std::string ToolName(ToolKind kind, int level) const;  // e.g. "Stone Axe", "Bare Hands"
    ToolStats Stats(ToolKind kind, int level) const;

    bool CanCraft(ToolKind kind, const Inventory& inventory) const;
    CraftResult Craft(ToolKind kind, Inventory& inventory);

private:
    EquipmentConfig config_ = EquipmentConfig::Defaults();
    std::array<bool, kToolCount> owned_{};
    HeldItem selectedItem_ = HeldItem::Hands;
};

}  // namespace elymon
