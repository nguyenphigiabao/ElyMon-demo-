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

EffectsSystem::EffectsSystem(std::size_t maxParticles) : particles_(std::max<std::size_t>(16, maxParticles)) {}

float EffectsSystem::Random(float lo, float hi) {
    std::uniform_real_distribution<float> dist(lo, hi);
    return dist(rng_);
}

void EffectsSystem::Clear() {
    for (Particle& p : particles_) p.alive = false;
    texts_.clear();
    rings_.clear();
    cones_.clear();
    bolts_.clear();
    alive_ = 0;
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
        p.position = Add(p.position, Scale(p.velocity, dt));
        p.velocity = Scale(p.velocity, std::exp(-p.drag * dt));
        p.angle += p.spin * dt;
        ++alive_;
    }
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
        // Pool: reuse the next slot (overwrites the oldest particle when full).
        Particle& p = particles_[cursor_];
        cursor_ = (cursor_ + 1) % particles_.size();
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
