#include "systems/AudioSystem.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <thread>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace elymon {

namespace {

// ---------------------------------------------------------------------------------------------
// Legacy tool / UI sounds (Phase 2), unchanged.
// ---------------------------------------------------------------------------------------------
constexpr int kRate = 22050;
constexpr float kTwoPi = 6.28318530718f;
constexpr std::size_t kMaxVoices = 16;  // one-shot sounds playing at once
constexpr std::size_t kMaxLoops = 8;
constexpr int kAliasesPerVariation = 2;
constexpr float kLimiterKnee = 0.85f;

// raylib mixes in 32-bit float stereo and hands the buffer over before the device conversion.
void LimitMix(void* data, unsigned int frames) {
    float* samples = static_cast<float*>(data);
    for (unsigned int i = 0; i < frames * 2u; ++i) samples[i] = AudioSystem::SoftLimit(samples[i]);
}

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

Sound MakeSound(const std::vector<float>& samples, int rate) {
    std::vector<short> pcm(samples.size());
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const float v = std::clamp(samples[i], -1.0f, 1.0f);
        pcm[i] = static_cast<short>(v * 32000.0f);
    }
    Wave wave{};
    wave.frameCount = static_cast<unsigned int>(pcm.size());
    wave.sampleRate = static_cast<unsigned int>(rate);
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = pcm.data();  // LoadSoundFromWave copies the samples
    return LoadSoundFromWave(wave);
}

// "fire/fireball_cast_2" -> "fire/fireball_cast" (variation suffix removed).
std::string StripVariation(const std::string& name) {
    const std::size_t us = name.find_last_of('_');
    if (us == std::string::npos || us + 1 >= name.size()) return name;
    for (std::size_t i = us + 1; i < name.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(name[i]))) return name;
    }
    return name.substr(0, us);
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
    assetRoot_ = assetRoot;
    if (!assetRoot_.empty() && assetRoot_.back() != '/') assetRoot_ += '/';
    InitAudioDevice();
    ready_ = IsAudioDeviceReady();
    if (!ready_) {
        TraceLog(LOG_WARNING, "AUDIO: No audio device available, the game will run without sound");
        return;
    }
    master_ = std::clamp(masterVolume, 0.0f, 1.0f);
    SetMasterVolume(master_);
    AttachAudioMixedProcessor(LimitMix);

    int fromFiles = 0;
    for (std::size_t i = 0; i < sounds_.size(); ++i) {
        const SoundId id = static_cast<SoundId>(i);
        Sound sound{};
        for (const char* ext : {".wav", ".ogg"}) {
            const std::string path = assetRoot_ + "audio/" + FileName(id) + ext;
            if (FileExists(path.c_str())) {
                sound = LoadSound(path.c_str());
                if (sound.frameCount > 0) {
                    ++fromFiles;
                    break;
                }
            }
        }
        if (sound.frameCount == 0) sound = MakeSound(Synthesize(id), kRate);
        sounds_[i] = sound;
        loaded_[i] = sound.frameCount > 0;
    }
    TraceLog(LOG_INFO, "AUDIO: %d sounds ready (%d from files, the rest synthesized)", static_cast<int>(sounds_.size()),
             fromFiles);
}

float AudioSystem::SoftLimit(float sample) {
    const float level = std::fabs(sample);
    if (level <= kLimiterKnee) return sample;
    const float room = 1.0f - kLimiterKnee;
    return std::copysign(kLimiterKnee + room * std::tanh((level - kLimiterKnee) / room), sample);
}

std::vector<AudioSystem::SynthJob> AudioSystem::MakeSynthJobs(const RecipeMap& recipes,
                                                              const std::function<bool(const std::string&)>& skip) {
    std::vector<SynthJob> jobs;
    for (const auto& [name, recipe] : recipes) {
        if (skip && skip(name)) continue;
        for (int v = 0; v < recipe.second; ++v) jobs.push_back(SynthJob{name, v, &recipe.first, {}});
    }
    return jobs;
}

