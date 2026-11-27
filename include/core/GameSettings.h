#pragma once

namespace elymon {

// Player-adjustable options for the current session.
// Persisting them to disk belongs to the Save System (Phase 8).
struct GameSettings {
    bool showFps = true;
    bool showDebug = false;
    float uiScale = 1.0f;  // multiplier on top of the window layout scale
    // Pet skills: true = Quick Cast with Indicator (hold key, aim, release), false = instant Quick Cast.
    bool castWithIndicator = true;
};

}  // namespace elymon
