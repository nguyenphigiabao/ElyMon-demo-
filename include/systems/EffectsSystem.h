#pragma once

#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "raylib.h"

namespace elymon {

// ---------------------------------------------------------------------------------------------
// VFX v2 (Phase 3.5H-D): textured particles, decals and shockwaves.
// Gameplay code only *describes* effects through these structs; the renderer owns the
// textures (render/VfxAtlas). Everything here is visual-only and uses its own RNG.
// ---------------------------------------------------------------------------------------------

// Particle textures, baked once into one atlas (assets/svg/vfx/*.svg or procedural).
// None = the Phase 2 flat circle/square kept for the old effects.
enum class VfxSprite : std::uint8_t {
    None = 0,
    SoftGlow,  // radial glow, for additive light
    Ring,      // thin soft ring, for shockwaves
    Spark,     // tapered streak, stretched along velocity
    Star4,     // four-point twinkle
    Smoke,     // cartoon smoke puff
    Dust,      // flat dust puff
    Debris,    // solid rock chip with ink outline
    Droplet,   // liquid drop
    // Fire (Red Fox, D3) - full-colour sprites, drawn with a white tint
    Flame1,    // flame tongue pointing +X, flicker frames 1..3 (flipbook)
    Flame2,
    Flame3,
    FireBurst, // eight-petal explosion peak
    Scorch,    // burnt ground decal
    // Poison (Cobra, D4) - full-colour liquid sprites (violet rim, lime venom), white tint
    VenomBlob,   // glob of venom pointing +X (basic attack, flying slime)
    Stream1,     // curving venom stream pointing +X, flow frames 1..3 (flipbook)
    Stream2,
    Stream3,
    Splash,      // lopsided venom splat (impact peak)
    Bubble1,     // toxic bubble: small, swollen, pop (played once over a fixed life)
    Bubble2,
    BubblePop,
    Mist,        // flat toxic mist wisp (alpha, tinted)
    Puddle,      // venom puddle (decal / Toxic Pool surface)
    CurseEye,    // Venom Curse slit-eye sigil
    // Stone (Petrify) - solid group, cel shading + ink
    PetrifyShell,
    PetrifyCracks,
    Crystal,     // stone crystal shard pointing up
    // Ice (Snowy Owl, D5-A).
    IceShard,
    IceFeather,
    IceCluster1,
    IceCluster2,
    IceCluster3,
    IceSnow,
    IceMist,
    IceWind,
    IceFrost,
    IceShell,
    WaterOrb, WaterJet, WaterWave, WaterSplash, WaterRipple, WaterShield,
    EarthRock, EarthPillar, EarthCracks, ElectricArc, ElectricFlash,
    Count
};
const char* VfxSpriteName(VfxSprite sprite);

enum class VfxBlend : std::uint8_t { Alpha, Additive };
// Ground: decals under everything; Under: below units/pet/player; Over: above them;
// Top: above tree canopies (big flashes, Ultimates).
enum class VfxLayer : std::uint8_t { Ground, Under, Over, Top, Count };

// One kind of particle. Curves are 3 keys over the lifetime (birth, middle, death).
struct VfxSpec {
    VfxSprite sprite = VfxSprite::SoftGlow;
    VfxBlend blend = VfxBlend::Alpha;
    VfxLayer layer = VfxLayer::Over;
    Color color0{255, 255, 255, 255};
    Color color1{255, 255, 255, 255};
    Color color2{255, 255, 255, 255};
    float alpha0 = 1.0f;
    float alpha1 = 1.0f;
    float alpha2 = 0.0f;
    float sizeMin = 6.0f;   // radius, world units
    float sizeMax = 10.0f;
    float sizeEnd = 1.0f;   // size multiplier at death
    float popIn = 0.0f;     // fraction of the life spent growing in (easeOutBack), 0 = none
    float speedMin = 40.0f;
    float speedMax = 120.0f;
    float direction = 0.0f;   // radians
    float spread = 6.2831853f;
    float lifeMin = 0.4f;
    float lifeMax = 0.7f;
    float gravity = 0.0f;     // +down, -up (rising embers / bubbles)
    float drag = 2.0f;
    float spinMin = 0.0f;     // radians per second
    float spinMax = 0.0f;
    bool randomAngle = true;
    bool alignToVelocity = false;
    float stretch = 0.0f;     // extra length per (world unit / s) of speed, for streaks
    float spawnRadius = 0.0f;
    bool essential = false;   // still emitted at VFX Quality Low (main shapes of a skill)
    // Animated / varied textures: `frames` consecutive sprites starting at `sprite`.
    int frames = 1;
    float frameRate = 0.0f;   // >0: flipbook (frames per second); 0: one random frame per particle
    bool playOnce = false;    // flipbook starts at the first frame and plays once over the life (bubble pop)
};

struct Particle {
    Vector2 position{0.0f, 0.0f};
    Vector2 velocity{0.0f, 0.0f};
    float life = 0.0f;
    float maxLife = 1.0f;
    float size = 4.0f;
    float drag = 4.0f;
    Color color{255, 255, 255, 255};
    bool square = false;  // legacy: wood chips are squares, dust is round
    float spin = 0.0f;
    float angle = 0.0f;
    bool alive = false;
    // v2
    VfxSprite sprite = VfxSprite::None;
    VfxBlend blend = VfxBlend::Alpha;
    VfxLayer layer = VfxLayer::Over;
    Color color1{255, 255, 255, 255};
    Color color2{255, 255, 255, 255};
    float alpha0 = 1.0f, alpha1 = 1.0f, alpha2 = 0.0f;
    float sizeEnd = 1.0f;
    float popIn = 0.0f;
    float gravity = 0.0f;
    float stretch = 0.0f;
    bool alignToVelocity = false;
    std::uint8_t frames = 1;     // flipbook length (consecutive sprites)
    std::uint8_t frame0 = 0;     // starting frame
    float frameRate = 0.0f;
};

// A sound to play with an effect (name in the AudioSystem bank). Gameplay systems queue it
// next to the visuals; GameSession hands the queue to the mixer every frame.
struct SoundCue {
    const char* name = "";
    Vector2 position{0.0f, 0.0f};
    int priority = 4;         // SoundPriority value (Basic 1 .. Ultimate 5)
    float volume = 1.0f;
    float minInterval = 0.0f;
    float loopSeconds = 0.0f;  // >0: looping bed kept alive for this long, then faded out (zones, auras)
    float pitch = 1.0f;        // base pitch (wild animal voices)
};

// Long-lived mark on the ground (scorch, frost, puddle, crack, venom).
struct VfxDecal {
    VfxSprite sprite = VfxSprite::SoftGlow;
    VfxBlend blend = VfxBlend::Alpha;
    Vector2 position{0.0f, 0.0f};
    float size = 40.0f;       // radius
    float rotation = 0.0f;    // radians
    Color color{255, 255, 255, 255};
    float alpha = 1.0f;
    float life = 1.0f;
    float maxLife = 1.0f;
    float fadeIn = 0.08f;     // seconds
};

// Expanding ring (impact, ground slam, Ultimate edge).
struct VfxShockwave {
    Vector2 position{0.0f, 0.0f};
    float radiusStart = 10.0f;
    float radiusEnd = 100.0f;
    float thickness = 14.0f;  // at birth, thins out over the life
    Color color{255, 255, 255, 255};
    float alpha = 1.0f;
    VfxBlend blend = VfxBlend::Alpha;
    VfxLayer layer = VfxLayer::Under;
    float life = 0.4f;
    float maxLife = 0.4f;
};

// ---------------------------------------------------------------------------------------------
// Legacy (Phase 2-3) effects, still used until each skill gets its own preset.
// ---------------------------------------------------------------------------------------------
struct FloatingText {
    std::string text;
    Vector2 position{0.0f, 0.0f};
    Color color{255, 255, 255, 255};
    float size = 22.0f;
    float life = 0.0f;
    float maxLife = 1.0f;
};

struct RingPulse {
    Vector2 position{0.0f, 0.0f};
    Color color{255, 255, 255, 255};
    float maxRadius = 80.0f;
    float life = 0.0f;
    float maxLife = 0.6f;
};

struct ConeFlash {
    Vector2 origin{0.0f, 0.0f};
    float angle = 0.0f;   // centre direction (radians)
    float spread = 1.0f;  // full width (radians)
    float range = 100.0f;
    Color color{255, 255, 255, 255};
    float life = 0.0f;
    float maxLife = 0.3f;
};

struct LightningBolt {
    std::vector<Vector2> points;
    Color color{255, 240, 140, 255};
    float width = 4.0f;
    float life = 0.0f;
    float maxLife = 0.25f;
};

struct BurstStyle {
    Color colorA{255, 255, 255, 255};
    Color colorB{255, 255, 255, 255};
    float speedMin = 60.0f;
    float speedMax = 180.0f;
    float sizeMin = 2.5f;
    float sizeMax = 5.0f;
    float life = 0.6f;
    float spread = 6.2831853f;  // radians; full circle by default
    float direction = 0.0f;
    bool squares = false;
};

// Pooled particles, decals, shockwaves, floating numbers and legacy pulses.
// Logic only; drawn by WorldRenderer.
class EffectsSystem {
public:
    explicit EffectsSystem(std::size_t maxParticles = 3000);

