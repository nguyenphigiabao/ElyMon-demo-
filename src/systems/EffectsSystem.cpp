#include "systems/EffectsSystem.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/MathUtils.h"

namespace elymon {

using namespace elymon::math;

namespace {
Color MixColor(Color a, Color b, float t) {
    auto lerp = [t](unsigned char x, unsigned char y) {
        return static_cast<unsigned char>(std::lround(static_cast<float>(x) + (static_cast<float>(y) - x) * t));
    };
    return Color{lerp(a.r, b.r), lerp(a.g, b.g), lerp(a.b, b.b), lerp(a.a, b.a)};
}
}  // namespace

const char* VfxSpriteName(VfxSprite sprite) {
    switch (sprite) {
        case VfxSprite::None: return "none";
        case VfxSprite::SoftGlow: return "common/soft_glow";
        case VfxSprite::Ring: return "common/ring";
        case VfxSprite::Spark: return "common/spark";
        case VfxSprite::Star4: return "common/star4";
        case VfxSprite::Smoke: return "common/smoke";
        case VfxSprite::Dust: return "common/dust";
        case VfxSprite::Debris: return "common/debris";
        case VfxSprite::Droplet: return "common/droplet";
        case VfxSprite::Flame1: return "fire/flame_1";
        case VfxSprite::Flame2: return "fire/flame_2";
        case VfxSprite::Flame3: return "fire/flame_3";
        case VfxSprite::FireBurst: return "fire/fire_burst";
        case VfxSprite::Scorch: return "fire/scorch";
        case VfxSprite::VenomBlob: return "poison/venom_blob";
        case VfxSprite::Stream1: return "poison/stream_1";
        case VfxSprite::Stream2: return "poison/stream_2";
        case VfxSprite::Stream3: return "poison/stream_3";
        case VfxSprite::Splash: return "poison/splash";
        case VfxSprite::Bubble1: return "poison/bubble_1";
        case VfxSprite::Bubble2: return "poison/bubble_2";
        case VfxSprite::BubblePop: return "poison/bubble_pop";
        case VfxSprite::Mist: return "poison/mist";
        case VfxSprite::Puddle: return "poison/puddle";
        case VfxSprite::CurseEye: return "poison/curse_eye";
        case VfxSprite::PetrifyShell: return "stone/petrify_shell";
        case VfxSprite::PetrifyCracks: return "stone/petrify_cracks";
        case VfxSprite::Crystal: return "stone/crystal";
        case VfxSprite::IceShard: return "ice/shard";
        case VfxSprite::IceFeather: return "ice/feather";
        case VfxSprite::IceCluster1: return "ice/cluster_1";
        case VfxSprite::IceCluster2: return "ice/cluster_2";
        case VfxSprite::IceCluster3: return "ice/cluster_3";
        case VfxSprite::IceSnow: return "ice/snow";
        case VfxSprite::IceMist: return "ice/mist";
        case VfxSprite::IceWind: return "ice/wind";
        case VfxSprite::IceFrost: return "ice/frost";
        case VfxSprite::IceShell: return "ice/shell";
        case VfxSprite::Count: break;
        case VfxSprite::WaterOrb: return "water/orb";
        case VfxSprite::WaterJet: return "water/jet";
        case VfxSprite::WaterWave: return "water/wave";
        case VfxSprite::WaterSplash: return "water/splash";
        case VfxSprite::WaterRipple: return "water/ripple";
        case VfxSprite::WaterShield: return "water/shield";
        case VfxSprite::EarthRock: return "earth/rock";
        case VfxSprite::EarthPillar: return "earth/pillar";
        case VfxSprite::EarthCracks: return "earth/cracks";
        case VfxSprite::ElectricArc: return "lightning/arc";
        case VfxSprite::ElectricFlash: return "lightning/flash";
    }
    return "none";
}

namespace {
constexpr std::size_t kMaxDecals = 64;
constexpr std::size_t kMaxShockwaves = 32;
constexpr float kQualityDensity[4] = {0.35f, 0.65f, 1.0f, 1.3f};
}  // namespace

EffectsSystem::EffectsSystem(std::size_t maxParticles) : particles_(std::max<std::size_t>(16, maxParticles)) {}

float EffectsSystem::Random(float lo, float hi) {
    if (hi <= lo) return lo;
    std::uniform_real_distribution<float> dist(lo, hi);
    return dist(rng_);
}

void EffectsSystem::SetQuality(int level) {
    quality_ = std::clamp(level, 0, 3);
    density_ = kQualityDensity[quality_];
}

float EffectsSystem::TakeShake() {
    const float t = pendingTrauma_;
    pendingTrauma_ = 0.0f;
    return t;
}

Particle& EffectsSystem::NextSlot() {
    // Pool: reuse the next slot (overwrites the oldest particle when full).
    Particle& p = particles_[cursor_];
    cursor_ = (cursor_ + 1) % particles_.size();
    if (p.alive) ++overwritten_;  // a live particle cut short (pool pressure, see the benchmark)
    return p;
}

void EffectsSystem::Emit(const VfxSpec& spec, Vector2 position, int count) { Emit(spec, position, count, spec.direction); }

void EffectsSystem::Emit(const VfxSpec& spec, Vector2 position, int count, float direction) {
    // Quality scales the count; essential particles never drop below one per call.
    int n = static_cast<int>(std::lround(static_cast<float>(count) * density_));
    if (spec.essential) n = std::max(n, std::min(count, std::max(1, static_cast<int>(std::lround(count * 0.5f)))));
    for (int i = 0; i < n; ++i) {
        Particle& p = NextSlot();
        p = Particle{};
        const float a = direction + Random(-0.5f, 0.5f) * spec.spread;
        const float speed = Random(spec.speedMin, spec.speedMax);
        const float r = spec.spawnRadius > 0.0f ? spec.spawnRadius * std::sqrt(Random(0.0f, 1.0f)) : 0.0f;
        const float ra = Random(0.0f, kTau);
        p.position = {position.x + std::cos(ra) * r, position.y + std::sin(ra) * r};
        p.velocity = Scale(FromAngle(a), speed);
        p.maxLife = Random(spec.lifeMin, std::max(spec.lifeMin, spec.lifeMax));
        p.life = p.maxLife;
        p.size = Random(spec.sizeMin, std::max(spec.sizeMin, spec.sizeMax));
        p.drag = spec.drag;
        p.color = spec.color0;
        p.color1 = spec.color1;
        p.color2 = spec.color2;
        p.alpha0 = spec.alpha0;
        p.alpha1 = spec.alpha1;
        p.alpha2 = spec.alpha2;
        p.sizeEnd = spec.sizeEnd;
        p.popIn = spec.popIn;
        p.gravity = spec.gravity;
        p.stretch = spec.stretch;
        p.alignToVelocity = spec.alignToVelocity;
        p.spin = Random(spec.spinMin, spec.spinMax) * (Random(0.0f, 1.0f) < 0.5f ? -1.0f : 1.0f);
        p.angle = spec.randomAngle ? Random(0.0f, kTau) : 0.0f;
        p.sprite = spec.sprite == VfxSprite::None ? VfxSprite::SoftGlow : spec.sprite;
        p.blend = spec.blend;
        p.layer = spec.layer;
        p.frames = static_cast<std::uint8_t>(std::clamp(spec.frames, 1, 8));
        p.frameRate = spec.frameRate;
        p.frame0 = static_cast<std::uint8_t>(p.frames > 1 ? static_cast<int>(Random(0.0f, static_cast<float>(p.frames) - 0.001f)) : 0);
        if (spec.playOnce && p.frames > 1) {  // first frame to last, once, over this particle's life
            p.frame0 = 0;
            p.frameRate = static_cast<float>(p.frames) / std::max(0.01f, p.maxLife);
        }
        p.alive = true;
    }
}

void EffectsSystem::EmitRate(const VfxSpec& spec, Vector2 position, float perSecond, float dt, float& accumulator) {
    accumulator += perSecond * dt * density_;
    while (accumulator >= 1.0f) {
        accumulator -= 1.0f;
        const float saved = density_;
        density_ = 1.0f;  // already scaled above
        Emit(spec, position, 1);
        density_ = saved;
    }
}

void EffectsSystem::Decal(const VfxDecal& decal) {
    if (decals_.size() >= kMaxDecals) decals_.erase(decals_.begin());  // oldest goes first
    decals_.push_back(decal);
}

void EffectsSystem::Shockwave(const VfxShockwave& wave) {
    if (shockwaves_.size() >= kMaxShockwaves) shockwaves_.erase(shockwaves_.begin());
    shockwaves_.push_back(wave);
}

void EffectsSystem::Clear() {
    for (Particle& p : particles_) p.alive = false;
    decals_.clear();
    shockwaves_.clear();
    texts_.clear();
    rings_.clear();
    cones_.clear();
    bolts_.clear();
    alive_ = 0;
    pendingTrauma_ = 0.0f;
    sounds_.clear();
}

void EffectsSystem::Update(float dt) {
    alive_ = 0;
    for (Particle& p : particles_) {
        if (!p.alive) continue;
        p.life -= dt;
        if (p.life <= 0.0f) {
            p.alive = false;
            continue;
        }
        p.velocity.y += p.gravity * dt;
        p.position = Add(p.position, Scale(p.velocity, dt));
        p.velocity = Scale(p.velocity, std::exp(-p.drag * dt));
        p.angle += p.spin * dt;
        ++alive_;
    }
    for (VfxDecal& d : decals_) d.life -= dt;
    decals_.erase(std::remove_if(decals_.begin(), decals_.end(), [](const VfxDecal& d) { return d.life <= 0.0f; }),
                  decals_.end());
    for (VfxShockwave& w : shockwaves_) w.life -= dt;
    shockwaves_.erase(std::remove_if(shockwaves_.begin(), shockwaves_.end(), [](const VfxShockwave& w) { return w.life <= 0.0f; }),
                      shockwaves_.end());
    for (FloatingText& t : texts_) {
        t.life -= dt;
        t.position.y -= 46.0f * dt;
    }
    texts_.erase(std::remove_if(texts_.begin(), texts_.end(), [](const FloatingText& t) { return t.life <= 0.0f; }),
                 texts_.end());
    for (ConeFlash& c : cones_) c.life -= dt;
    cones_.erase(std::remove_if(cones_.begin(), cones_.end(), [](const ConeFlash& c) { return c.life <= 0.0f; }),
                 cones_.end());
    for (LightningBolt& b : bolts_) b.life -= dt;
    bolts_.erase(std::remove_if(bolts_.begin(), bolts_.end(), [](const LightningBolt& b) { return b.life <= 0.0f; }),
                 bolts_.end());
    for (RingPulse& r : rings_) r.life -= dt;
    rings_.erase(std::remove_if(rings_.begin(), rings_.end(), [](const RingPulse& r) { return r.life <= 0.0f; }),
                 rings_.end());
}

void EffectsSystem::Burst(Vector2 position, int count, const BurstStyle& style) {
    const int n = static_cast<int>(std::lround(static_cast<float>(count) * density_));
    for (int i = 0; i < n; ++i) {
        Particle& p = NextSlot();
        p = Particle{};  // legacy look: sprite None (flat circle / square)
        const float angle = style.direction + Random(-0.5f, 0.5f) * style.spread;
        const float speed = Random(style.speedMin, style.speedMax);
        p.position = position;
        p.velocity = Scale(FromAngle(angle), speed);
        p.maxLife = style.life * Random(0.7f, 1.2f);
        p.life = p.maxLife;
        p.size = Random(style.sizeMin, style.sizeMax);
        p.drag = 3.5f;
        p.color = MixColor(style.colorA, style.colorB, Random(0.0f, 1.0f));
        p.square = style.squares;
        p.spin = Random(-8.0f, 8.0f);
        p.angle = Random(0.0f, kTau);
        p.alive = true;
    }
}

void EffectsSystem::Text(Vector2 position, std::string text, Color color, float size, float life) {
    if (texts_.size() > 48) texts_.erase(texts_.begin());
    FloatingText t;
    t.text = std::move(text);
    t.position = {position.x + Random(-8.0f, 8.0f), position.y};
    t.color = color;
    t.size = size;
    t.life = life;
    t.maxLife = life;
    texts_.push_back(std::move(t));
}

void EffectsSystem::Cone(Vector2 origin, float angle, float spread, float range, Color color, float life) {
    cones_.push_back(ConeFlash{origin, angle, spread, range, color, life, life});
}

void EffectsSystem::Bolt(Vector2 from, Vector2 to, Color color, float width, float life) {
    LightningBolt bolt;
    bolt.color = color;
    bolt.width = width;
    bolt.life = life;
    bolt.maxLife = life;
    const Vector2 d = Sub(to, from);
    const float len = Length(d);
    const Vector2 n = len > 0.0f ? Vector2{-d.y / len, d.x / len} : Vector2{0.0f, 0.0f};
    const int segments = std::max(3, static_cast<int>(len / 22.0f));
    bolt.points.push_back(from);
    for (int i = 1; i < segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        const float jitter = Random(-1.0f, 1.0f) * std::min(18.0f, len * 0.12f);
        bolt.points.push_back(Add(Add(from, Scale(d, t)), Scale(n, jitter)));
    }
    bolt.points.push_back(to);
    bolts_.push_back(std::move(bolt));
}

void EffectsSystem::Ring(Vector2 position, float maxRadius, Color color, float life) {
    rings_.push_back(RingPulse{position, color, maxRadius, life, life});
}

}  // namespace elymon
