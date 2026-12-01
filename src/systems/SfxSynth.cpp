#include "systems/SfxSynth.h"

#include <algorithm>
#include <cmath>

namespace elymon::sfx {

namespace {
constexpr float kTwoPi = 6.28318530718f;

float EnvAt(const Envelope& e, float t) {
    if (t < e.attack) return e.attack > 0.0f ? t / e.attack : 1.0f;
    t -= e.attack;
    if (t < e.hold) return 1.0f;
    t -= e.hold;
    return e.decay > 0.0f ? std::exp(-t / e.decay) : 0.0f;
}

std::size_t Index(float seconds) { return static_cast<std::size_t>(std::max(0.0f, seconds) * static_cast<float>(kRate)); }

float Osc(Wave w, float phase) {
    const float p = phase - std::floor(phase);  // 0..1
    switch (w) {
        case Wave::Sine: return std::sin(kTwoPi * p);
        case Wave::Triangle: return 4.0f * std::fabs(p - 0.5f) - 1.0f;
        case Wave::Saw: return 2.0f * p - 1.0f;
        case Wave::Square: return p < 0.5f ? 1.0f : -1.0f;
    }
    return 0.0f;
}

// Chamberlin state-variable filter, one sample.
struct Svf {
    float low = 0.0f;
    float band = 0.0f;
    float Process(float in, float cutoff, float q, Filter mode) {
        const float f = std::clamp(2.0f * std::sin(3.14159265f * std::min(cutoff, kRate * 0.45f) / kRate), 0.0001f, 1.4f);
        const float damp = 1.0f / std::max(0.5f, q);
        low += f * band;
        const float high = in - low - damp * band;
        band += f * high;
        switch (mode) {
            case Filter::LowPass: return low;
            case Filter::BandPass: return band;
            case Filter::HighPass: return high;
        }
        return low;
    }
};
}  // namespace

std::uint32_t Rng::Next() {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
}
float Rng::Uniform() { return static_cast<float>(Next() & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu); }
float Rng::Range(float lo, float hi) { return lo + (hi - lo) * Uniform(); }

Buffer Make(float seconds) { return Buffer(Index(seconds), 0.0f); }
float Duration(const Buffer& b) { return static_cast<float>(b.size()) / static_cast<float>(kRate); }

void Tone(Buffer& b, float start, float length, float freqStart, float freqEnd, float volume, Envelope env, Wave wave,
          float vibratoHz, float vibratoDepth) {
    const std::size_t s0 = Index(start);
    const std::size_t n = Index(length);
    float phase = 0.0f;
    for (std::size_t i = 0; i < n && s0 + i < b.size(); ++i) {
        const float t = static_cast<float>(i) / kRate;
        const float k = static_cast<float>(i) / static_cast<float>(std::max<std::size_t>(1, n));
        // Exponential sweep sounds natural for pitch drops / rises.
        float freq = freqStart * std::pow(std::max(1.0f, freqEnd) / std::max(1.0f, freqStart), k);
        if (vibratoHz > 0.0f) freq *= 1.0f + vibratoDepth * std::sin(kTwoPi * vibratoHz * t);
        phase += freq / kRate;
        b[s0 + i] += Osc(wave, phase) * EnvAt(env, t) * volume;
    }
}

void Noise(Buffer& b, Rng& rng, float start, float length, float volume, Envelope env, Filter filter, float cutoffStart,
           float cutoffEnd, float q) {
    const std::size_t s0 = Index(start);
    const std::size_t n = Index(length);
    Svf svf;
    for (std::size_t i = 0; i < n && s0 + i < b.size(); ++i) {
        const float t = static_cast<float>(i) / kRate;
        const float k = static_cast<float>(i) / static_cast<float>(std::max<std::size_t>(1, n));
        const float cutoff = cutoffStart * std::pow(std::max(20.0f, cutoffEnd) / std::max(20.0f, cutoffStart), k);
        b[s0 + i] += svf.Process(rng.Signed(), cutoff, q, filter) * EnvAt(env, t) * volume;
    }
}

void Crackle(Buffer& b, Rng& rng, float start, float length, float density, float volume, float grainLength, float freq,
             float freqSpread) {
    const int count = static_cast<int>(density * length);
    for (int g = 0; g < count; ++g) {
        const float at = start + rng.Uniform() * length;
        const float f = std::max(80.0f, freq * (1.0f + freqSpread * rng.Signed()));
        const float vol = volume * rng.Range(0.35f, 1.0f);
        Noise(b, rng, at, grainLength, vol, Envelope{0.0008f, 0.0f, grainLength * 0.3f}, Filter::BandPass, f, f * 0.8f, 2.5f);
    }
}

void Bubbles(Buffer& b, Rng& rng, float start, float length, float density, float volume, float freqLow, float freqHigh) {
    const int count = static_cast<int>(density * length);
    for (int g = 0; g < count; ++g) {
        const float at = start + rng.Uniform() * length;
        const float f = rng.Range(freqLow, freqHigh);
        const float len = rng.Range(0.03f, 0.07f);
        Tone(b, at, len, f, f * rng.Range(1.6f, 2.4f), volume * rng.Range(0.4f, 1.0f), Envelope{0.002f, 0.0f, len * 0.4f});
    }
}

void Echo(Buffer& b, float delay, float feedback, float mix) {
    const std::size_t d = std::max<std::size_t>(1, Index(delay));
    Buffer wet(b.size(), 0.0f);
    for (std::size_t i = d; i < b.size(); ++i) wet[i] = (b[i - d] + wet[i - d]) * feedback;
    for (std::size_t i = 0; i < b.size(); ++i) b[i] += wet[i] * mix;
}

void LowPass(Buffer& b, float cutoff) {
    Svf svf;
    for (float& s : b) s = svf.Process(s, cutoff, 0.7f, Filter::LowPass);
}

void FadeOut(Buffer& b, float seconds) {
    const std::size_t n = std::min(b.size(), Index(seconds));
    for (std::size_t i = 0; i < n; ++i) {
        const float k = static_cast<float>(i) / static_cast<float>(std::max<std::size_t>(1, n));
        b[b.size() - 1 - i] *= k;
    }
}

void Tremolo(Buffer& b, float start, float length, float rateHz, float depth) {
    const std::size_t i0 = std::min(b.size(), Index(start));
    const std::size_t i1 = std::min(b.size(), Index(start + length));
    for (std::size_t i = i0; i < i1; ++i) {
        const float t = static_cast<float>(i - i0) / static_cast<float>(kRate);
        b[i] *= 1.0f - depth * 0.5f * (1.0f + std::sin(kTwoPi * rateHz * t));
    }
}

void MakeLoopable(Buffer& b, float crossfade) {
    // Fold the tail onto the head with an equal-power crossfade, then drop the tail: the last
    // sample now flows into the first one.
    const std::size_t n = std::min(b.size() / 2, Index(crossfade));
    if (n == 0) return;
    const std::size_t tail = b.size() - n;
    for (std::size_t i = 0; i < n; ++i) {
        const float k = static_cast<float>(i) / static_cast<float>(n);
        b[i] = b[i] * std::sin(k * kTwoPi * 0.25f) + b[tail + i] * std::cos(k * kTwoPi * 0.25f);
    }
    b.resize(tail);
}

void Normalize(Buffer& b, float peak) {
    float m = 0.0f;
    for (float s : b) m = std::max(m, std::fabs(s));
    if (m < 1e-6f) return;
    const float k = peak / m;
    for (float& s : b) s *= k;
}

}  // namespace elymon::sfx
