#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "raylib.h"
#include "systems/SfxSynth.h"

namespace elymon {

enum class SoundId { Swing, GatherWood, GatherStone, Deny, Craft, LevelUp, TierUp, UiClick, Count };

// Who wins when too many sounds want to play at once (higher = more important).
enum class SoundPriority : int { Ambient = 0, Basic = 1, Status = 2, Impact = 3, Skill = 4, Ultimate = 5, Ui = 6 };

struct SoundParams {
    float volume = 1.0f;
    float pitchJitter = 0.05f;    // +/- fraction
    float pitch = 1.0f;           // base pitch (Phase 4B: each wild species has its own voice)
    float volumeJitter = 0.08f;   // +/- fraction
    SoundPriority priority = SoundPriority::Skill;
    float minInterval = 0.0f;     // seconds between two plays of the same name (spam guard)
    int maxVoices = 3;            // simultaneous plays of the same name
    bool positional = false;      // attenuate / pan by distance to the listener
    Vector2 position{0.0f, 0.0f};
};

// raylib audio with graceful fallback (GAME_DESIGN.md section 27) and, since Phase 3.5H-D,
// a named sound bank for skills and combat:
//  - assets/audio/sfx/<group>/<name>[_<n>].wav|ogg are loaded once at startup; "_1", "_2"...
//    are variations of the same sound (played at random). Files replace the synthesized
//    version of the same name.
//  - Sounds without a file are rendered by a registered synth recipe (systems/SfxSynth).
//  - Polyphony through raylib sound aliases, a global voice limit with priorities, a
//    per-name cooldown and voice cap, distance attenuation and stereo pan, looping sounds
//    with fade in/out, and Master / SFX / Music volume (Settings).
//  - The legacy SoundId sounds (tools, UI) keep working and use the same mixer.
// If no audio device is available the game simply stays silent.
class AudioSystem {
public:
    // Output safety: samples up to the knee pass unchanged, louder peaks (several big skills at
    // once) are rounded off so the mix never hard-clips. Applied to the final mixed signal.
    static float SoftLimit(float sample);

    using Recipe = std::function<sfx::Buffer(sfx::Rng&, int variation)>;
    using RecipeMap = std::unordered_map<std::string, std::pair<Recipe, int>>;

    // Synthesized takes rendered at load time (D7: on worker threads, same samples as one thread).
    struct SynthJob {
        std::string name;
        int variation = 0;
        const Recipe* recipe = nullptr;
        sfx::Buffer buffer;
    };
    static std::vector<SynthJob> MakeSynthJobs(const RecipeMap& recipes,
                                               const std::function<bool(const std::string&)>& skip = {});
    static std::vector<SynthJob> RenderRecipes(std::vector<SynthJob> jobs, int threads);  // 0 = auto (max 8)

    AudioSystem() = default;
    ~AudioSystem();
    AudioSystem(const AudioSystem&) = delete;
    AudioSystem& operator=(const AudioSystem&) = delete;

    void Init(const std::string& assetRoot, float masterVolume);
    // Recipes must be registered before LoadBank(); variations = how many takes to render.
    void RegisterRecipe(const std::string& name, Recipe recipe, int variations = 3);
    const std::unordered_map<std::string, std::pair<Recipe, int>>& Recipes() const { return recipes_; }
    void LoadBank();  // loads files + renders recipes (call once, after Init)
    void Update(float dt);  // loops, fades; call once per frame

    void Play(SoundId id, float volume = 1.0f, float pitchJitter = 0.06f);
    // Returns false when the sound does not exist, is muted, rate-limited or lost the voice fight.
    bool Play(const std::string& name, const SoundParams& params = {});
    bool Has(const std::string& name) const { return bank_.count(name) != 0; }

    // Looping sounds (burning ground, auras). Returns a handle (0 = failed).
    int StartLoop(const std::string& name, const SoundParams& params, float fadeIn = 0.15f);
    void SetLoopPosition(int handle, Vector2 position);
    void StopLoop(int handle, float fadeOut = 0.25f);
    void SetLoopVolume(int handle, float volume);
    bool LoopActive(int handle) const;
    // Loops started with SoundPriority::Ambient (Phase 4A environment beds: wind, water) have a
    // small pool of their own: they never take a voice or a loop slot from skills and combat.
    static constexpr int kMaxAmbientLoops = 4;

    void SetListener(Vector2 position) { listener_ = position; }
    // In-world sounds (named bank: one-shots and loops). Menus pause them so nothing keeps playing
    // while the simulation is frozen; leaving a run stops them. Legacy UI sounds are not affected.
    void SetWorldPaused(bool paused);
    bool WorldPaused() const { return worldPaused_; }
    void StopWorld();
    void SetVolumes(float master, float sfx, float music);
    void SetMuted(bool muted) { muted_ = muted; }  // VFX Lab "M"
    bool Muted() const { return muted_; }
    bool Enabled() const { return ready_; }

    int ActiveVoices() const;
    int BankSize() const { return static_cast<int>(bank_.size()); }
    int FileSoundCount() const { return fileSounds_; }

    static const char* FileName(SoundId id);

private:
    struct Entry {
        std::vector<Sound> bases;   // one per variation (own the sample data)
        std::vector<Sound> voices;  // bases + aliases, what actually plays
        std::vector<int> voiceVariation;
        float lastPlay = -100.0f;
        bool fromFile = false;
    };
    struct Active {
        Entry* entry = nullptr;
        int voice = -1;
        SoundPriority priority = SoundPriority::Skill;
        float started = 0.0f;
        float baseGain = 0.0f;  // gain before the SFX volume, so the slider also reaches playing sounds
    };
    struct Loop {
        int handle = 0;
        Entry* entry = nullptr;
        int voice = -1;
        SoundParams params;
        float fade = 0.0f;       // 0..1 current gain
        float fadeSpeed = 1.0f;  // per second, negative while fading out
    };

    void Shutdown();
    void AddVoices(Entry& entry, int aliasesPerVariation);
    float Gain(const SoundParams& params, float* pan) const;
    int PickVoice(Entry& entry);
    bool MakeRoom(SoundPriority priority);

    std::array<Sound, static_cast<std::size_t>(SoundId::Count)> sounds_{};
    std::array<bool, static_cast<std::size_t>(SoundId::Count)> loaded_{};
    std::unordered_map<std::string, Entry> bank_;
    std::unordered_map<std::string, std::pair<Recipe, int>> recipes_;
    std::vector<Active> active_;
    std::vector<Loop> loops_;
    std::string assetRoot_;
    Vector2 listener_{0.0f, 0.0f};
    float master_ = 0.8f;
    float sfx_ = 1.0f;
    float music_ = 0.7f;
    float clock_ = 0.0f;
    int nextLoop_ = 1;
    int fileSounds_ = 0;
    bool muted_ = false;
    bool worldPaused_ = false;
    bool ready_ = false;
    std::mt19937 rng_{4242u};
};

}  // namespace elymon