std::vector<AudioSystem::SynthJob> AudioSystem::RenderRecipes(std::vector<SynthJob> jobs, int threads) {
    auto render = [&jobs](std::size_t i) {
        SynthJob& job = jobs[i];
        // Same seed as the original single-threaded bank: one per name and take.
        sfx::Rng rng(static_cast<std::uint32_t>(std::hash<std::string>{}(job.name)) +
                     7919u * static_cast<std::uint32_t>(job.variation + 1));
        job.buffer = (*job.recipe)(rng, job.variation);
    };
    int workers = threads > 0 ? threads : static_cast<int>(std::thread::hardware_concurrency());
    workers = std::clamp(workers, 1, 8);
    if (workers == 1 || jobs.size() < 2) {
        for (std::size_t i = 0; i < jobs.size(); ++i) render(i);
        return jobs;
    }
    std::atomic<std::size_t> next{0};
    std::vector<std::thread> pool;
    for (int w = 0; w < workers; ++w) {
        pool.emplace_back([&]() {
            for (std::size_t i = next++; i < jobs.size(); i = next++) render(i);
        });
    }
    for (std::thread& t : pool) t.join();
    return jobs;
}

void AudioSystem::RegisterRecipe(const std::string& name, Recipe recipe, int variations) {
    recipes_[name] = {std::move(recipe), std::max(1, variations)};
}

void AudioSystem::AddVoices(Entry& entry, int aliasesPerVariation) {
    for (std::size_t v = 0; v < entry.bases.size(); ++v) {
        entry.voices.push_back(entry.bases[v]);
        entry.voiceVariation.push_back(static_cast<int>(v));
        for (int a = 0; a < aliasesPerVariation; ++a) {
            entry.voices.push_back(LoadSoundAlias(entry.bases[v]));
            entry.voiceVariation.push_back(static_cast<int>(v));
        }
    }
}

void AudioSystem::LoadBank() {
    if (!ready_) return;
    // 1) Files: assets/audio/sfx/**.wav|ogg (CC0 / original recordings, see AUDIO_ASSET_MANIFEST.md).
    const std::string dir = assetRoot_ + "audio/sfx";
    if (DirectoryExists(dir.c_str())) {
        FilePathList files = LoadDirectoryFilesEx(dir.c_str(), ".wav;.ogg", true);
        std::vector<std::string> paths(files.paths, files.paths + files.count);
        UnloadDirectoryFiles(files);
        std::sort(paths.begin(), paths.end());  // _1, _2, ... in order
        for (std::string path : paths) {
            std::replace(path.begin(), path.end(), '\\', '/');
            const std::size_t at = path.find("audio/sfx/");
            if (at == std::string::npos) continue;
            std::string rel = path.substr(at + 10);
            rel = rel.substr(0, rel.find_last_of('.'));
            const std::string name = StripVariation(rel);
            Sound s = LoadSound(path.c_str());
            if (s.frameCount == 0) {
                TraceLog(LOG_WARNING, "AUDIO: could not load '%s'", path.c_str());
                continue;
            }
            Entry& e = bank_[name];
            e.bases.push_back(s);
            e.fromFile = true;
            ++fileSounds_;
        }
    }
    // 2) Recipes for every name that has no file. Rendering the samples is pure CPU work with its
    //    own seeded Rng per take, so it runs on worker threads; the raylib sounds are then created
    //    here, in the original order. The samples are identical to a single-threaded render.
    const std::vector<SynthJob> jobs =
        RenderRecipes(MakeSynthJobs(recipes_, [this](const std::string& name) { return bank_.count(name) != 0; }), 0);
    for (const SynthJob& job : jobs) {
        Entry& e = bank_[job.name];
        if (!job.buffer.empty()) e.bases.push_back(MakeSound(job.buffer, sfx::kRate));
    }
    for (auto& [name, e] : bank_) AddVoices(e, kAliasesPerVariation);
    TraceLog(LOG_INFO, "AUDIO: sound bank ready - %d named sounds (%d files, %d synthesized recipes)",
             static_cast<int>(bank_.size()), fileSounds_, static_cast<int>(recipes_.size()));
}

