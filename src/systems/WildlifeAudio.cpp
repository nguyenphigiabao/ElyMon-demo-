#include "systems/WildlifeAudio.h"

#include "systems/AudioSystem.h"
#include "systems/SfxSynth.h"

namespace elymon {

using namespace sfx;

namespace {

// A soft animal call: breathy huff shaped by a falling formant (pitch per species).
Buffer Call(Rng& rng, int variation) {
    const float length = 0.55f;
    Buffer b = Make(length);
    const float f = rng.Range(520.0f, 640.0f) * (variation == 0 ? 1.0f : 1.25f);
    Tone(b, 0.0f, 0.32f, f, f * 0.72f, 0.42f, {0.03f, 0.08f, 0.12f}, Wave::Triangle, 6.0f, 0.02f);
    Noise(b, rng, 0.0f, 0.36f, 0.22f, {0.02f, 0.06f, 0.12f}, Filter::BandPass, 1200.0f, 800.0f, 1.2f);
    if (variation == 1) Tone(b, 0.2f, 0.22f, f * 1.1f, f * 0.8f, 0.3f, {0.02f, 0.05f, 0.1f}, Wave::Triangle, 6.0f, 0.02f);
    Echo(b, 0.09f, 0.2f, 0.15f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.4f);
    return b;
}

// Startled: a quick bright squeak with a puff of breath.
Buffer Alert(Rng& rng) {
    Buffer b = Make(0.3f);
    Tone(b, 0.0f, 0.16f, 900.0f, 1450.0f, 0.45f, {0.004f, 0.03f, 0.07f}, Wave::Triangle, 22.0f, 0.03f);
    Noise(b, rng, 0.0f, 0.12f, 0.25f, {0.003f, 0.01f, 0.05f}, Filter::HighPass, 2400.0f, 3200.0f, 0.7f);
    FadeOut(b, 0.05f);
    Normalize(b, 0.45f);
    return b;
}

// Threat: a low rolling growl.
Buffer Growl(Rng& rng) {
    const float length = 0.8f;
    Buffer b = Make(length);
    Tone(b, 0.0f, length, 105.0f, 92.0f, 0.5f, {0.08f, 0.35f, 0.25f}, Wave::Saw, 3.0f, 0.04f);
    Noise(b, rng, 0.0f, length, 0.35f, {0.08f, 0.35f, 0.25f}, Filter::LowPass, 520.0f, 380.0f, 1.4f);
    Tremolo(b, 0.0f, length, 26.0f, 0.55f);
    LowPass(b, 1400.0f);
    FadeOut(b, 0.12f);
    Normalize(b, 0.5f);
    return b;
}

// A snapping bite: a sharp click and a short jaw thud.
Buffer Bite(Rng& rng) {
    Buffer b = Make(0.25f);
    Noise(b, rng, 0.0f, 0.05f, 0.6f, {0.001f, 0.004f, 0.02f}, Filter::HighPass, 3000.0f, 1800.0f, 0.9f);
    Tone(b, 0.005f, 0.12f, 320.0f, 110.0f, 0.5f, {0.002f, 0.01f, 0.05f}, Wave::Sine);
    Crackle(b, rng, 0.0f, 0.06f, 120.0f, 0.25f, 0.006f, 2600.0f, 0.5f);
    FadeOut(b, 0.05f);
    Normalize(b, 0.55f);
    return b;
}

// A charge: a snort, then hooves drumming the ground.
Buffer Charge(Rng& rng) {
    const float length = 0.75f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, 0.22f, 0.45f, {0.01f, 0.05f, 0.08f}, Filter::BandPass, 1500.0f, 700.0f, 1.6f);
    for (int i = 0; i < 4; ++i) {
        const float at = 0.22f + 0.12f * static_cast<float>(i);
        Tone(b, at, 0.1f, 140.0f, 60.0f, 0.5f, {0.002f, 0.01f, 0.04f}, Wave::Sine);
        Noise(b, rng, at, 0.06f, 0.18f, {0.002f, 0.01f, 0.03f}, Filter::LowPass, 900.0f, 500.0f, 0.8f);
    }
    FadeOut(b, 0.08f);
    Normalize(b, 0.55f);
    return b;
}

// Hurt: a short yelp.
Buffer Hurt(Rng& rng) {
    Buffer b = Make(0.28f);
    Tone(b, 0.0f, 0.2f, 760.0f, 460.0f, 0.45f, {0.004f, 0.04f, 0.07f}, Wave::Triangle, 18.0f, 0.03f);
    Noise(b, rng, 0.0f, 0.1f, 0.18f, {0.003f, 0.01f, 0.05f}, Filter::BandPass, 1800.0f, 1200.0f, 1.0f);
    FadeOut(b, 0.05f);
    Normalize(b, 0.42f);
    return b;
}

// Defeated: a soft falling whimper and a puff (never gory).
Buffer Die(Rng& rng) {
    const float length = 0.8f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.5f, 520.0f, 220.0f, 0.4f, {0.01f, 0.1f, 0.18f}, Wave::Triangle, 7.0f, 0.03f);
    Noise(b, rng, 0.2f, 0.55f, 0.25f, {0.05f, 0.1f, 0.2f}, Filter::BandPass, 900.0f, 2400.0f, 0.8f);
    Echo(b, 0.11f, 0.25f, 0.2f);
    FadeOut(b, 0.15f);
    Normalize(b, 0.45f);
    return b;
}

