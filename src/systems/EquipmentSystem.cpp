#include "systems/EquipmentSystem.h"

#include <algorithm>

namespace elymon {

void EquipmentSystem::Init(const EquipmentConfig& config) {
    config_ = config;
    Reset();
}

void EquipmentSystem::Reset() {
    owned_.fill(false);
    owned_[static_cast<std::size_t>(ToolKind::Hands)] = true;
    selectedItem_ = HeldItem::Hands;
}

bool EquipmentSystem::Owns(ToolKind kind) const {
    if (kind == ToolKind::Hands) return true;
    if (kind == ToolKind::Count) return false;
    return owned_[static_cast<std::size_t>(kind)];
}

void EquipmentSystem::SetOwned(ToolKind kind, bool owned) {
    if (kind == ToolKind::Hands || kind == ToolKind::Count) return;
    owned_[static_cast<std::size_t>(kind)] = owned;
    if (!owned && selectedItem_ == ItemOf(kind)) selectedItem_ = HeldItem::Hands;
}

bool EquipmentSystem::HasAnyCraftedTool() const {
    return Owns(ToolKind::Sword) || Owns(ToolKind::Axe) || Owns(ToolKind::Pickaxe);
}

bool EquipmentSystem::Select(ToolKind kind) { return SelectItem(ItemOf(kind)); }

void EquipmentSystem::SyncOwnership(const Inventory& inventory) {
    for (ToolKind kind : {ToolKind::Sword, ToolKind::Axe, ToolKind::Pickaxe}) {
        owned_[static_cast<std::size_t>(kind)] = inventory.Count(ToolItem(kind)) > 0;
    }
}

bool EquipmentSystem::OwnsItem(HeldItem item) const {
    if (item == HeldItem::Apple || item == HeldItem::Feeder || item == HeldItem::Hands || item == HeldItem::Bow ||
        item == HeldItem::Food) {
        return true;
    }
    if (item == HeldItem::Count) return false;
    return Owns(ToolOf(item));
}

bool EquipmentSystem::SelectItem(HeldItem item) {
    if (!OwnsItem(item)) return false;
    selectedItem_ = item;
    return true;
}

int EquipmentSystem::TierIndexForLevel(int level) const {
    int index = 0;
    for (int i = 0; i < kTierCount; ++i) {
        if (level >= config_.tiers[static_cast<std::size_t>(i)].minLevel) index = i;
    }
    return index;
}

const TierConfig& EquipmentSystem::Tier(int index) const {
    return config_.tiers[static_cast<std::size_t>(std::clamp(index, 0, kTierCount - 1))];
}

std::string EquipmentSystem::ToolName(ToolKind kind, int level) const {
    const ToolConfig& tool = config_.Tool(kind);
    if (kind == ToolKind::Hands) return tool.name;
    return Tier(TierIndexForLevel(level)).name + " " + tool.name;
}

ToolStats EquipmentSystem::Stats(ToolKind kind, int level) const {
    const ToolConfig& tool = config_.Tool(kind);
    ToolStats stats;
    stats.tier = kind == ToolKind::Hands ? 0 : TierIndexForLevel(level);
    const std::size_t t = static_cast<std::size_t>(stats.tier);
    stats.damage = tool.damage[t];
    stats.woodGathering = tool.woodGathering[t];
    stats.stoneGathering = tool.stoneGathering[t];
    stats.swingsPerSecond = tool.swingsPerSecond;
    stats.reach = tool.reach;
    stats.hitRadius = tool.hitRadius;
    stats.impactTime = tool.impactTime;
    return stats;
}

bool EquipmentSystem::CanCraft(ToolKind kind, const Inventory& inventory) const {
    if (kind == ToolKind::Hands || kind == ToolKind::Count || Owns(kind)) return false;
    const int cost = config_.Tool(kind).recipeWood;
    return cost > 0 && inventory.Count(ItemId::Wood) >= cost;
}

CraftResult EquipmentSystem::Craft(ToolKind kind, Inventory& inventory) {
    if (kind == ToolKind::Hands || kind == ToolKind::Count || config_.Tool(kind).recipeWood <= 0) {
        return CraftResult::NotCraftable;
    }
    if (Owns(kind)) return CraftResult::AlreadyOwned;
    const int cost = config_.Tool(kind).recipeWood;
    if (inventory.Count(ItemId::Wood) < cost) return CraftResult::NotEnoughWood;
    if (inventory.SpaceFor(ToolItem(kind)) < 1) return CraftResult::NoSpace;

    inventory.Remove(ItemId::Wood, cost);
    inventory.Add(ToolItem(kind), 1);  // Phase 4C-1: the tool is an inventory item (home slot 1-3)
    owned_[static_cast<std::size_t>(kind)] = true;
    selectedItem_ = ItemOf(kind);  // a freshly crafted tool goes straight into the hands
    return CraftResult::Crafted;
}

}  // namespace elymon
