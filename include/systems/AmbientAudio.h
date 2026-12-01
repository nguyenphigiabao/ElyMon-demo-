#pragma once

#include <array>
#include <random>
#include <vector>

#include "raylib.h"
#include "systems/SkillAudio.h"

namespace elymon {

class AudioSystem;
class World;

// Phase 4A environment sound (Verdant Forest): a soft wind bed that is louder in open
// meadows, a running-water bed placed on the nearest water, and birds calling from the
// trees around the player. Original synthesized recipes (no files needed); presentation only,
// it never touches gameplay. Uses the mixer's separate ambient pool, so skills keep every voice.
std::vector<SkillSoundRecipe> EnvironmentSoundRecipes();
void RegisterEnvironmentSounds(AudioSystem& audio);

class AmbientAudio {
public:
    // Call once per frame while a run is being simulated (not paused / in menus).
    void Update(float dt, AudioSystem& audio, const World& world, Vector2 listener);
    void Stop(AudioSystem& audio);

    int WindHandle() const { return beds_[0]; }
    int BedHandle(int biome) const { return beds_[static_cast<std::size_t>(biome)]; }
    int WaterHandle() const { return water_; }
    bool HearsWater() const { return hasWater_; }

private:
    std::array<int, 6> beds_{};          // one environment bed per biome, faded by its weight
    std::array<float, 6> bedVolume_{};
    int water_ = 0;
    float birdTimer_ = 2.0f;
    float waterScan_ = 0.0f;
    bool hasWater_ = false;
    Vector2 waterAt_{0.0f, 0.0f};
    std::mt19937 rng_{20261129u};
};

}  // namespace elymon
