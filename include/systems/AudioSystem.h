#pragma once

#include <array>
#include <random>
#include <string>

#include "raylib.h"

namespace elymon {

enum class SoundId { Swing, GatherWood, GatherStone, Deny, Craft, LevelUp, TierUp, UiClick, Count };

// raylib audio with graceful fallback (GAME_DESIGN.md section 27):
//  - assets/audio/<name>.wav or .ogg is used when present,
//  - otherwise a small synthesized placeholder sound is generated,
//  - if no audio device is available the game simply stays silent.
// Volume sliders and music arrive with the full audio pass in Phase 8.
class AudioSystem {
public:
    AudioSystem() = default;
    ~AudioSystem();
    AudioSystem(const AudioSystem&) = delete;
    AudioSystem& operator=(const AudioSystem&) = delete;

    void Init(const std::string& assetRoot, float masterVolume);
    void Play(SoundId id, float volume = 1.0f, float pitchJitter = 0.06f);
    bool Enabled() const { return ready_; }

    static const char* FileName(SoundId id);

private:
    void Shutdown();

    std::array<Sound, static_cast<std::size_t>(SoundId::Count)> sounds_{};
    std::array<bool, static_cast<std::size_t>(SoundId::Count)> loaded_{};
    bool ready_ = false;
    std::mt19937 rng_{4242u};
};

}  // namespace elymon
