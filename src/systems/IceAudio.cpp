#include "systems/SkillAudio.h"
#include "systems/AudioSystem.h"
#include "systems/SfxSynth.h"
#include <algorithm>
#include <cmath>

namespace elymon {
using namespace sfx;
namespace {
// Short, damped noise transients: no oscillator, harmonic ladder or ringing filter.
// Each fragment has its own mass, brightness and impact time. The one-pole filters
// are stable across the whole spectrum, including the very short bright splinters.
void Fragment(Buffer& b, Rng& rng, float at, float length, float gain, float brightness) {
    const auto begin = static_cast<std::size_t>(std::max(0.0f, at) * kRate);
    const auto count = static_cast<std::size_t>(length * kRate);
    const float a = 1.0f - std::exp(-6.2831853f * brightness / kRate);
    const float bodyA = 1.0f - std::exp(-6.2831853f * rng.Range(180.0f, 650.0f) / kRate);
    float low = 0.0f, body = 0.0f;
    for (std::size_t i = 0; i < count && begin + i < b.size(); ++i) {
        const float t = static_cast<float>(i) / kRate;
        const float noise = rng.Signed();
        low += a * (noise - low);
        body += bodyA * (noise - body);
        const float attack = std::min(1.0f, t / 0.00035f);
        const float decay = std::exp(-t / (length * 0.19f));
        b[begin + i] += (low - body * 0.65f) * gain * attack * decay;
    }
}
void Fragments(Buffer& b, Rng& rng, float at, float length, int count, float gain) {
    for (int i = 0; i < count; ++i) {
        const float u = rng.Uniform();
        Fragment(b, rng, at + length * u, rng.Range(0.008f, 0.045f),
                 gain * (1.0f - 0.8f * u) * rng.Range(0.3f, 1.0f), rng.Range(1900.0f, 11500.0f));
    }
}
void SlabCrack(Buffer& b, Rng& rng, float at, float gain) {
    Fragment(b, rng, at, 0.065f, gain, rng.Range(3200.0f, 6800.0f));
    Fragment(b, rng, at + rng.Range(0.009f, 0.022f), 0.04f, gain * 0.65f, 9500.0f);
    Noise(b, rng, at, 0.12f, gain * 0.6f, {0.001f, 0.0f, 0.023f}, Filter::LowPass, 450.0f, 160.0f, 0.65f);
    Fragments(b, rng, at + 0.018f, 0.17f, 16, gain * 0.5f);
}
void FinishFracture(Buffer& b, float peak) {
    // Remove DC and gently compress the layers, keeping the dry high-frequency snap.
    float dc = 0.0f;
    for (float& sample : b) {
        dc += 0.003f * (sample - dc);
        sample = std::tanh((sample - dc) * 1.7f);
    }
    Normalize(b, peak); FadeOut(b, 0.04f);
}
}
std::vector<SkillSoundRecipe> IceSoundRecipes() {
    std::vector<SkillSoundRecipe> recipes;
    auto add = [&](const char* name, std::function<Buffer(Rng&, int)> render, int variations = 3) {
        recipes.push_back({name, std::move(render), variations});
    };
    add("ice/feather_cast", [](Rng& rng, int) {
        // Small dry snap and a brief feather rush; short enough for repeated attacks.
        Buffer b = Make(0.23f);
        Fragment(b, rng, 0.0f, 0.038f, 0.7f, 6800.0f);
        Noise(b, rng, 0.012f, 0.16f, 0.26f, {0.007f, 0.0f, 0.035f}, Filter::BandPass, 1500.0f, 3200.0f, 0.6f);
        Fragments(b, rng, 0.018f, 0.14f, 9, 0.3f);
        FinishFracture(b, 0.48f); return b;
    });
    add("ice/feather_hit", [](Rng& rng, int) {
        Buffer b = Make(0.3f);
        SlabCrack(b, rng, 0.0f, 0.65f);
        Fragments(b, rng, 0.03f, 0.2f, 13, 0.38f);
        FinishFracture(b, 0.55f); return b;
    });
    add("ice/shard_cast", [](Rng& rng, int) {
        Buffer b = Make(0.42f);
        SlabCrack(b, rng, 0.0f, 0.75f);
        Noise(b, rng, 0.025f, 0.28f, 0.5f, {0.018f, 0.025f, 0.07f}, Filter::BandPass, 900.0f, 3100.0f, 0.65f);
        Fragments(b, rng, 0.07f, 0.25f, 14, 0.3f);
        FinishFracture(b, 0.78f); return b;
    });
    add("ice/shard_hit", [](Rng& rng, int) {
        Buffer b = Make(0.72f);
        SlabCrack(b, rng, 0.0f, 1.1f);
        SlabCrack(b, rng, rng.Range(0.045f, 0.08f), 0.45f);
        Fragments(b, rng, 0.08f, 0.53f, 46, 0.6f);
        FinishFracture(b, 0.84f); return b;
    });
    add("ice/chill", [](Rng& rng, int) {
        Buffer b = Make(0.26f);
        Fragments(b, rng, 0.0f, 0.18f, 12, 0.45f);
        FinishFracture(b, 0.34f); return b;
    });
    add("ice/freeze", [](Rng& rng, int) {
        Buffer b = Make(0.55f);
        SlabCrack(b, rng, 0.0f, 0.75f);
        Fragment(b, rng, rng.Range(0.06f, 0.095f), 0.05f, 0.6f, 8500.0f);
        Fragments(b, rng, 0.045f, 0.4f, 31, 0.52f);
        FinishFracture(b, 0.8f); return b;
    });
    add("ice/thaw", [](Rng& rng, int) {
        Buffer b = Make(0.65f);
        Fragment(b, rng, 0.0f, 0.04f, 0.65f, 7200.0f);
        Fragments(b, rng, 0.02f, 0.54f, 38, 0.5f);
        FinishFracture(b, 0.58f); return b;
    });
    add("ice/frost_wind", [](Rng& rng, int) {
        Buffer b = Make(0.95f);
        Noise(b, rng, 0.0f, 0.76f, 0.8f, {0.026f, 0.07f, 0.15f}, Filter::BandPass, 550.0f, 2400.0f, 0.6f);
        Noise(b, rng, 0.04f, 0.7f, 0.23f, {0.06f, 0.0f, 0.18f}, Filter::HighPass, 2400.0f, 1400.0f, 0.6f);
        for (float at : {0.02f, 0.13f, 0.31f, 0.49f}) SlabCrack(b, rng, at + rng.Range(0.0f, 0.03f), 0.52f);
        Fragments(b, rng, 0.08f, 0.73f, 60, 0.42f);
        FinishFracture(b, 0.83f); return b;
    });
    add("ice/field_form", [](Rng& rng, int) {
        Buffer b = Make(1.0f);
        // Cracks spread over the forming sheet, with scattered smaller fractures.
        SlabCrack(b, rng, 0.0f, 0.85f);
        for (float at : {0.12f, 0.27f, 0.46f, 0.64f})
            SlabCrack(b, rng, at + rng.Range(0.0f, 0.025f), 0.65f - at * 0.4f);
        Noise(b, rng, 0.02f, 0.6f, 0.32f, {0.02f, 0.03f, 0.12f}, Filter::LowPass, 650.0f, 220.0f, 0.6f);
        Fragments(b, rng, 0.04f, 0.83f, 56, 0.48f);
        FinishFracture(b, 0.78f); return b;
    });
    add("ice/frost_bed", [](Rng& rng, int) {
        Buffer b = Make(1.6f);
        Noise(b, rng, 0.0f, 1.6f, 0.7f, {0.05f, 1.5f, 0.1f}, Filter::BandPass, 650.0f, 950.0f, 1.1f);
        Crackle(b, rng, 0.0f, 1.6f, 14.0f, 0.08f, 0.014f, 2800.0f, 0.5f);
        Tremolo(b, 0.0f, 1.6f, 2.7f, 0.2f); MakeLoopable(b, 0.15f); Normalize(b, 0.35f); return b;
    }, 2);
    add("ice/field_break", [](Rng& rng, int) {
        Buffer b = Make(0.95f);
        SlabCrack(b, rng, 0.0f, 1.05f);
        SlabCrack(b, rng, rng.Range(0.07f, 0.11f), 0.65f);
        Fragments(b, rng, 0.03f, 0.28f, 30, 0.7f);
        Fragments(b, rng, 0.18f, 0.66f, 49, 0.52f);
        FinishFracture(b, 0.84f); return b;
    });
    add("ice/bloom_charge", [](Rng& rng, int) {
        Buffer b = Make(0.35f);
        Noise(b, rng, 0.0f, 0.35f, 0.5f, {0.22f, 0.015f, 0.025f}, Filter::LowPass, 300.0f, 850.0f, 0.6f);
        Fragments(b, rng, 0.015f, 0.17f, 8, 0.25f);
        Fragments(b, rng, 0.17f, 0.16f, 25, 0.6f);
        FinishFracture(b, 0.74f); return b;
    });
    add("ice/bloom_erupt", [](Rng& rng, int) {
        Buffer b = Make(1.5f);
        SlabCrack(b, rng, 0.0f, 1.45f);
        SlabCrack(b, rng, rng.Range(0.055f, 0.085f), 1.05f);
        SlabCrack(b, rng, rng.Range(0.16f, 0.21f), 0.8f);
        Noise(b, rng, 0.012f, 0.42f, 1.0f, {0.003f, 0.015f, 0.085f}, Filter::LowPass, 250.0f, 90.0f, 0.65f);
        Fragments(b, rng, 0.03f, 0.32f, 50, 0.95f);
        Fragments(b, rng, 0.25f, 1.05f, 90, 0.65f);
        FinishFracture(b, 0.94f); return b;
    });
    // Keep the approved Q/E/R status sounds independent of Basic/F revisions.
    add("ice/fracture_chill", [](Rng& rng, int) {
        Buffer b = Make(0.28f);
        Fragments(b, rng, 0.0f, 0.21f, 18, 0.6f);
        FinishFracture(b, 0.38f); return b;
    });
    add("ice/fracture_freeze", [](Rng& rng, int) {
        Buffer b = Make(0.55f);
        SlabCrack(b, rng, 0.0f, 0.8f);
        Fragments(b, rng, 0.06f, 0.38f, 35, 0.6f);
        FinishFracture(b, 0.8f); return b;
    });
    add("ice/fracture_thaw", [](Rng& rng, int) {
        Buffer b = Make(0.7f);
        Fragment(b, rng, 0.0f, 0.045f, 0.7f, 7000.0f);
        Fragments(b, rng, 0.025f, 0.58f, 48, 0.6f);
        FinishFracture(b, 0.58f); return b;
    });
    return recipes;
}
void RegisterIceSounds(AudioSystem& audio) {
    for (const auto& recipe : IceSoundRecipes()) audio.RegisterRecipe(recipe.name, recipe.render, recipe.variations);
}
}  // namespace elymon