// Player blow landing on fur: a soft padded thump.
Buffer Hit(Rng& rng) {
    Buffer b = Make(0.2f);
    Tone(b, 0.0f, 0.12f, 170.0f, 70.0f, 0.6f, {0.002f, 0.01f, 0.05f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.08f, 0.3f, {0.002f, 0.01f, 0.03f}, Filter::LowPass, 1400.0f, 600.0f, 0.8f);
    FadeOut(b, 0.04f);
    Normalize(b, 0.55f);
    return b;
}

// Spit: a wet pop and a short hiss of embers.
Buffer Spit(Rng& rng) {
    Buffer b = Make(0.4f);
    Tone(b, 0.0f, 0.08f, 420.0f, 180.0f, 0.5f, {0.002f, 0.01f, 0.04f}, Wave::Sine);
    Noise(b, rng, 0.02f, 0.3f, 0.35f, {0.005f, 0.04f, 0.12f}, Filter::HighPass, 2400.0f, 4200.0f, 0.7f);
    Crackle(b, rng, 0.05f, 0.3f, 50.0f, 0.2f, 0.008f, 3000.0f, 0.5f);
    FadeOut(b, 0.06f);
    Normalize(b, 0.5f);
    return b;
}

// Web: a soft silky "thwip".
Buffer Web(Rng& rng) {
    Buffer b = Make(0.3f);
    Noise(b, rng, 0.0f, 0.22f, 0.45f, {0.004f, 0.03f, 0.08f}, Filter::BandPass, 3200.0f, 1400.0f, 1.8f);
    Tone(b, 0.0f, 0.12f, 1300.0f, 700.0f, 0.18f, {0.003f, 0.02f, 0.05f}, Wave::Sine);
    FadeOut(b, 0.05f);
    Normalize(b, 0.42f);
    return b;
}

// Bow draw: a short wooden creak as the string comes back.
Buffer BowDraw(Rng& rng) {
    const float length = 0.45f;
    Buffer b = Make(length);
    Noise(b, rng, 0.0f, length, 0.35f, {0.05f, 0.25f, 0.12f}, Filter::BandPass, 500.0f, 900.0f, 3.5f);
    Tremolo(b, 0.0f, length, 38.0f, 0.6f);
    Tone(b, 0.0f, length, 170.0f, 230.0f, 0.12f, {0.06f, 0.25f, 0.12f}, Wave::Saw);
    LowPass(b, 2200.0f);
    FadeOut(b, 0.06f);
    Normalize(b, 0.35f);
    return b;
}

// Bow release: a plucked string twang and a short whoosh.
Buffer BowShoot(Rng& rng) {
    Buffer b = Make(0.5f);
    Tone(b, 0.0f, 0.35f, 196.0f, 188.0f, 0.45f, {0.001f, 0.01f, 0.09f}, Wave::Triangle, 9.0f, 0.01f);
    Tone(b, 0.0f, 0.2f, 392.0f, 380.0f, 0.18f, {0.001f, 0.005f, 0.05f}, Wave::Saw);
    Noise(b, rng, 0.02f, 0.3f, 0.3f, {0.01f, 0.05f, 0.12f}, Filter::BandPass, 2800.0f, 900.0f, 1.0f);
    FadeOut(b, 0.08f);
    Normalize(b, 0.5f);
    return b;
}

// Arrow impact: a dull thunk with a wooden click.
Buffer BowHit(Rng& rng) {
    Buffer b = Make(0.22f);
    Tone(b, 0.0f, 0.12f, 210.0f, 90.0f, 0.55f, {0.001f, 0.01f, 0.04f}, Wave::Sine);
    Noise(b, rng, 0.0f, 0.05f, 0.4f, {0.001f, 0.005f, 0.02f}, Filter::HighPass, 2600.0f, 1800.0f, 0.8f);
    FadeOut(b, 0.04f);
    Normalize(b, 0.5f);
    return b;
}

// Gold: two bright pings.
Buffer Coin(Rng& rng) {
    (void)rng;
    Buffer b = Make(0.45f);
    Tone(b, 0.0f, 0.12f, 1568.0f, 1568.0f, 0.35f, {0.002f, 0.02f, 0.06f}, Wave::Triangle);
    Tone(b, 0.07f, 0.3f, 2093.0f, 2093.0f, 0.35f, {0.002f, 0.03f, 0.12f}, Wave::Triangle);
    Tone(b, 0.07f, 0.3f, 4186.0f, 4186.0f, 0.08f, {0.002f, 0.02f, 0.08f}, Wave::Sine);
    FadeOut(b, 0.08f);
    Normalize(b, 0.4f);
    return b;
}

// Death sting: a slow, low descending minor phrase under a dark wash.
Buffer Death(Rng& rng) {
    const float length = 2.6f;
    Buffer b = Make(length);
    Tone(b, 0.0f, 0.9f, 392.0f, 392.0f, 0.3f, {0.04f, 0.3f, 0.4f}, Wave::Triangle, 4.0f, 0.006f);
    Tone(b, 0.45f, 0.9f, 311.1f, 311.1f, 0.3f, {0.04f, 0.3f, 0.45f}, Wave::Triangle, 4.0f, 0.006f);
    Tone(b, 0.9f, 1.6f, 261.6f, 255.0f, 0.32f, {0.05f, 0.4f, 0.7f}, Wave::Triangle, 4.0f, 0.008f);
    Tone(b, 0.9f, 1.6f, 130.8f, 128.0f, 0.22f, {0.08f, 0.4f, 0.8f}, Wave::Sine);
    Noise(b, rng, 0.0f, length, 0.12f, {0.4f, 0.6f, 0.9f}, Filter::LowPass, 600.0f, 200.0f, 0.7f);
    Echo(b, 0.21f, 0.35f, 0.3f);
    FadeOut(b, 0.4f);
    Normalize(b, 0.5f);
    return b;
}

// Respawn: a soft rising chime with a little shimmer.
Buffer Respawn(Rng& rng) {
    const float length = 1.6f;
    Buffer b = Make(length);
    const float notes[3] = {523.3f, 659.3f, 784.0f};
    for (int i = 0; i < 3; ++i) {
        Tone(b, 0.12f * static_cast<float>(i), 0.9f, notes[i], notes[i], 0.28f, {0.01f, 0.1f, 0.35f}, Wave::Triangle);
    }
    Noise(b, rng, 0.1f, 1.0f, 0.1f, {0.2f, 0.2f, 0.4f}, Filter::BandPass, 3000.0f, 6000.0f, 1.2f);
    Echo(b, 0.15f, 0.3f, 0.25f);
    FadeOut(b, 0.3f);
    Normalize(b, 0.45f);
    return b;
}

}  // namespace