void AudioSystem::SetVolumes(float master, float sfx, float music) {
    master_ = std::clamp(master, 0.0f, 1.0f);
    const float newSfx = std::clamp(sfx, 0.0f, 1.0f);
    if (ready_ && std::fabs(newSfx - sfx_) > 1e-4f) {
        // One-shots already playing (or paused under a menu) follow the SFX slider at once;
        // loops pick it up in Update() through Gain().
        for (const Active& a : active_) {
            SetSoundVolume(a.entry->voices[static_cast<std::size_t>(a.voice)], std::clamp(a.baseGain * newSfx, 0.0f, 1.0f));
        }
    }
    sfx_ = newSfx;
    music_ = std::clamp(music, 0.0f, 1.0f);  // no music track yet; kept for the music pass
    if (ready_) SetMasterVolume(master_);
}

float AudioSystem::Gain(const SoundParams& p, float* pan) const {
    float gain = p.volume * sfx_;
    if (pan != nullptr) *pan = 0.0f;
    if (p.positional) {
        const float dx = p.position.x - listener_.x;
        const float dy = p.position.y - listener_.y;
        const float d = std::sqrt(dx * dx + dy * dy);
        // Full volume on screen, fading out to silence well off screen.
        const float k = std::clamp((d - 520.0f) / (1700.0f - 520.0f), 0.0f, 1.0f);
        gain *= 1.0f - k;
        if (pan != nullptr) *pan = std::clamp(dx / 900.0f, -0.55f, 0.55f);
    }
    return std::clamp(gain, 0.0f, 1.0f);
}

int AudioSystem::PickVoice(Entry& entry) {
    if (entry.voices.empty()) return -1;
    std::vector<int> free;
    for (std::size_t i = 0; i < entry.voices.size(); ++i) {
        // A loop keeps its voice even in the instant between two repeats, and a one-shot paused
        // under a menu ("not playing" to raylib) keeps its voice until it is resumed.
        const int index = static_cast<int>(i);
        const bool looping = std::any_of(loops_.begin(), loops_.end(), [&](const Loop& l) {
            return l.entry == &entry && l.voice == index;
        });
        const bool paused = worldPaused_ && std::any_of(active_.begin(), active_.end(), [&](const Active& a) {
                                return a.entry == &entry && a.voice == index;
                            });
        if (!looping && !paused && !IsSoundPlaying(entry.voices[i])) free.push_back(index);
    }
    if (free.empty()) return -1;
    std::uniform_int_distribution<std::size_t> pick(0, free.size() - 1);
    return free[pick(rng_)];
}

bool AudioSystem::MakeRoom(SoundPriority priority) {
    if (!worldPaused_) {  // paused voices report "not playing" but must be resumed later
        active_.erase(std::remove_if(active_.begin(), active_.end(),
                                     [](const Active& a) { return !IsSoundPlaying(a.entry->voices[static_cast<std::size_t>(a.voice)]); }),
                      active_.end());
    }
    // The cap is global: looping beds count against it too (they are never stolen). Ambient
    // environment beds (Phase 4A) have their own small pool and are left out.
    const std::size_t beds = static_cast<std::size_t>(std::count_if(
        loops_.begin(), loops_.end(), [](const Loop& l) { return l.params.priority != SoundPriority::Ambient; }));
    if (active_.size() + beds < kMaxVoices) return true;
    // Steal the least important, oldest voice if it does not outrank the new sound.
    auto victim = std::min_element(active_.begin(), active_.end(), [](const Active& a, const Active& b) {
        return a.priority != b.priority ? a.priority < b.priority : a.started < b.started;
    });
    if (victim == active_.end() || victim->priority > priority) return false;
    StopSound(victim->entry->voices[static_cast<std::size_t>(victim->voice)]);
    active_.erase(victim);
    return true;
}

