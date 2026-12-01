#include "systems/AmbientAudio.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "systems/AudioSystem.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;
using namespace sfx;

namespace {

// Soft forest wind: low rumble plus a breathy band that swells in slow gusts.
Buffer Wind(Rng& rng) {
    const float length = 7.0f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.8f, {0.6f, length, 1.0f}, Filter::LowPass, 520.0f, 360.0f, 0.6f);
    Noise(b, rng, 0.0f, length, 0.28f, {0.8f, length, 1.0f}, Filter::BandPass, 900.0f, 1300.0f, 0.7f);
    Tremolo(b, 0.0f, length, 0.21f, 0.55f);
    MakeLoopable(b, 1.2f);
    Normalize(b, 0.55f);
    return b;
}

// A brook: band-limited rush with small bubbles and tiny splash grains, never a tone.
Buffer Stream(Rng& rng) {
    const float length = 5.0f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.55f, {0.3f, length, 1.0f}, Filter::BandPass, 700.0f, 900.0f, 0.7f);
    Noise(b, rng, 0.0f, length, 0.16f, {0.3f, length, 1.0f}, Filter::HighPass, 2600.0f, 2400.0f, 0.6f);
    Bubbles(b, rng, 0.0f, length, 16.0f, 0.13f, 500.0f, 1600.0f);
    Crackle(b, rng, 0.0f, length, 40.0f, 0.07f, 0.010f, 2200.0f, 0.5f);
    MakeLoopable(b, 0.9f);
    Normalize(b, 0.55f);
    return b;
}

// A small songbird: two to four quick, sweeping chirps with a touch of space.
Buffer Bird(Rng& rng, int variation) {
    Buffer b = Make(0.9f);
    const int notes = 2 + (variation + static_cast<int>(rng.Uniform() * 3.0f)) % 3;
    float at = 0.02f;
    const float base = rng.Range(2600.0f, 3600.0f);
    for (int i = 0; i < notes; ++i) {
        const float len = rng.Range(0.05f, 0.11f);
        const float up = rng.Uniform() < 0.6f ? rng.Range(500.0f, 1300.0f) : -rng.Range(300.0f, 800.0f);
        Tone(b, at, len, base + rng.Range(-200.0f, 300.0f), base + up, 0.5f, {0.004f, len * 0.3f, len * 0.35f}, Wave::Sine,
             rng.Range(24.0f, 40.0f), 0.03f);
        at += len + rng.Range(0.03f, 0.08f);
    }
    Echo(b, 0.085f, 0.22f, 0.18f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.45f);
    return b;
}

