#pragma once

#include <array>
#include <string>

#include "core/Inventory.h"
#include "raylib.h"

namespace elymon {

enum class BuildingKind { Spike = 0, Wall, Windmill, Chest, Count };
inline constexpr int kBuildingKindCount = static_cast<int>(BuildingKind::Count);
inline constexpr int kMaxChestSlots = 16;

struct BuildingSelectionBox {
    float offsetX = 0.0f;
    float offsetY = 0.0f;
    float width = 56.0f;
    float height = 44.0f;
};

struct BuildingSpec {
    std::string id;
    std::string name;
    std::string description;
    int wood = 0;
    int stone = 0;
    int gold = 0;
    int hp = 100;
    int limit = 1;
    float radius = 26.0f;
    bool solid = true;
    BuildingSelectionBox selectionBox{};
    // Spike Block gameplay properties
    float damage = 0.0f;
    float hitCooldown = 0.8f;
    float knockback = 0.0f;
    float triggerPadding = 4.0f;
    // Windmill production properties
    float productionInterval = 60.0f;
    int goldPerCycle = 0;
    // Storage Chest properties
    int storageSlots = 0;
};

struct BuildingPlacementConfig {
    float maxRange = 390.0f;
    float snapGrid = 8.0f;
    float chestInteractRange = 112.0f;
    float landmarkClearance = 220.0f;
    float spawnClearPadding = 8.0f;
    float protectedPadding = 12.0f;
    float refundRatio = 0.5f;
};

struct BuildingsConfig {
    int version = 1;
    BuildingPlacementConfig placement{};
    std::array<BuildingSpec, kBuildingKindCount> specs{};

    const BuildingSpec& Spec(BuildingKind kind) const {
        const int idx = static_cast<int>(kind);
        return specs[(idx >= 0 && idx < kBuildingKindCount) ? static_cast<std::size_t>(idx) : 0];
    }

    static BuildingsConfig Defaults() {
        BuildingsConfig c;
        c.specs[static_cast<int>(BuildingKind::Spike)] = {
            "spike_block", "Spike Block", "Damages nearby wildlife",
            20, 10, 0, 300, 30, 26.0f, false, {0.0f, -8.0f, 54.0f, 44.0f},
            20.0f, 0.8f, 85.0f, 4.0f, 60.0f, 0, 0};
        c.specs[static_cast<int>(BuildingKind::Wall)] = {
            "wooden_wall", "Wooden Wall", "Blocks movement",
            15, 0, 0, 400, 80, 30.0f, true, {0.0f, -15.0f, 64.0f, 58.0f},
            0.0f, 0.8f, 0.0f, 0.0f, 60.0f, 0, 0};
        c.specs[static_cast<int>(BuildingKind::Windmill)] = {
            "windmill", "Windmill", "+6 Gold per minute",
            60, 40, 20, 250, 4, 36.0f, true, {0.0f, -31.0f, 76.0f, 92.0f},
            0.0f, 0.8f, 0.0f, 0.0f, 60.0f, 6, 0};
        c.specs[static_cast<int>(BuildingKind::Chest)] = {
            "storage_chest", "Storage Chest", "Stores 16 stacks",
            40, 10, 0, 200, 10, 26.0f, true, {0.0f, -7.0f, 56.0f, 44.0f},
            0.0f, 0.8f, 0.0f, 0.0f, 60.0f, 0, kMaxChestSlots};
        return c;
    }
};

struct Building {
    int id = 0;
    BuildingKind kind = BuildingKind::Spike;
    Vector2 position{0.0f, 0.0f};
    float hp = 0.0f;
    float millSeconds = 0.0f;
    std::array<ItemStack, kMaxChestSlots> contents{};
};

inline Rectangle BuildingSelectionRect(const Building& b, const BuildingSpec& spec) {
    const float w = spec.selectionBox.width;
    const float h = spec.selectionBox.height;
    return {b.position.x + spec.selectionBox.offsetX - w * 0.5f,
            b.position.y + spec.selectionBox.offsetY - h * 0.5f, w, h};
}

}  // namespace elymon