bool AudioSystem::Play(const std::string& name, const SoundParams& p) {
    if (!ready_ || muted_) return false;
    auto it = bank_.find(name);
    if (it == bank_.end()) return false;
    Entry& e = it->second;
    if (clock_ - e.lastPlay < p.minInterval) return false;
    int playing = 0;
    for (const Sound& v : e.voices) playing += IsSoundPlaying(v) ? 1 : 0;
    if (playing >= p.maxVoices) return false;
    float pan = 0.0f;
    std::uniform_real_distribution<float> unit(-1.0f, 1.0f);
    const float gain = Gain(p, &pan) * (1.0f + p.volumeJitter * unit(rng_));
    if (gain <= 0.005f) return false;  // too far away to hear
    if (!MakeRoom(p.priority)) return false;
    const int voice = PickVoice(e);
    if (voice < 0) return false;
    Sound& s = e.voices[static_cast<std::size_t>(voice)];
    SetSoundVolume(s, std::clamp(gain, 0.0f, 1.0f));
    SetSoundPitch(s, std::clamp(p.pitch, 0.25f, 4.0f) * (1.0f + p.pitchJitter * unit(rng_)));
    SetSoundPan(s, pan);
    PlaySound(s);
    const float base = sfx_ > 0.0f ? std::clamp(gain, 0.0f, 1.0f) / sfx_ : 0.0f;
    active_.push_back(Active{&e, voice, p.priority, clock_, base});
    e.lastPlay = clock_;
    return true;
}

void AudioSystem::Play(SoundId id, float volume, float pitchJitter) {
    const std::size_t i = static_cast<std::size_t>(id);
    if (!ready_ || muted_ || i >= sounds_.size() || !loaded_[i]) return;
    std::uniform_real_distribution<float> jitter(-pitchJitter, pitchJitter);
    SetSoundPitch(sounds_[i], 1.0f + jitter(rng_));
    SetSoundVolume(sounds_[i], std::clamp(volume * sfx_, 0.0f, 1.0f));
    PlaySound(sounds_[i]);
}

int AudioSystem::StartLoop(const std::string& name, const SoundParams& params, float fadeIn) {
    if (!ready_) return 0;
    const bool ambient = params.priority == SoundPriority::Ambient;
    const auto count = std::count_if(loops_.begin(), loops_.end(),
                                     [&](const Loop& l) { return (l.params.priority == SoundPriority::Ambient) == ambient; });
    if (ambient ? count >= kMaxAmbientLoops : static_cast<std::size_t>(count) >= kMaxLoops) return 0;
    auto it = bank_.find(name);
    if (it == bank_.end() || (!ambient && !MakeRoom(params.priority))) return 0;
    const int voice = PickVoice(it->second);
    if (voice < 0) return 0;
    Loop l;
    l.handle = nextLoop_++;
    l.entry = &it->second;
    l.voice = voice;
    l.params = params;
    l.fade = fadeIn > 0.0f ? 0.0f : 1.0f;
    l.fadeSpeed = fadeIn > 0.0f ? 1.0f / fadeIn : 1000.0f;
    Sound& s = l.entry->voices[static_cast<std::size_t>(voice)];
    SetSoundVolume(s, 0.0f);
    PlaySound(s);
    loops_.push_back(l);
    return l.handle;
}

void AudioSystem::SetLoopPosition(int handle, Vector2 position) {
    for (Loop& l : loops_) {
        if (l.handle == handle) l.params.position = position;
    }
}

void AudioSystem::SetLoopVolume(int handle, float volume) {
    for (Loop& l : loops_) {
        if (l.handle == handle) l.params.volume = std::max(0.0f, volume);
    }
}

