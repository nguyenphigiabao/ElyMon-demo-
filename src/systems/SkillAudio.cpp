#include "systems/SkillAudio.h"

#include "systems/AudioSystem.h"
#include "systems/SfxSynth.h"

namespace elymon {

using namespace elymon::sfx;

void RegisterSkillSounds(AudioSystem& audio) {
    // --- Shared building blocks (D2) -------------------------------------------------------
    // Soft air whoosh: band-passed noise sweeping up then down.
    audio.RegisterRecipe("common/whoosh_soft", [](Rng& rng, int v) {
        Buffer b = Make(0.32f);
        const float f = 900.0f + 120.0f * static_cast<float>(v);
        Noise(b, rng, 0.0f, 0.32f, 0.9f, Envelope{0.07f, 0.02f, 0.08f}, Filter::BandPass, f * 0.6f, f * 1.8f, 1.2f);
        Normalize(b, 0.7f);
        FadeOut(b, 0.05f);
        return b;
    });
    // Heavy impact: low thump + noisy crack + short debris tail + small room.
    audio.RegisterRecipe("common/impact_heavy", [](Rng& rng, int v) {
        Buffer b = Make(0.7f);
        Tone(b, 0.0f, 0.35f, 120.0f - 8.0f * static_cast<float>(v), 42.0f, 1.0f, Envelope{0.002f, 0.01f, 0.09f}, Wave::Sine);
        Noise(b, rng, 0.0f, 0.12f, 0.8f, Envelope{0.001f, 0.0f, 0.03f}, Filter::BandPass, 2600.0f, 900.0f, 0.9f);
        Crackle(b, rng, 0.05f, 0.4f, 40.0f, 0.25f, 0.012f, 1800.0f, 0.6f);
        Echo(b, 0.07f, 0.3f, 0.25f);
        Normalize(b, 0.85f);
        FadeOut(b, 0.12f);
        return b;
    });
    // --- Fire / Red Fox (D3) ------------------------------------------------------------------
    // Common fire ingredients: "roar" = low-passed noise with a slow swell (body of the flame),
    // "crackle" = short band-passed grains (burning wood / embers), "whoosh" = band sweep.
    // Flame Shot cast: short, light flick of fire.
    audio.RegisterRecipe("fire/flame_shot_cast", [](Rng& rng, int v) {
        Buffer b = Make(0.28f);
        Noise(b, rng, 0.0f, 0.24f, 0.8f, Envelope{0.02f, 0.02f, 0.06f}, Filter::BandPass, 700.0f + 80.0f * v, 2200.0f, 1.1f);
        Noise(b, rng, 0.0f, 0.2f, 0.5f, Envelope{0.01f, 0.03f, 0.07f}, Filter::LowPass, 500.0f, 300.0f, 0.7f);
        Crackle(b, rng, 0.02f, 0.2f, 60.0f, 0.18f, 0.008f, 3200.0f, 0.5f);
        Normalize(b, 0.6f);
        FadeOut(b, 0.05f);
        return b;
    });
    // Flame Shot hit: soft "fwump" + a few crackles.
    audio.RegisterRecipe("fire/flame_shot_hit", [](Rng& rng, int v) {
        Buffer b = Make(0.35f);
        Noise(b, rng, 0.0f, 0.3f, 0.9f, Envelope{0.004f, 0.01f, 0.07f}, Filter::LowPass, 1400.0f - 100.0f * v, 260.0f, 0.9f);
        Tone(b, 0.0f, 0.12f, 160.0f, 70.0f, 0.4f, Envelope{0.002f, 0.0f, 0.04f});
        Crackle(b, rng, 0.03f, 0.25f, 50.0f, 0.22f, 0.01f, 2600.0f, 0.6f);
        Normalize(b, 0.65f);
        FadeOut(b, 0.06f);
        return b;
    });
    // Burn tick: one or two tiny crackles (very quiet in game).
    audio.RegisterRecipe("fire/burn_tick", [](Rng& rng, int) {
        Buffer b = Make(0.12f);
        Crackle(b, rng, 0.0f, 0.1f, 40.0f, 0.6f, 0.012f, 2200.0f, 0.5f);
        Normalize(b, 0.5f);
        return b;
    });
    // Fireball cast: thick whoosh + roaring swell.
    audio.RegisterRecipe("fire/fireball_cast", [](Rng& rng, int v) {
        Buffer b = Make(0.6f);
        Noise(b, rng, 0.0f, 0.5f, 0.9f, Envelope{0.04f, 0.05f, 0.12f}, Filter::BandPass, 400.0f + 40.0f * v, 1800.0f, 0.9f);
        Noise(b, rng, 0.0f, 0.55f, 0.8f, Envelope{0.06f, 0.08f, 0.14f}, Filter::LowPass, 700.0f, 250.0f, 1.2f);
        Tone(b, 0.0f, 0.3f, 110.0f, 70.0f, 0.25f, Envelope{0.02f, 0.02f, 0.08f}, Wave::Triangle);
        Crackle(b, rng, 0.05f, 0.45f, 50.0f, 0.2f, 0.01f, 2800.0f, 0.6f);
        Normalize(b, 0.75f);
        FadeOut(b, 0.08f);
        return b;
    });
    // Fireball explosion: deep boom, flash of noise, rolling roar and a crackling tail.
    audio.RegisterRecipe("fire/fireball_explode", [](Rng& rng, int v) {
        Buffer b = Make(1.3f);
        Tone(b, 0.0f, 0.5f, 95.0f - 6.0f * v, 36.0f, 1.0f, Envelope{0.002f, 0.02f, 0.14f});
        Noise(b, rng, 0.0f, 0.2f, 0.9f, Envelope{0.001f, 0.01f, 0.05f}, Filter::BandPass, 3200.0f, 800.0f, 0.8f);
        Noise(b, rng, 0.0f, 1.0f, 0.7f, Envelope{0.02f, 0.1f, 0.3f}, Filter::LowPass, 900.0f, 180.0f, 0.9f);
        Crackle(b, rng, 0.1f, 1.0f, 45.0f, 0.25f, 0.012f, 2400.0f, 0.7f);
        Echo(b, 0.09f, 0.3f, 0.3f);
        Normalize(b, 0.88f);
        FadeOut(b, 0.25f);
        return b;
    });
    // Flame Wave: a long breath of fire (roar that opens up), crackling all the way.
    audio.RegisterRecipe("fire/flame_wave", [](Rng& rng, int v) {
        Buffer b = Make(0.85f);
        Noise(b, rng, 0.0f, 0.8f, 1.0f, Envelope{0.05f, 0.25f, 0.18f}, Filter::BandPass, 300.0f + 30.0f * v, 1500.0f, 0.8f);
        Noise(b, rng, 0.0f, 0.8f, 0.7f, Envelope{0.08f, 0.25f, 0.2f}, Filter::LowPass, 400.0f, 900.0f, 1.0f);
        Crackle(b, rng, 0.05f, 0.75f, 70.0f, 0.22f, 0.01f, 3000.0f, 0.6f);
        Normalize(b, 0.8f);
        FadeOut(b, 0.15f);
        return b;
    });
    // Blazing Dash: fast swoosh + short roar.
    audio.RegisterRecipe("fire/blazing_dash", [](Rng& rng, int v) {
        Buffer b = Make(0.5f);
        Noise(b, rng, 0.0f, 0.4f, 1.0f, Envelope{0.02f, 0.03f, 0.1f}, Filter::BandPass, 2400.0f, 500.0f + 60.0f * v, 1.3f);
        Noise(b, rng, 0.02f, 0.45f, 0.7f, Envelope{0.05f, 0.05f, 0.12f}, Filter::LowPass, 600.0f, 250.0f, 1.0f);
        Crackle(b, rng, 0.05f, 0.4f, 50.0f, 0.18f, 0.01f, 2800.0f, 0.6f);
        Normalize(b, 0.78f);
        FadeOut(b, 0.08f);
        return b;
    });
    // Inferno charge (0.35 s): fire being drawn in - rising roar + rising crackle + charge tone.
    audio.RegisterRecipe("fire/inferno_charge", [](Rng& rng, int v) {
        Buffer b = Make(0.42f);
        Noise(b, rng, 0.0f, 0.4f, 1.0f, Envelope{0.3f, 0.06f, 0.04f}, Filter::BandPass, 250.0f, 1600.0f + 100.0f * v, 1.2f);
        Tone(b, 0.0f, 0.4f, 140.0f, 420.0f, 0.35f, Envelope{0.28f, 0.08f, 0.04f}, Wave::Triangle, 9.0f, 0.04f);
        Crackle(b, rng, 0.1f, 0.3f, 120.0f, 0.2f, 0.008f, 3400.0f, 0.5f);
        Normalize(b, 0.8f);
        return b;
    });
    // Inferno eruption: the biggest fire sound - double boom, wide roar, dense crackle, room.
    audio.RegisterRecipe("fire/inferno_burst", [](Rng& rng, int v) {
        Buffer b = Make(1.6f);
        Tone(b, 0.0f, 0.7f, 80.0f - 4.0f * v, 30.0f, 1.0f, Envelope{0.002f, 0.04f, 0.2f});
        Tone(b, 0.06f, 0.5f, 140.0f, 55.0f, 0.5f, Envelope{0.002f, 0.02f, 0.12f});
        Noise(b, rng, 0.0f, 0.25f, 1.0f, Envelope{0.001f, 0.02f, 0.07f}, Filter::BandPass, 3000.0f, 600.0f, 0.8f);
        Noise(b, rng, 0.0f, 1.4f, 0.9f, Envelope{0.03f, 0.25f, 0.4f}, Filter::LowPass, 1200.0f, 200.0f, 0.9f);
        Crackle(b, rng, 0.05f, 1.3f, 90.0f, 0.28f, 0.012f, 2600.0f, 0.7f);
        Echo(b, 0.11f, 0.35f, 0.35f);
        Normalize(b, 0.9f);
        FadeOut(b, 0.3f);
        return b;
    });
    // Inferno burning ring (3 s): crackling bed with a soft roar that dies out naturally.
    audio.RegisterRecipe("fire/inferno_burn", [](Rng& rng, int) {
        Buffer b = Make(3.3f);
        Noise(b, rng, 0.0f, 3.3f, 0.5f, Envelope{0.3f, 1.8f, 0.6f}, Filter::LowPass, 500.0f, 300.0f, 0.8f);
        Crackle(b, rng, 0.1f, 3.1f, 55.0f, 0.35f, 0.012f, 2500.0f, 0.7f);
        Normalize(b, 0.6f);
        FadeOut(b, 1.0f);
        return b;
    }, 2);
    // Charge interrupted: short sputter.
    audio.RegisterRecipe("fire/fizzle", [](Rng& rng, int) {
        Buffer b = Make(0.4f);
        Noise(b, rng, 0.0f, 0.35f, 0.7f, Envelope{0.005f, 0.02f, 0.1f}, Filter::HighPass, 3000.0f, 1200.0f, 0.8f);
        Crackle(b, rng, 0.0f, 0.3f, 40.0f, 0.3f, 0.01f, 1800.0f, 0.5f);
        Normalize(b, 0.55f);
        FadeOut(b, 0.1f);
        return b;
    }, 2);

    // Energy charge-up (Ultimate wind-up base): rising tone + rising filtered noise.
    audio.RegisterRecipe("common/charge_up", [](Rng& rng, int v) {
        Buffer b = Make(0.45f);
        const float base = 180.0f + 20.0f * static_cast<float>(v);
        Tone(b, 0.0f, 0.42f, base, base * 3.2f, 0.45f, Envelope{0.25f, 0.12f, 0.05f}, Wave::Triangle, 7.0f, 0.03f);
        Noise(b, rng, 0.0f, 0.42f, 0.6f, Envelope{0.3f, 0.08f, 0.04f}, Filter::BandPass, 400.0f, 3500.0f, 1.5f);
        Normalize(b, 0.7f);
        FadeOut(b, 0.03f);
        return b;
    });
}

}  // namespace elymon
