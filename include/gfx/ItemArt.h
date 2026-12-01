#pragma once

#include <string>

#include "core/AssetManager.h"
#include "core/Inventory.h"

namespace elymon {

namespace sprites {
inline constexpr const char* kLootBag = "world/loot_bag";
}

// Phase 4C-1: icons of the new items ("items/<key>") and the loot bag world sprite.
std::string ItemSpriteId(ItemId id);
void RegisterItemArt(AssetManager& assets);

}  // namespace elymon
