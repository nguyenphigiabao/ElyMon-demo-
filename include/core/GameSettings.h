#pragma once

#include <string>

namespace elymon {

// Visual detail of skill effects (particle counts, glow layers, decals). It never changes
// damage, hitboxes or ranges, and Low still shows every skill's main shape and area.
enum class VfxQuality { Low = 0, Medium = 1, High = 2, Ultra = 3 };
const char* VfxQualityName(VfxQuality quality);

// Player-adjustable options. Saved to saves/settings.json when they change and on exit
// (owner request in Phase 3.5H-D, ahead of the full Save System of Phase 8).
struct GameSettings {
    bool showFps = true;
    bool unlockFps = false;
    bool showDebug = false;    // F3, not saved
    bool fullscreen = false;
    float uiScale = 1.0f;      // multiplier on top of the window layout scale
    // Pet skills: true = Quick Cast with Indicator (hold key, aim, release), false = instant Quick Cast.
    bool castWithIndicator = true;
    // Graphics
    VfxQuality vfxQuality = VfxQuality::High;
    bool screenShake = true;
    float shakeIntensity = 0.7f;  // 0..1
    // Audio, 0..1
    float masterVolume = 0.8f;
    float sfxVolume = 1.0f;
    float musicVolume = 0.7f;
};

// Missing file or fields keep the current values; out-of-range values are clamped.
bool LoadSettings(const std::string& path, GameSettings& settings);
bool SaveSettings(const std::string& path, const GameSettings& settings);

}  // namespace elymon
