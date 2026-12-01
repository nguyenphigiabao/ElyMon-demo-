#pragma once

#include <array>
#include <cstdint>
#include <string>

// Phase 4C-1: items, stacks and the player's 33-slot inventory (PHASE_4_PLAN section 6).
// Slots 0-8 are the hotbar (keys 1-9), slots 9-32 the backpack: one container, never two copies.
// Gold is a separate balance (not an item).
namespace elymon {

enum class ItemId : std::uint8_t {
    None = 0,
    Wood, Stone, Apple, ElementalShard, BossCore,
    Sword, Axe, Pickaxe, AppleCrossbow, Bow, Arrow,
    Meat, Hide, Fang, Feather, Silk, Chitin, Shell, Ember,
    Count
};
constexpr int kItemCount = static_cast<int>(ItemId::Count);

enum class ItemCategory : std::uint8_t { Tool, Weapon, Consumable, Resource, Material, Special };
const char* ItemCategoryName(ItemCategory category);

// Built-in description of every item; data/items.json may override names, texts and stack sizes.
struct ItemInfo {
    std::string key;          // "wood", "meat"... (data files and saves)
    std::string name;
    std::string description;
    ItemCategory category = ItemCategory::Material;
    int stack = 99;           // largest stack in one slot
    int homeSlot = -1;        // hotbar slot it returns to when that slot is free (-1 = none)
    bool hotbarFirst = false; // new stacks prefer the hotbar (tools, weapons, food)
};
const ItemInfo& GetItemInfo(ItemId id);
ItemInfo& MutableItemInfo(ItemId id);
ItemId ItemFromKey(const std::string& key);  // ItemId::None when unknown
// Loads data/items.json over the built-in table. Returns false (and keeps the defaults) on error.
bool LoadItemTable(const std::string& path, std::string* error = nullptr);

struct ItemStack {
    ItemId id = ItemId::None;
    int count = 0;
    bool Empty() const { return id == ItemId::None || count <= 0; }
};

class Inventory {
public:
    static constexpr int kSlots = 33;
    static constexpr int kHotbar = 9;

    int gold = 0;

    ItemStack& Slot(int index) { return slots_[static_cast<std::size_t>(index)]; }
    const ItemStack& Slot(int index) const { return slots_[static_cast<std::size_t>(index)]; }
    static bool IsHotbar(int index) { return index >= 0 && index < kHotbar; }

    int Count(ItemId id) const;
    bool Has(ItemId id, int amount = 1) const { return Count(id) >= amount; }
    // Adds what fits: tops up existing stacks, then the item's home slot, then free slots (hotbar first
    // for tools, weapons and food, backpack first for materials). Returns what did NOT fit.
    int Add(ItemId id, int amount);
    int SpaceFor(ItemId id) const;
    // Removes up to `amount` (backpack stacks first, so the hotbar keeps what is in hand). Returns removed.
    int Remove(ItemId id, int amount);
    void Set(ItemId id, int amount);  // tests / dev: exactly this many (Remove all, then Add)
    void Clear();
    bool Full() const;

    // Inventory screen operations.
    // Moves `from` onto `to`: merges the same item (up to the stack size), otherwise swaps.
    void Move(int from, int to);
    // Shift-click: hotbar <-> backpack (tops up stacks first, then the first free slot). Returns true if anything moved.
    bool QuickMove(int from);
    // Right click: half of the stack (rounded down) to a free slot of the same part (hotbar / backpack),
    // or of the other part when that one is full. Returns the new slot or -1.
    int Split(int from);
    // Backpack only: merges stacks and orders them by category, then item.
    void SortBackpack();

private:
    int FreeSlot(bool hotbarFirst) const;
    std::array<ItemStack, kSlots> slots_{};
};

// Shared stack operations reused by both Player Inventory and Storage Chests (Phase 4C-2).
namespace items {
void MoveSlot(ItemStack* fromSlots, int fromCount, int from, ItemStack* toSlots, int toCount, int to);
bool QuickTransferTo(ItemStack* fromSlots, int fromCount, int from, ItemStack* toSlots, int toBegin, int toEnd);
int SplitSlot(ItemStack* slots, int count, int from, int firstBegin, int firstEnd, int secondBegin = 0, int secondEnd = 0);
void SortSlotRange(ItemStack* slots, int begin, int end);
}  // namespace items

}  // namespace elymon