// ---- Phase 4A-2 biome beds and calls ----
Buffer TundraWind(Rng& rng) {
    const float length = 8.0f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.7f, {0.6f, length, 1.0f}, Filter::BandPass, 380.0f, 760.0f, 2.2f);
    Noise(b, rng, 0.0f, length, 0.35f, {0.6f, length, 1.0f}, Filter::HighPass, 2400.0f, 3000.0f, 0.6f);
    Tremolo(b, 0.0f, length, 0.16f, 0.7f);
    MakeLoopable(b, 1.4f);
    Normalize(b, 0.55f);
    return b;
}
Buffer ShadowNight(Rng& rng) {
    const float length = 6.0f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.7f, {0.5f, length, 1.0f}, Filter::LowPass, 220.0f, 180.0f, 0.7f);
    Noise(b, rng, 0.0f, length, 0.18f, {0.5f, length, 1.0f}, Filter::BandPass, 4300.0f, 4500.0f, 6.0f);
    Tremolo(b, 0.0f, length, 13.0f, 0.85f);  // insect trill
    Crackle(b, rng, 0.0f, length, 6.0f, 0.12f, 0.03f, 900.0f, 0.4f);  // distant drips
    MakeLoopable(b, 1.0f);
    Normalize(b, 0.5f);
    return b;
}
Buffer DunesWind(Rng& rng) {
    const float length = 7.0f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.5f, {0.6f, length, 1.0f}, Filter::LowPass, 600.0f, 420.0f, 0.6f);
    Noise(b, rng, 0.0f, length, 0.4f, {0.6f, length, 1.0f}, Filter::HighPass, 3200.0f, 2600.0f, 0.6f);
    Crackle(b, rng, 0.0f, length, 140.0f, 0.06f, 0.004f, 6000.0f, 0.5f);  // sand grains
    Tremolo(b, 0.0f, length, 0.23f, 0.6f);
    MakeLoopable(b, 1.2f);
    Normalize(b, 0.5f);
    return b;
}
Buffer Waves(Rng& rng) {
    const float length = 9.0f;
    Buffer b = Make(length);
    for (int i = 0; i < 3; ++i) {  // three slow swells breaking on the beach
        const float at = 0.3f + static_cast<float>(i) * 2.9f;
        Noise(b, rng, at, 2.6f, 0.9f, {1.1f, 0.2f, 0.8f}, Filter::LowPass, 500.0f, 1500.0f, 0.7f);
        Noise(b, rng, at + 1.0f, 1.8f, 0.4f, {0.1f, 0.2f, 0.7f}, Filter::HighPass, 2800.0f, 2000.0f, 0.6f);
    }
    Noise(b, rng, 0.0f, length, 0.25f, {0.5f, length, 1.0f}, Filter::LowPass, 300.0f, 300.0f, 0.6f);
    MakeLoopable(b, 1.5f);
    Normalize(b, 0.55f);
    return b;
}
Buffer LavaBed(Rng& rng) {
    const float length = 6.0f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.9f, {0.5f, length, 1.0f}, Filter::LowPass, 140.0f, 110.0f, 0.9f);
    Bubbles(b, rng, 0.0f, length, 5.0f, 0.25f, 90.0f, 260.0f);
    Crackle(b, rng, 0.0f, length, 30.0f, 0.12f, 0.012f, 1800.0f, 0.6f);
    MakeLoopable(b, 1.0f);
    Normalize(b, 0.55f);
    return b;
}
Buffer Gull(Rng& rng, int variation) {
    Buffer b = Make(0.9f);
    const int calls = 2 + variation % 2;
    float at = 0.02f;
    for (int i = 0; i < calls; ++i) {
        const float len = rng.Range(0.14f, 0.22f);
        Tone(b, at, len, rng.Range(1500.0f, 1800.0f), rng.Range(1000.0f, 1200.0f), 0.45f, {0.01f, len * 0.4f, len * 0.3f}, Wave::Saw,
             28.0f, 0.04f);
        at += len + rng.Range(0.05f, 0.1f);
    }
    LowPass(b, 3200.0f);
    Echo(b, 0.14f, 0.25f, 0.2f);
    FadeOut(b, 0.1f);
    Normalize(b, 0.4f);
    return b;
}
Buffer IceCreak(Rng& rng) {
    Buffer b = Make(0.8f);
    Crackle(b, rng, 0.0f, 0.5f, 90.0f, 0.5f, 0.006f, 2600.0f, 0.6f);
    Tone(b, 0.0f, 0.7f, 220.0f, 140.0f, 0.3f, {0.01f, 0.2f, 0.25f}, Wave::Triangle);
    Echo(b, 0.11f, 0.3f, 0.25f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.4f);
    return b;
}
Buffer LavaPop(Rng& rng) {
    Buffer b = Make(0.45f);
    Bubbles(b, rng, 0.0f, 0.12f, 30.0f, 0.6f, 120.0f, 380.0f);
    Noise(b, rng, 0.02f, 0.3f, 0.5f, {0.002f, 0.0f, 0.08f}, Filter::BandPass, 900.0f, 300.0f, 0.8f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.45f);
    return b;
}

