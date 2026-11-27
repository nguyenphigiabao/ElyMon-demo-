#pragma once

#include <cstdint>

namespace elymon {

// The seven regions of the world (GAME_DESIGN.md section 5).
// Phase 1 builds Green Forest; the others are generated in Phase 7.
enum class Biome : std::uint8_t {
    GreenForest,
    StoneHighlands,
    AzureCoast,
    FrozenPeaks,
    ThunderPlains,
    ToxicSwamp,
    VolcanicLands,
    Count
};

inline const char* BiomeDisplayName(Biome biome) {
    switch (biome) {
        case Biome::GreenForest: return "Green Forest";
        case Biome::StoneHighlands: return "Stone Highlands";
        case Biome::AzureCoast: return "Azure Coast";
        case Biome::FrozenPeaks: return "Frozen Peaks";
        case Biome::ThunderPlains: return "Thunder Plains";
        case Biome::ToxicSwamp: return "Toxic Swamp";
        case Biome::VolcanicLands: return "Volcanic Lands";
        case Biome::Count: break;
    }
    return "Unknown Lands";
}

}  // namespace elymon
