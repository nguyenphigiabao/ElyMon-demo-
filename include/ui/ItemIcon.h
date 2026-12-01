#pragma once

#include "core/AssetManager.h"
#include "core/GameTypes.h"
#include "raylib.h"

namespace elymon {

// Phase 4C-1: one place that knows which sprite shows an item (tools by tier, apple, crossbow,
// resource icons, the new item icons). `size` = slot size in pixels.
void DrawItemIcon(const AssetManager& assets, ItemId id, int tier, Vector2 center, float size, Color tint);
// Short label under a hotbar slot.
const char* ItemShortName(ItemId id);

}  // namespace elymon