bool AudioSystem::LoopActive(int handle) const {
    return handle != 0 && std::any_of(loops_.begin(), loops_.end(), [&](const Loop& l) { return l.handle == handle; });
}

void AudioSystem::StopLoop(int handle, float fadeOut) {
    for (Loop& l : loops_) {
        if (l.handle == handle) l.fadeSpeed = -1.0f / std::max(0.01f, fadeOut);
    }
}

void AudioSystem::Update(float dt) {
    if (worldPaused_) return;
    clock_ += dt;
    if (!ready_) return;
    for (Loop& l : loops_) {
        l.fade = std::clamp(l.fade + l.fadeSpeed * dt, 0.0f, 1.0f);
        Sound& s = l.entry->voices[static_cast<std::size_t>(l.voice)];
        if (l.fadeSpeed < 0.0f && l.fade <= 0.0f) {
            StopSound(s);
            l.handle = 0;
            continue;
        }
        float pan = 0.0f;
        SetSoundVolume(s, muted_ ? 0.0f : Gain(l.params, &pan) * l.fade);
        SetSoundPan(s, pan);
        if (!IsSoundPlaying(s)) PlaySound(s);  // re-trigger: simple seamless-enough loop for noisy beds
    }
    loops_.erase(std::remove_if(loops_.begin(), loops_.end(), [](const Loop& l) { return l.handle == 0; }), loops_.end());
}

void AudioSystem::SetWorldPaused(bool paused) {
    if (paused == worldPaused_) return;
    if (ready_) {
        auto apply = [paused](const Sound& s) {
            if (paused) PauseSound(s);
            else ResumeSound(s);
        };
        if (paused) {  // forget finished one-shots first so they are not touched later
            active_.erase(std::remove_if(active_.begin(), active_.end(), [](const Active& a) {
                              return !IsSoundPlaying(a.entry->voices[static_cast<std::size_t>(a.voice)]);
                          }),
                          active_.end());
        }
        for (const Active& a : active_) apply(a.entry->voices[static_cast<std::size_t>(a.voice)]);
        for (const Loop& l : loops_) apply(l.entry->voices[static_cast<std::size_t>(l.voice)]);
    }
    worldPaused_ = paused;
}

void AudioSystem::StopWorld() {
    if (ready_) {
        for (const Active& a : active_) StopSound(a.entry->voices[static_cast<std::size_t>(a.voice)]);
        for (const Loop& l : loops_) StopSound(l.entry->voices[static_cast<std::size_t>(l.voice)]);
    }
    active_.clear();
    loops_.clear();
}

int AudioSystem::ActiveVoices() const {
    int n = static_cast<int>(loops_.size());
    for (const Active& a : active_) n += IsSoundPlaying(a.entry->voices[static_cast<std::size_t>(a.voice)]) ? 1 : 0;
    return n;
}

void AudioSystem::Shutdown() {
    for (std::size_t i = 0; i < sounds_.size(); ++i) {
        if (loaded_[i]) UnloadSound(sounds_[i]);
        loaded_[i] = false;
    }
    for (auto& [name, e] : bank_) {
        for (std::size_t i = 0; i < e.voices.size(); ++i) {
            // Aliases share the base sample data: unload them first, then the bases.
            bool isBase = std::find_if(e.bases.begin(), e.bases.end(), [&](const Sound& b) {
                              return b.stream.buffer == e.voices[i].stream.buffer;
                          }) != e.bases.end();
            if (!isBase) UnloadSoundAlias(e.voices[i]);
        }
        for (Sound& b : e.bases) UnloadSound(b);
    }
    bank_.clear();
    active_.clear();
    loops_.clear();
    if (ready_) {
        DetachAudioMixedProcessor(LimitMix);
        CloseAudioDevice();
    }
    ready_ = false;
}

AudioSystem::~AudioSystem() { Shutdown(); }

}  // namespace elymon
