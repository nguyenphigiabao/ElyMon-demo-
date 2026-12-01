#include "ui/ItemIcon.h"

#include <algorithm>
#include <string>
#include <unordered_map>

#include "gfx/ItemArt.h"
#include "gfx/PetArt.h"
#include "gfx/ProceduralArt.h"
#include "render/SpriteDraw.h"

namespace elymon {

namespace {
SpriteHandle Find(const AssetManager& assets, const std::string& id) {
    static std::unordered_map<std::string, SpriteHandle> cache;
    static const AssetManager* owner = nullptr;
    if (owner != &assets) {
        cache.clear();
        owner = &assets;
    }
    auto it = cache.find(id);
    if (it != cache.end()) return it->second;
    const SpriteHandle h = assets.Has(id) ? assets.Find(id) : kInvalidSprite;
    cache.emplace(id, h);
    return h;
}
}  // namespace

void DrawItemIcon(const AssetManager& assets, ItemId id, int tier, Vector2 center, float size, Color tint) {
    auto draw = [&](const std::string& sprite, float scale, float rotation) {
        const SpriteHandle h = Find(assets, sprite);
        if (h != kInvalidSprite) DrawSpriteCentered(assets.Get(h), center, size * scale, rotation, tint);
    };
    switch (id) {
        case ItemId::Sword: draw(sprites::ToolSpriteId(ToolKind::Sword, std::clamp(tier, 0, kTierCount - 1)), 0.36f, -45.0f); break;
        case ItemId::Axe: draw(sprites::ToolSpriteId(ToolKind::Axe, std::clamp(tier, 0, kTierCount - 1)), 0.36f, -45.0f); break;
        case ItemId::Pickaxe: draw(sprites::ToolSpriteId(ToolKind::Pickaxe, std::clamp(tier, 0, kTierCount - 1)), 0.36f, -45.0f); break;
        case ItemId::Apple: draw(sprites::kApple, 0.3f, 0.0f); break;
        case ItemId::AppleCrossbow: draw(sprites::kFeeder, 0.27f, -40.0f); break;
        case ItemId::Wood: draw(sprites::kIconWood, 0.3f, 0.0f); break;
        case ItemId::Stone: draw(sprites::kIconStone, 0.3f, 0.0f); break;
        case ItemId::ElementalShard: draw(sprites::kIconShard, 0.3f, 0.0f); break;
        case ItemId::BossCore: draw(sprites::kIconCore, 0.3f, 0.0f); break;
        case ItemId::None:
        case ItemId::Count: break;
        default: draw(ItemSpriteId(id), 0.34f, 0.0f); break;
    }
}

const char* ItemShortName(ItemId id) {
    switch (id) {
        case ItemId::AppleCrossbow: return "Feeder";
        case ItemId::ElementalShard: return "Shard";
        case ItemId::BossCore: return "Core";
        case ItemId::None:
        case ItemId::Count: return "";
        default: return GetItemInfo(id).name.c_str();
    }
}

}  // namespace elymon
