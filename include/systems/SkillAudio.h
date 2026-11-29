#pragma once

#include <functional>
#include <vector>
#include "systems/SfxSynth.h"

namespace elymon {

class AudioSystem;

// Synthesized sound recipes for skills and combat (Phase 3.5H-D). Each one is original and
// license-free; a CC0 file with the same name in assets/audio/sfx/ replaces it automatically
// (see docs/AUDIO_ASSET_MANIFEST.md). D2 ships the shared building blocks; every pet gets its
// own set from D3 on (Red Fox first).
void RegisterSkillSounds(AudioSystem& audio);
void RegisterIceSounds(AudioSystem& audio);
// The same offline recipes feed the mixer and headless sample validation.
struct SkillSoundRecipe {
    const char* name;
    std::function<sfx::Buffer(sfx::Rng&, int)> render;
    int variations;
};
std::vector<SkillSoundRecipe> IceSoundRecipes();
std::vector<SkillSoundRecipe> RemainingSoundRecipes();
void RegisterRemainingSounds(AudioSystem& audio);

}  // namespace elymon
