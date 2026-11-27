#pragma once

#include <random>
#include <string>
#include <vector>

#include "raylib.h"

namespace elymon {

struct Particle {
    Vector2 position{0.0f, 0.0f};
    Vector2 velocity{0.0f, 0.0f};
    float life = 0.0f;
    float maxLife = 1.0f;
    float size = 4.0f;
    float drag = 4.0f;
    Color color{255, 255, 255, 255};
    bool square = false;  // wood chips are squares, dust is round
    float spin = 0.0f;
    float angle = 0.0f;
    bool alive = false;
};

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

// Pooled particles, floating numbers and ring pulses. Logic only; drawn by WorldRenderer.
class EffectsSystem {
public:
    explicit EffectsSystem(std::size_t maxParticles = 700);

    void Update(float dt);
    void Clear();

    void Burst(Vector2 position, int count, const BurstStyle& style);
    void Text(Vector2 position, std::string text, Color color, float size = 22.0f, float life = 1.1f);
    void Ring(Vector2 position, float maxRadius, Color color, float life = 0.6f);
    void Cone(Vector2 origin, float angle, float spread, float range, Color color, float life = 0.3f);
    void Bolt(Vector2 from, Vector2 to, Color color, float width = 4.0f, float life = 0.25f);

    void SetDensity(float density) { density_ = density; }  // Settings option (Phase 8)

    const std::vector<Particle>& Particles() const { return particles_; }
    const std::vector<FloatingText>& Texts() const { return texts_; }
    const std::vector<RingPulse>& Rings() const { return rings_; }
    const std::vector<ConeFlash>& Cones() const { return cones_; }
    const std::vector<LightningBolt>& Bolts() const { return bolts_; }
    int AliveParticles() const { return alive_; }

private:
    float Random(float lo, float hi);

    std::vector<Particle> particles_;
    std::vector<FloatingText> texts_;
    std::vector<RingPulse> rings_;
    std::vector<ConeFlash> cones_;
    std::vector<LightningBolt> bolts_;
    std::size_t cursor_ = 0;
    int alive_ = 0;
    float density_ = 1.0f;
    std::mt19937 rng_{1337u};
};

}  // namespace elymon
