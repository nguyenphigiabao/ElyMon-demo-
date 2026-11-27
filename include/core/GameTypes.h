#pragma once

#include <cstdint>
#include <string>

// Small shared gameplay types used by several systems.
namespace elymon {

constexpr int kTierCount = 5;  // Wooden, Stone, Iron, Golden, Diamond

// Craftable tools (+ bare hands). Indexes match data/equipment.json.
enum class ToolKind : std::uint8_t { Sword = 0, Axe = 1, Pickaxe = 2, Hands = 3, Count = 4 };
constexpr int kToolCount = static_cast<int>(ToolKind::Count);
inline int ToolIndex(ToolKind kind) { return static_cast<int>(kind); }

// Everything that can sit in the hotbar (keys 1-6). The first four are the tools.
enum class HeldItem : std::uint8_t { Sword = 0, Axe = 1, Pickaxe = 2, Hands = 3, Apple = 4, Feeder = 5, Count = 6 };
constexpr int kHotbarSlotCount = static_cast<int>(HeldItem::Count);

inline bool IsTool(HeldItem item) { return static_cast<int>(item) < kToolCount; }
inline ToolKind ToolOf(HeldItem item) { return IsTool(item) ? static_cast<ToolKind>(item) : ToolKind::Hands; }
inline HeldItem ItemOf(ToolKind kind) { return static_cast<HeldItem>(kind); }

enum class ResourceType : std::uint8_t { Wood, Stone };

inline const char* ResourceName(ResourceType type) { return type == ResourceType::Wood ? "Wood" : "Stone"; }

// Everything the player carries (GAME_DESIGN.md sections 6, 18 and Design Update 1).
struct Inventory {
    int wood = 0;
    int stone = 0;
    int gold = 0;
    int elementalShards = 0;
    int bossCores = 0;
    int apples = 0;

    int& Of(ResourceType type) { return type == ResourceType::Wood ? wood : stone; }
    int Of(ResourceType type) const { return type == ResourceType::Wood ? wood : stone; }
};

// Six basic elements and their mythical counterparts (GAME_DESIGN.md section 10).
enum class Element : std::uint8_t {
    Fire, Ice, Water, Earth, Lightning, Poison,
    Magma, Glacial, Tidal, Quake, Thunder, Blight,
    Neutral,
    Count
};

const char* ElementName(Element element);
Element ElementFromName(const std::string& name);  // Neutral when unknown

// Pet skill slots. R is the Ultimate.
enum class SkillSlot : std::uint8_t { Q = 0, E = 1, F = 2, R = 3, Count = 4 };
constexpr int kSkillSlotCount = static_cast<int>(SkillSlot::Count);
inline const char* SkillSlotKey(SkillSlot slot) {
    switch (slot) {
        case SkillSlot::Q: return "Q";
        case SkillSlot::E: return "E";
        case SkillSlot::F: return "F";
        case SkillSlot::R: return "R";
        default: return "?";
    }
}

}  // namespace elymon
