#include "core/Inventory.h"

#include <algorithm>
#include <fstream>
#include <vector>

#include <nlohmann/json.hpp>

namespace elymon {

namespace {

std::array<ItemInfo, kItemCount>& Table() {
    static std::array<ItemInfo, kItemCount> table = [] {
        std::array<ItemInfo, kItemCount> t{};
        auto set = [&t](ItemId id, const char* key, const char* name, const char* text, ItemCategory cat, int stack,
                        int home = -1, bool hotbarFirst = false) {
            ItemInfo& i = t[static_cast<std::size_t>(id)];
            i.key = key;
            i.name = name;
            i.description = text;
            i.category = cat;
            i.stack = stack;
            i.homeSlot = home;
            i.hotbarFirst = hotbarFirst;
        };
        set(ItemId::None, "none", "", "", ItemCategory::Special, 0);
        set(ItemId::Wood, "wood", "Wood", "Building and crafting material. Chop trees and logs.", ItemCategory::Resource, 999);
        set(ItemId::Stone, "stone", "Stone", "Building and crafting material. Mine rocks with a Pickaxe.", ItemCategory::Resource, 999);
        set(ItemId::Apple, "apple", "Apple", "Eat to heal, or shoot it to your pet with the Apple Crossbow.", ItemCategory::Consumable,
            999, 4, true);
        set(ItemId::ElementalShard, "elemental_shard", "Elemental Shard", "A rare crystal of elemental power.", ItemCategory::Special, 99);
        set(ItemId::BossCore, "boss_core", "Boss Core", "The heart of a defeated biome boss.", ItemCategory::Special, 99);
        set(ItemId::Sword, "sword", "Sword", "Your weapon. Upgrades with your level.", ItemCategory::Weapon, 1, 0, true);
        set(ItemId::Axe, "axe", "Axe", "Chops trees and logs faster. Upgrades with your level.", ItemCategory::Tool, 1, 1, true);
        set(ItemId::Pickaxe, "pickaxe", "Pickaxe", "Mines stone. Upgrades with your level.", ItemCategory::Tool, 1, 2, true);
        set(ItemId::AppleCrossbow, "apple_crossbow", "Apple Crossbow", "Shoots an Apple to your pet: heals it and gives Pet EXP.",
            ItemCategory::Tool, 1, 5, true);
        set(ItemId::Bow, "bow", "Bow", "Hold to draw, release to shoot an Arrow. A full draw hits hardest.", ItemCategory::Weapon, 1, 6, true);
        set(ItemId::Arrow, "arrow", "Arrow", "Ammunition for the Bow.", ItemCategory::Weapon, 99, -1, false);
        set(ItemId::Meat, "meat", "Meat", "Eat to heal. Wild animals may like it too.", ItemCategory::Consumable, 50, -1, true);
        set(ItemId::Hide, "hide", "Hide", "Tough animal hide. A crafting material.", ItemCategory::Material, 99);
        set(ItemId::Fang, "fang", "Fang", "A sharp fang from a predator.", ItemCategory::Material, 99);
        set(ItemId::Feather, "feather", "Feather", "A soft feather.", ItemCategory::Material, 99);
        set(ItemId::Silk, "silk", "Silk", "Strong spider silk.", ItemCategory::Material, 99);
        set(ItemId::Chitin, "chitin", "Chitin", "Hard plates from armoured creatures.", ItemCategory::Material, 99);
        set(ItemId::Shell, "shell", "Shell", "A smooth shell from the coast.", ItemCategory::Material, 99);
        set(ItemId::Ember, "ember", "Ember", "A warm glowing stone from Inferno creatures.", ItemCategory::Material, 99);
        return t;
    }();
    return table;
}

int CategoryOrder(ItemCategory c) {
    switch (c) {
        case ItemCategory::Weapon: return 0;
        case ItemCategory::Tool: return 1;
        case ItemCategory::Consumable: return 2;
        case ItemCategory::Resource: return 3;
        case ItemCategory::Material: return 4;
        case ItemCategory::Special: return 5;
    }
    return 6;
}

}  // namespace

const char* ItemCategoryName(ItemCategory category) {
    switch (category) {
        case ItemCategory::Tool: return "Tool";
        case ItemCategory::Weapon: return "Weapon";
        case ItemCategory::Consumable: return "Food";
        case ItemCategory::Resource: return "Resource";
        case ItemCategory::Material: return "Material";
        case ItemCategory::Special: return "Special";
    }
    return "";
}

const ItemInfo& GetItemInfo(ItemId id) {
    const std::size_t i = static_cast<std::size_t>(id) < static_cast<std::size_t>(kItemCount) ? static_cast<std::size_t>(id) : 0;
    return Table()[i];
}

ItemInfo& MutableItemInfo(ItemId id) {
    const std::size_t i = static_cast<std::size_t>(id) < static_cast<std::size_t>(kItemCount) ? static_cast<std::size_t>(id) : 0;
    return Table()[i];
}

ItemId ItemFromKey(const std::string& key) {
    for (int i = 1; i < kItemCount; ++i) {
        if (Table()[static_cast<std::size_t>(i)].key == key) return static_cast<ItemId>(i);
    }
    return ItemId::None;
}

bool LoadItemTable(const std::string& path, std::string* error) {
    using json = nlohmann::json;
    std::ifstream file(path);
    if (!file) {
        if (error != nullptr) *error = "Could not open " + path;
        return false;
    }
    json root;
    try {
        file >> root;
    } catch (const json::exception& e) {
        if (error != nullptr) *error = path + ": " + e.what();
        return false;
    }
    if (!root.contains("items") || !root.at("items").is_array()) return false;
    for (const json& n : root.at("items")) {
        if (!n.contains("id") || !n.at("id").is_string()) continue;
        const ItemId id = ItemFromKey(n.at("id").get<std::string>());
        if (id == ItemId::None) continue;  // unknown ids are ignored (code decides which items exist)
        ItemInfo& info = MutableItemInfo(id);
        if (n.contains("name") && n.at("name").is_string()) info.name = n.at("name").get<std::string>();
        if (n.contains("description") && n.at("description").is_string()) info.description = n.at("description").get<std::string>();
        if (n.contains("stack") && n.at("stack").is_number_integer()) info.stack = std::clamp(n.at("stack").get<int>(), 1, 9999);
    }
    return true;
}

// ---------------------------------------------------------------------------------------------
// Inventory
// ---------------------------------------------------------------------------------------------
int Inventory::Count(ItemId id) const {
    int n = 0;
    for (const ItemStack& s : slots_) n += (s.id == id && s.count > 0) ? s.count : 0;
    return n;
}

int Inventory::FreeSlot(bool hotbarFirst) const {
    if (hotbarFirst) {
        // Hotbar slots 7-8 and 3 first (0-2 and 4-6 are home slots of starter items, kept free if possible).
        for (int i : {7, 8, 3}) {
            if (slots_[static_cast<std::size_t>(i)].Empty()) return i;
        }
        for (int i = kHotbar; i < kSlots; ++i) {
            if (slots_[static_cast<std::size_t>(i)].Empty()) return i;
        }
        for (int i = 0; i < kHotbar; ++i) {
            if (slots_[static_cast<std::size_t>(i)].Empty()) return i;
        }
        return -1;
    }
    for (int i = kHotbar; i < kSlots; ++i) {
        if (slots_[static_cast<std::size_t>(i)].Empty()) return i;
    }
    for (int i : {7, 8, 3, 6, 4, 5, 2, 1, 0}) {
        if (slots_[static_cast<std::size_t>(i)].Empty()) return i;
    }
    return -1;
}

int Inventory::Add(ItemId id, int amount) {
    if (id == ItemId::None || amount <= 0) return 0;
    const ItemInfo& info = GetItemInfo(id);
    const int stack = std::max(1, info.stack);
    // 1) top up existing stacks (hotbar first, so food keeps landing in the hand slot)
    for (ItemStack& s : slots_) {
        if (amount <= 0) break;
        if (s.id != id || s.count <= 0 || s.count >= stack) continue;
        const int take = std::min(amount, stack - s.count);
        s.count += take;
        amount -= take;
    }
    // 2) the item's home slot, 3) free slots
    while (amount > 0) {
        int slot = -1;
        if (info.homeSlot >= 0 && slots_[static_cast<std::size_t>(info.homeSlot)].Empty()) slot = info.homeSlot;
        if (slot < 0) slot = FreeSlot(info.hotbarFirst);
        if (slot < 0) break;
        ItemStack& s = slots_[static_cast<std::size_t>(slot)];
        s.id = id;
        s.count = std::min(amount, stack);
        amount -= s.count;
    }
    return amount;
}

int Inventory::SpaceFor(ItemId id) const {
    if (id == ItemId::None) return 0;
    const int stack = std::max(1, GetItemInfo(id).stack);
    int space = 0;
    for (const ItemStack& s : slots_) {
        if (s.Empty()) space += stack;
        else if (s.id == id) space += std::max(0, stack - s.count);
    }
    return space;
}

int Inventory::Remove(ItemId id, int amount) {
    int removed = 0;
    for (int i = kSlots - 1; i >= 0 && removed < amount; --i) {
        ItemStack& s = slots_[static_cast<std::size_t>(i)];
        if (s.id != id || s.count <= 0) continue;
        const int take = std::min(amount - removed, s.count);
        s.count -= take;
        removed += take;
        if (s.count <= 0) s = ItemStack{};
    }
    return removed;
}

void Inventory::Set(ItemId id, int amount) {
    Remove(id, Count(id));
    Add(id, amount);
}

void Inventory::Clear() {
    slots_.fill(ItemStack{});
    gold = 0;
}

bool Inventory::Full() const {
    for (const ItemStack& s : slots_) {
        if (s.Empty()) return false;
    }
    return true;
}

void Inventory::Move(int from, int to) {
    items::MoveSlot(slots_.data(), kSlots, from, slots_.data(), kSlots, to);
}

bool Inventory::QuickMove(int from) {
    if (from < 0 || from >= kSlots) return false;
    const bool toHotbar = !IsHotbar(from);
    return items::QuickTransferTo(slots_.data(), kSlots, from, slots_.data(), toHotbar ? 0 : kHotbar,
                                  toHotbar ? kHotbar : kSlots);
}

int Inventory::Split(int from) {
    const int firstBegin = IsHotbar(from) ? 0 : kHotbar;
    const int firstEnd = IsHotbar(from) ? kHotbar : kSlots;
    const int secondBegin = IsHotbar(from) ? kHotbar : 0;
    const int secondEnd = IsHotbar(from) ? kSlots : kHotbar;
    return items::SplitSlot(slots_.data(), kSlots, from, firstBegin, firstEnd, secondBegin, secondEnd);
}

void Inventory::SortBackpack() { items::SortSlotRange(slots_.data(), kHotbar, kSlots); }

namespace items {

void MoveSlot(ItemStack* fromSlots, int fromCount, int from, ItemStack* toSlots, int toCount, int to) {
    if (fromSlots == nullptr || toSlots == nullptr) return;
    if (from < 0 || from >= fromCount || to < 0 || to >= toCount) return;
    if (fromSlots == toSlots && from == to) return;
    ItemStack& a = fromSlots[from];
    ItemStack& b = toSlots[to];
    if (a.Empty()) return;
    if (b.id == a.id && !b.Empty()) {
        const int stack = std::max(1, GetItemInfo(a.id).stack);
        const int take = std::min(a.count, stack - b.count);
        if (take > 0) {
            b.count += take;
            a.count -= take;
            if (a.count <= 0) a = ItemStack{};
            return;
        }
    }
    std::swap(a, b);
}

bool QuickTransferTo(ItemStack* fromSlots, int fromCount, int from, ItemStack* toSlots, int toBegin, int toEnd) {
    if (fromSlots == nullptr || toSlots == nullptr || from < 0 || from >= fromCount || toBegin >= toEnd) return false;
    ItemStack& a = fromSlots[from];
    if (a.Empty()) return false;
    const int stack = std::max(1, GetItemInfo(a.id).stack);
    const int before = a.count;
    for (int i = toBegin; i < toEnd && a.count > 0; ++i) {
        ItemStack& b = toSlots[i];
        if (b.id != a.id || b.Empty() || b.count >= stack) continue;
        const int take = std::min(a.count, stack - b.count);
        b.count += take;
        a.count -= take;
    }
    for (int i = toBegin; i < toEnd && a.count > 0; ++i) {
        ItemStack& b = toSlots[i];
        if (!b.Empty()) continue;
        const int put = std::min(a.count, stack);
        b.id = a.id;
        b.count = put;
        a.count -= put;
    }
    const bool moved = a.count <= 0 || a.count != before;
    if (a.count <= 0) a = ItemStack{};
    return moved;
}

int SplitSlot(ItemStack* slots, int count, int from, int firstBegin, int firstEnd, int secondBegin, int secondEnd) {
    if (slots == nullptr || from < 0 || from >= count) return -1;
    ItemStack& a = slots[from];
    if (a.Empty() || a.count < 2) return -1;
    auto freeIn = [&](int begin, int end) {
        for (int i = std::max(0, begin); i < std::min(count, end); ++i) {
            if (slots[i].Empty()) return i;
        }
        return -1;
    };
    int to = freeIn(firstBegin, firstEnd);
    if (to < 0) to = freeIn(secondBegin, secondEnd);
    if (to < 0) return -1;
    const int half = a.count / 2;
    slots[to] = ItemStack{a.id, half};
    a.count -= half;
    return to;
}

void SortSlotRange(ItemStack* slots, int begin, int end) {
    if (slots == nullptr || begin >= end) return;
    std::array<int, kItemCount> totals{};
    for (int i = begin; i < end; ++i) {
        ItemStack& s = slots[i];
        if (!s.Empty()) totals[static_cast<std::size_t>(s.id)] += s.count;
        s = ItemStack{};
    }
    std::vector<ItemId> order;
    for (int i = 1; i < kItemCount; ++i) {
        if (totals[static_cast<std::size_t>(i)] > 0) order.push_back(static_cast<ItemId>(i));
    }
    std::stable_sort(order.begin(), order.end(), [](ItemId a, ItemId b) {
        const int ca = CategoryOrder(GetItemInfo(a).category), cb = CategoryOrder(GetItemInfo(b).category);
        return ca != cb ? ca < cb : static_cast<int>(a) < static_cast<int>(b);
    });
    int slot = begin;
    for (ItemId id : order) {
        int left = totals[static_cast<std::size_t>(id)];
        const int stack = std::max(1, GetItemInfo(id).stack);
        while (left > 0 && slot < end) {
            ItemStack& s = slots[slot++];
            s.id = id;
            s.count = std::min(left, stack);
            left -= s.count;
        }
    }
}

}  // namespace items

}  // namespace elymon