    void Update(float dt);
    void Clear();

    // --- v2 ---
    void Emit(const VfxSpec& spec, Vector2 position, int count);
    void Emit(const VfxSpec& spec, Vector2 position, int count, float direction);  // overrides spec.direction
    // Continuous emission: `perSecond` particles, frame-rate independent (keep `accumulator` per emitter).
    void EmitRate(const VfxSpec& spec, Vector2 position, float perSecond, float dt, float& accumulator);
    void Decal(const VfxDecal& decal);
    void Shockwave(const VfxShockwave& wave);
    // Screen shake request (0..1); the game reads it and feeds the camera (visual only).
    void Shake(float trauma) { pendingTrauma_ += trauma; }
    void Sound(const char* name, Vector2 position, int priority = 4, float volume = 1.0f, float minInterval = 0.0f) {
        if (sounds_.size() < 64) sounds_.push_back(SoundCue{name, position, priority, volume, minInterval, 0.0f});
    }
    // Looping sound bed for `seconds` of game time (follows slow motion / pause in the VFX Lab).
    void SoundPitched(const char* name, Vector2 position, float pitch, int priority = 4, float volume = 1.0f,
                      float minInterval = 0.0f) {
        if (sounds_.size() < 64) sounds_.push_back(SoundCue{name, position, priority, volume, minInterval, 0.0f, pitch});
    }
    void SoundLoop(const char* name, Vector2 position, float seconds, int priority = 4, float volume = 1.0f) {
        if (sounds_.size() < 64) sounds_.push_back(SoundCue{name, position, priority, volume, 0.0f, seconds});
    }
    std::vector<SoundCue> TakeSounds() { std::vector<SoundCue> s; s.swap(sounds_); return s; }
    float TakeShake();