// The world is about to shift: a deep swell with a rising airy shimmer (no melody).
Buffer ShiftWarning(Rng& rng) {
    const float length = 2.4f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.9f, {1.0f, 0.4f, 0.9f}, Filter::LowPass, 90.0f, 260.0f, 1.1f);
    Noise(b, rng, 0.3f, length - 0.3f, 0.35f, {0.9f, 0.2f, 0.7f}, Filter::BandPass, 700.0f, 3600.0f, 2.0f);
    Crackle(b, rng, 0.6f, 1.6f, 40.0f, 0.18f, 0.02f, 5600.0f, 0.4f);
    Echo(b, 0.18f, 0.35f, 0.25f);
    FadeOut(b, 0.4f);
    Normalize(b, 0.55f);
    return b;
}
// The shift sweeps over the land: a long whoosh rolling across the stereo field.
Buffer Shift(Rng& rng) {
    const float length = 3.0f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.8f, {1.2f, 0.4f, 1.0f}, Filter::BandPass, 300.0f, 1800.0f, 0.9f);
    Noise(b, rng, 0.0f, length, 0.5f, {0.8f, 0.6f, 0.9f}, Filter::LowPass, 160.0f, 90.0f, 0.8f);
    Crackle(b, rng, 0.4f, 2.2f, 70.0f, 0.15f, 0.015f, 4200.0f, 0.5f);
    FadeOut(b, 0.5f);
    Normalize(b, 0.55f);
    return b;
}

// New region found: a soft rising shimmer (filtered noise sweep + sparkle grains), no melody.
Buffer Discover(Rng& rng) {
    const float length = 1.3f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.5f, {0.25f, 0.2f, 0.45f}, Filter::BandPass, 900.0f, 4200.0f, 1.6f);
    Crackle(b, rng, 0.1f, length * 0.8f, 60.0f, 0.22f, 0.02f, 5200.0f, 0.4f);
    Tone(b, 0.0f, length, 520.0f, 780.0f, 0.18f, {0.3f, 0.2f, 0.5f}, Wave::Triangle, 5.0f, 0.01f);
    Echo(b, 0.12f, 0.3f, 0.25f);
    FadeOut(b, 0.2f);
    Normalize(b, 0.5f);
    return b;
}

}  // namespace

std::vector<SkillSoundRecipe> EnvironmentSoundRecipes() {
    return {
        {"ambient/wind", [](Rng& rng, int) { return Wind(rng); }, 1},
        {"ambient/stream", [](Rng& rng, int) { return Stream(rng); }, 1},
        {"ambient/bird", [](Rng& rng, int v) { return Bird(rng, v); }, 4},
        {"ui/discover", [](Rng& rng, int) { return Discover(rng); }, 1},
        {"ui/shift_warning", [](Rng& rng, int) { return ShiftWarning(rng); }, 1},
        {"ui/shift", [](Rng& rng, int) { return Shift(rng); }, 1},
        {"ambient/tundra_wind", [](Rng& rng, int) { return TundraWind(rng); }, 1},
        {"ambient/shadow_night", [](Rng& rng, int) { return ShadowNight(rng); }, 1},
        {"ambient/dunes_wind", [](Rng& rng, int) { return DunesWind(rng); }, 1},
        {"ambient/waves", [](Rng& rng, int) { return Waves(rng); }, 1},
        {"ambient/lava", [](Rng& rng, int) { return LavaBed(rng); }, 1},
        {"ambient/gull", [](Rng& rng, int v) { return Gull(rng, v); }, 2},
        {"ambient/ice_creak", [](Rng& rng, int) { return IceCreak(rng); }, 2},
        {"ambient/lava_pop", [](Rng& rng, int) { return LavaPop(rng); }, 3},
    };
}

void RegisterEnvironmentSounds(AudioSystem& audio) {
    for (const auto& r : EnvironmentSoundRecipes()) audio.RegisterRecipe(r.name, r.render, r.variations);
}

