#include "systems/AudioSystem.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace elymon {

namespace {

constexpr int kRate = 22050;
constexpr float kTwoPi = 6.28318530718f;

// Tiny deterministic noise source for the synthesizer.
struct Noise {
    std::uint32_t state = 0x12345678u;
    float Next() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return static_cast<float>(state & 0xFFFFu) / 32767.5f - 1.0f;
    }
};

std::vector<float> Silence(float seconds) {
    return std::vector<float>(static_cast<std::size_t>(seconds * kRate), 0.0f);
}

void AddTone(std::vector<float>& buffer, float start, float length, float freqStart, float freqEnd, float volume,
             float decay, float harmonics = 0.0f) {
    const std::size_t s0 = static_cast<std::size_t>(start * kRate);
    const std::size_t n = static_cast<std::size_t>(length * kRate);
    float phase = 0.0f;
    for (std::size_t i = 0; i < n && s0 + i < buffer.size(); ++i) {
        const float t = static_cast<float>(i) / kRate;
        const float k = static_cast<float>(i) / static_cast<float>(n);
        const float freq = freqStart + (freqEnd - freqStart) * k;
        phase += kTwoPi * freq / kRate;
        const float attack = std::min(1.0f, t * 400.0f);
        const float env = attack * std::exp(-decay * t);
        float v = std::sin(phase) + harmonics * std::sin(phase * 2.0f) + harmonics * 0.5f * std::sin(phase * 3.0f);
        buffer[s0 + i] += v * env * volume;
    }
}

void AddNoise(std::vector<float>& buffer, float start, float length, float volume, float decay, float smoothing,
              std::uint32_t seed) {
    Noise noise;
    noise.state = seed;
    const std::size_t s0 = static_cast<std::size_t>(start * kRate);
    const std::size_t n = static_cast<std::size_t>(length * kRate);
    float low = 0.0f;
    for (std::size_t i = 0; i < n && s0 + i < buffer.size(); ++i) {
        const float t = static_cast<float>(i) / kRate;
        low += (noise.Next() - low) * smoothing;  // one-pole low-pass
        const float env = std::min(1.0f, t * 300.0f) * std::exp(-decay * t);
        buffer[s0 + i] += low * env * volume;
    }
}

std::vector<float> Synthesize(SoundId id) {
    switch (id) {
        case SoundId::Swing: {
            auto b = Silence(0.16f);
            AddNoise(b, 0.0f, 0.16f, 0.55f, 14.0f, 0.18f, 11u);
            return b;
        }
        case SoundId::GatherWood: {
            auto b = Silence(0.22f);
            AddTone(b, 0.0f, 0.22f, 190.0f, 95.0f, 0.75f, 22.0f, 0.35f);
            AddNoise(b, 0.0f, 0.06f, 0.6f, 60.0f, 0.5f, 7u);
            return b;
        }
        case SoundId::GatherStone: {
            auto b = Silence(0.2f);
            AddTone(b, 0.0f, 0.2f, 1240.0f, 1180.0f, 0.35f, 32.0f, 0.0f);
            AddTone(b, 0.0f, 0.2f, 1860.0f, 1800.0f, 0.22f, 40.0f, 0.0f);
            AddNoise(b, 0.0f, 0.05f, 0.6f, 80.0f, 0.9f, 3u);
            return b;
        }
        case SoundId::Deny: {
            auto b = Silence(0.18f);
            AddTone(b, 0.0f, 0.18f, 140.0f, 110.0f, 0.5f, 12.0f, 0.6f);
            return b;
        }
        case SoundId::Craft: {
            auto b = Silence(0.42f);
            AddTone(b, 0.0f, 0.2f, 660.0f, 660.0f, 0.45f, 10.0f, 0.3f);
            AddTone(b, 0.11f, 0.3f, 990.0f, 990.0f, 0.45f, 8.0f, 0.3f);
            return b;
        }
        case SoundId::LevelUp: {
            auto b = Silence(0.9f);
            const float notes[4] = {523.25f, 659.25f, 783.99f, 1046.5f};
            for (int i = 0; i < 4; ++i) {
                const float start = 0.085f * static_cast<float>(i);
                AddTone(b, start, i == 3 ? 0.8f : 0.3f, notes[i], notes[i], 0.38f, i == 3 ? 4.0f : 9.0f, 0.25f);
            }
            return b;
        }
        case SoundId::TierUp: {
            auto b = Silence(0.7f);
            AddTone(b, 0.0f, 0.7f, 880.0f, 880.0f, 0.35f, 5.0f, 0.2f);
            AddTone(b, 0.0f, 0.7f, 1318.5f, 1318.5f, 0.25f, 5.0f, 0.2f);
            return b;
        }
        case SoundId::UiClick: {
            auto b = Silence(0.05f);
            AddTone(b, 0.0f, 0.05f, 1700.0f, 1500.0f, 0.3f, 70.0f, 0.0f);
            return b;
        }
        case SoundId::Count: break;
    }
    return Silence(0.01f);
}