    // Visual-only random number in [0, 1) (own RNG, never touches gameplay randomness).
    float RandomUnit() { return Random(0.0f, 1.0f); }

    // VFX Quality: 0 Low, 1 Medium, 2 High, 3 Ultra. Only counts/extra layers change.
    void SetQuality(int level);
    int Quality() const { return quality_; }
    bool Extras() const { return quality_ >= 2; }   // optional decoration layers (High+)
    bool UltraExtras() const { return quality_ >= 3; }

    // --- legacy ---
    void Burst(Vector2 position, int count, const BurstStyle& style);
    void Text(Vector2 position, std::string text, Color color, float size = 22.0f, float life = 1.1f);
    void Ring(Vector2 position, float maxRadius, Color color, float life = 0.6f);
    void Cone(Vector2 origin, float angle, float spread, float range, Color color, float life = 0.3f);
    void Bolt(Vector2 from, Vector2 to, Color color, float width = 4.0f, float life = 0.25f);

    void SetDensity(float density) { density_ = density; }  // kept for compatibility; SetQuality sets it

    const std::vector<Particle>& Particles() const { return particles_; }
    const std::vector<VfxDecal>& Decals() const { return decals_; }
    const std::vector<VfxShockwave>& Shockwaves() const { return shockwaves_; }
    const std::vector<FloatingText>& Texts() const { return texts_; }
    const std::vector<RingPulse>& Rings() const { return rings_; }
    const std::vector<ConeFlash>& Cones() const { return cones_; }
    const std::vector<LightningBolt>& Bolts() const { return bolts_; }
    int AliveParticles() const { return alive_; }
    int Capacity() const { return static_cast<int>(particles_.size()); }
    // Live particles replaced by new ones since the start (0 = the pool never ran short).
    long long OverwrittenAlive() const { return overwritten_; }

private:
    float Random(float lo, float hi);
    Particle& NextSlot();

    std::vector<Particle> particles_;
    std::vector<VfxDecal> decals_;
    std::vector<VfxShockwave> shockwaves_;
    std::vector<FloatingText> texts_;
    std::vector<RingPulse> rings_;
    std::vector<ConeFlash> cones_;
    std::vector<LightningBolt> bolts_;
    std::size_t cursor_ = 0;
    int alive_ = 0;
    long long overwritten_ = 0;
    float density_ = 1.0f;
    int quality_ = 2;
    float pendingTrauma_ = 0.0f;
    std::vector<SoundCue> sounds_;
    std::mt19937 rng_{1337u};
};

}  // namespace elymon