std::vector<SkillSoundRecipe> WildlifeSoundRecipes() {
    return {
        {"wild/call", [](Rng& rng, int v) { return Call(rng, v); }, 2},
        {"wild/alert", [](Rng& rng, int) { return Alert(rng); }, 1},
        {"wild/growl", [](Rng& rng, int) { return Growl(rng); }, 1},
        {"wild/bite", [](Rng& rng, int) { return Bite(rng); }, 2},
        {"wild/charge", [](Rng& rng, int) { return Charge(rng); }, 1},
        {"wild/hurt", [](Rng& rng, int) { return Hurt(rng); }, 2},
        {"wild/die", [](Rng& rng, int) { return Die(rng); }, 1},
        {"wild/hit", [](Rng& rng, int) { return Hit(rng); }, 2},
        {"wild/spit", [](Rng& rng, int) { return Spit(rng); }, 2},
        {"wild/web", [](Rng& rng, int) { return Web(rng); }, 2},
        {"bow/draw", [](Rng& rng, int) { return BowDraw(rng); }, 1},
        {"bow/shoot", [](Rng& rng, int) { return BowShoot(rng); }, 2},
        {"bow/hit", [](Rng& rng, int) { return BowHit(rng); }, 2},
        {"ui/coin", [](Rng& rng, int) { return Coin(rng); }, 1},
        {"ui/death", [](Rng& rng, int) { return Death(rng); }, 1},
        {"ui/respawn", [](Rng& rng, int) { return Respawn(rng); }, 1},
    };
}

void RegisterWildlifeSounds(AudioSystem& audio) {
    for (const auto& r : WildlifeSoundRecipes()) audio.RegisterRecipe(r.name, r.render, r.variations);
}

}  // namespace elymon