Sound MakeSound(const std::vector<float>& samples) {
    std::vector<short> pcm(samples.size());
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const float v = std::clamp(samples[i], -1.0f, 1.0f);
        pcm[i] = static_cast<short>(v * 32000.0f);
    }
    Wave wave{};
    wave.frameCount = static_cast<unsigned int>(pcm.size());
    wave.sampleRate = kRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = pcm.data();  // LoadSoundFromWave copies the samples
    return LoadSoundFromWave(wave);
}

}  // namespace

const char* AudioSystem::FileName(SoundId id) {
    switch (id) {
        case SoundId::Swing: return "swing";
        case SoundId::GatherWood: return "gather_wood";
        case SoundId::GatherStone: return "gather_stone";
        case SoundId::Deny: return "deny";
        case SoundId::Craft: return "craft";
        case SoundId::LevelUp: return "level_up";
        case SoundId::TierUp: return "tier_up";
        case SoundId::UiClick: return "ui_click";
        case SoundId::Count: break;
    }
    return "unknown";
}

void AudioSystem::Init(const std::string& assetRoot, float masterVolume) {
    InitAudioDevice();
    ready_ = IsAudioDeviceReady();
    if (!ready_) {
        TraceLog(LOG_WARNING, "AUDIO: No audio device available, the game will run without sound");
        return;
    }
    SetMasterVolume(std::clamp(masterVolume, 0.0f, 1.0f));

    int fromFiles = 0;
    for (std::size_t i = 0; i < sounds_.size(); ++i) {
        const SoundId id = static_cast<SoundId>(i);
        Sound sound{};
        for (const char* ext : {".wav", ".ogg"}) {
            const std::string path = assetRoot + "audio/" + FileName(id) + ext;
            if (FileExists(path.c_str())) {
                sound = LoadSound(path.c_str());
                if (sound.frameCount > 0) {
                    ++fromFiles;
                    break;
                }
            }
        }
        if (sound.frameCount == 0) sound = MakeSound(Synthesize(id));
        sounds_[i] = sound;
        loaded_[i] = sound.frameCount > 0;
    }
    TraceLog(LOG_INFO, "AUDIO: %d sounds ready (%d from files, the rest synthesized)", static_cast<int>(sounds_.size()),
             fromFiles);
}

void AudioSystem::Play(SoundId id, float volume, float pitchJitter) {
    const std::size_t i = static_cast<std::size_t>(id);
    if (!ready_ || i >= sounds_.size() || !loaded_[i]) return;
    std::uniform_real_distribution<float> jitter(-pitchJitter, pitchJitter);
    SetSoundPitch(sounds_[i], 1.0f + jitter(rng_));
    SetSoundVolume(sounds_[i], std::clamp(volume, 0.0f, 1.0f));
    PlaySound(sounds_[i]);
}

void AudioSystem::Shutdown() {
    for (std::size_t i = 0; i < sounds_.size(); ++i) {
        if (loaded_[i]) UnloadSound(sounds_[i]);
        loaded_[i] = false;
    }
    if (ready_) CloseAudioDevice();
    ready_ = false;
}

AudioSystem::~AudioSystem() { Shutdown(); }

}  // namespace elymon
