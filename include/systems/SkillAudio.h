#pragma once

namespace elymon {

class AudioSystem;

// Synthesized sound recipes for skills and combat (Phase 3.5H-D). Each one is original and
// license-free; a CC0 file with the same name in assets/audio/sfx/ replaces it automatically
// (see docs/AUDIO_ASSET_MANIFEST.md). D2 ships the shared building blocks; every pet gets its
// own set from D3 on (Red Fox first).
void RegisterSkillSounds(AudioSystem& audio);

}  // namespace elymon
