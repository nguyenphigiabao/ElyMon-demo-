#pragma once

#include <cstdint>
#include <vector>

// Small offline synthesizer for original, license-free sound effects (Phase 3.5H-D).
// Sounds are rendered once at startup into float buffers (mono, kRate Hz) and turned into
// raylib Sounds by AudioSystem; nothing here runs in the game loop.
//
// Building blocks, layered per sound:
//   Tone      - oscillator with pitch sweep, harmonics and an envelope
//   Noise     - white noise through a state-variable band/low/high-pass filter with a sweep
//   Crackle   - random short grains (fire crackle, ice ticks, sparks, debris)
//   Bubbles   - short rising sine chirps (water, poison)
//   Echo      - feedback delay for a sense of space
// plus Normalize/FadeOut to keep every sound below clipping.
namespace elymon::sfx {

inline constexpr int kRate = 44100;
using Buffer = std::vector<float>;

struct Rng {
    std::uint32_t state = 0x9E3779B9u;
    explicit Rng(std::uint32_t seed) : state(seed == 0 ? 0x9E3779B9u : seed) {}
    std::uint32_t Next();
    float Uniform();          // 0..1
    float Range(float lo, float hi);
    float Signed() { return Uniform() * 2.0f - 1.0f; }
};

struct Envelope {
    float attack = 0.005f;  // seconds
    float hold = 0.0f;
    float decay = 0.2f;     // exponential decay time constant after the hold
};

enum class Wave { Sine, Triangle, Saw, Square };
enum class Filter { LowPass, BandPass, HighPass };

Buffer Make(float seconds);
float Duration(const Buffer& b);

void Tone(Buffer& b, float start, float length, float freqStart, float freqEnd, float volume, Envelope env,
          Wave wave = Wave::Sine, float vibratoHz = 0.0f, float vibratoDepth = 0.0f);
// cutoff sweeps from cutoffStart to cutoffEnd (Hz); q = resonance (0.5 smooth .. 8 ringing).
void Noise(Buffer& b, Rng& rng, float start, float length, float volume, Envelope env, Filter filter, float cutoffStart,
           float cutoffEnd, float q = 0.8f);
// `density` grains per second, each `grainLength` seconds, filtered noise around `freq`.
void Crackle(Buffer& b, Rng& rng, float start, float length, float density, float volume, float grainLength, float freq,
             float freqSpread);
void Bubbles(Buffer& b, Rng& rng, float start, float length, float density, float volume, float freqLow, float freqHigh);
void Echo(Buffer& b, float delay, float feedback, float mix);
void LowPass(Buffer& b, float cutoff);
void FadeOut(Buffer& b, float seconds);
// Amplitude flutter (snake hiss, rattles): gain dips by `depth` at `rateHz`.
void Tremolo(Buffer& b, float start, float length, float rateHz, float depth);
// Seamless loop: crossfades the last `crossfade` seconds into the start and trims them.
void MakeLoopable(Buffer& b, float crossfade);
void Normalize(Buffer& b, float peak = 0.85f);

}  // namespace elymon::sfx
