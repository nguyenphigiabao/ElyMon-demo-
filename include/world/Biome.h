#pragma once

#include <cstdint>

namespace elymon {

// The six biomes of the Phase 4 world (docs/PHASE_4_PLAN.md section 4). They replace the
// seven regions of GAME_DESIGN.md section 5 (owner approval 2026-11-29).
// Phase 4A-1 builds Verdant Forest; the others are laid out but not yet reachable.
enum class Biome : std::uint8_t {
    VerdantForest,     // centre, start
    FrozenTundra,      // north
    ShadowWoods,       // west
    GoldenDunes,       // east
    AzureCoast,        // south-east
    InfernoHighlands,  // south-west
    Count
};

inline const char* BiomeDisplayName(Biome biome) {
    switch (biome) {
        case Biome::VerdantForest: return "Verdant Forest";
        case Biome::FrozenTundra: return "Frozen Tundra";
        case Biome::ShadowWoods: return "Shadow Woods";
        case Biome::GoldenDunes: return "Golden Dunes";
        case Biome::AzureCoast: return "Azure Coast";
        case Biome::InfernoHighlands: return "Inferno Highlands";
        case Biome::Count: break;
    }
    return "Unknown Lands";
}

}  // namespace elymon
