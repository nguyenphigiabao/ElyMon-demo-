#pragma once

#include <vector>

#include "systems/SkillAudio.h"

namespace elymon {

class AudioSystem;

// Phase 4B: original synthesized sounds for wild animals (calls, alerts, growls, bites, charges,
// hurt / defeat) and the death / respawn / coin cues. Each species plays them at its own pitch
// (SoundParams::pitch from data/wildlife.json). No files needed; CC0 files can replace any name.
std::vector<SkillSoundRecipe> WildlifeSoundRecipes();
void RegisterWildlifeSounds(AudioSystem& audio);

}  // namespace elymon