void AmbientAudio::Update(float dt, AudioSystem& audio, const World& world, Vector2 listener) {
    if (!audio.Enabled()) return;
    const Terrain& terrain = world.GetTerrain();
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    SoundParams bed;
    bed.priority = SoundPriority::Ambient;
    bed.pitchJitter = 0.0f;
    bed.volumeJitter = 0.0f;

    // One bed per biome, faded by how much of that biome is around the listener (Phase 4A-2).
    // Verdant: wind, louder over open meadows, softer under the trees.
    static const char* kBeds[6] = {"ambient/wind", "ambient/tundra_wind", "ambient/shadow_night",
                                   "ambient/dunes_wind", "ambient/waves", "ambient/lava"};
    static const float kBedGain[6] = {0.24f, 0.26f, 0.22f, 0.20f, 0.30f, 0.26f};
    const float forest = terrain.Valid() ? terrain.Forest(listener) : 0.5f;
    for (int b = 0; b < 6; ++b) {
        const float weight = terrain.Valid() ? terrain.BiomeWeight(listener, static_cast<Biome>(b)) : (b == 0 ? 1.0f : 0.0f);
        float target = weight * kBedGain[b];
        if (b == 0) target *= 0.58f + 0.42f * (1.0f - forest);
        float& volume = bedVolume_[static_cast<std::size_t>(b)];
        volume = Approach(volume, target, dt * 0.2f);
        int& handle = beds_[static_cast<std::size_t>(b)];
        if (volume > 0.004f) {
            if (!audio.LoopActive(handle)) {
                bed.volume = volume;
                handle = audio.StartLoop(kBeds[b], bed, 2.0f);
            }
            audio.SetLoopVolume(handle, volume);
        } else if (audio.LoopActive(handle)) {
            audio.StopLoop(handle, 1.0f);
            handle = 0;
        }
    }

    // Water: one bed on the closest lake or river point (distance attenuation does the rest).
    waterScan_ -= dt;
    if (waterScan_ <= 0.0f) {
        waterScan_ = 0.3f;
        hasWater_ = terrain.NearestWater(listener, 1200.0f, waterAt_);
        // The brook bed is for rivers, lakes and swamps; the sea and lava have their own beds, ice is silent.
        if (hasWater_) {
            const Terrain::Liquid liquid = terrain.LiquidAt(waterAt_);
            hasWater_ = liquid == Terrain::Liquid::Water || liquid == Terrain::Liquid::Swamp;
        }
    }
    if (hasWater_) {
        if (!audio.LoopActive(water_)) {
            SoundParams w = bed;
            w.positional = true;
            w.position = waterAt_;
            w.volume = 0.30f;  // owner review 2026-11-29: a little quieter (was 0.42)
            water_ = audio.StartLoop("ambient/stream", w, 1.5f);
        } else {
            audio.SetLoopPosition(water_, waterAt_);
        }
    } else if (audio.LoopActive(water_)) {
        audio.StopLoop(water_, 1.5f);
        water_ = 0;
    }

    // Calls around the player every few seconds, from the biome where they happen:
    // birds in the Verdant trees, gulls on the coast, creaking ice, night insects, lava pops.
    birdTimer_ -= dt;
    if (birdTimer_ <= 0.0f) {
        birdTimer_ = 2.5f + 5.0f * unit(rng_);
        const Vector2 at = Add(listener, Scale(FromAngle(unit(rng_) * kTau), 250.0f + 450.0f * unit(rng_)));
        const Biome biome = terrain.Valid() ? terrain.BiomeAt(at) : Biome::VerdantForest;
        const float there = terrain.Valid() ? terrain.Forest(at) : 0.5f;
        SoundParams p;
        p.priority = SoundPriority::Ambient;
        p.positional = true;
        p.position = at;
        p.pitchJitter = 0.08f;
        p.minInterval = 0.8f;
        p.maxVoices = 2;
        const char* call = nullptr;
        switch (biome) {
            case Biome::VerdantForest:
                if (there > 0.25f || unit(rng_) < 0.35f) call = "ambient/bird";
                p.volume = 0.26f + 0.12f * there;
                break;
            case Biome::AzureCoast: call = "ambient/gull"; p.volume = 0.28f; break;
            case Biome::FrozenTundra: if (unit(rng_) < 0.5f) call = "ambient/ice_creak"; p.volume = 0.24f; break;
            case Biome::ShadowWoods: call = "ambient/bird"; p.volume = 0.12f; p.pitchJitter = 0.3f; break;
            case Biome::InfernoHighlands: call = "ambient/lava_pop"; p.volume = 0.3f; break;
            default: break;
        }
        if (call != nullptr) audio.Play(call, p);
    }
}

void AmbientAudio::Stop(AudioSystem& audio) {
    for (int& handle : beds_) {
        if (audio.LoopActive(handle)) audio.StopLoop(handle, 0.5f);
        handle = 0;
    }
    bedVolume_.fill(0.0f);
    if (audio.LoopActive(water_)) audio.StopLoop(water_, 0.5f);
    water_ = 0;
}

}  // namespace elymon
