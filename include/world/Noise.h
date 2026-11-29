#pragma once

#include <cmath>
#include <cstdint>

// Deterministic 2D value noise for world generation (Phase 4A). Pure functions of
// (seed, x, y): the same seed always gives the same terrain on every machine, because
// only integer hashing and float smoothstep interpolation are used.
namespace elymon::noise {

inline std::uint32_t Hash(std::uint32_t seed, std::int32_t x, std::int32_t y) {
    std::uint32_t h = seed * 0x27D4EB2Du;
    h ^= static_cast<std::uint32_t>(x) * 0x85EBCA6Bu;
    h = (h ^ (h >> 15)) * 0x2C1B3C6Du;
    h ^= static_cast<std::uint32_t>(y) * 0xC2B2AE35u;
    h = (h ^ (h >> 13)) * 0x297A2D39u;
    return h ^ (h >> 16);
}

// 0..1 at integer lattice points.
inline float Lattice(std::uint32_t seed, std::int32_t x, std::int32_t y) {
    return static_cast<float>(Hash(seed, x, y) & 0xFFFFFFu) / static_cast<float>(0xFFFFFFu);
}

// Smooth value noise in 0..1; one lattice cell per unit of (x, y).
inline float Value(std::uint32_t seed, float x, float y) {
    const float fx = std::floor(x);
    const float fy = std::floor(y);
    const std::int32_t ix = static_cast<std::int32_t>(fx);
    const std::int32_t iy = static_cast<std::int32_t>(fy);
    float tx = x - fx;
    float ty = y - fy;
    tx = tx * tx * (3.0f - 2.0f * tx);
    ty = ty * ty * (3.0f - 2.0f * ty);
    const float a = Lattice(seed, ix, iy);
    const float b = Lattice(seed, ix + 1, iy);
    const float c = Lattice(seed, ix, iy + 1);
    const float d = Lattice(seed, ix + 1, iy + 1);
    const float top = a + (b - a) * tx;
    const float bottom = c + (d - c) * tx;
    return top + (bottom - top) * ty;
}

// Fractal sum of `octaves` value-noise layers, normalised back to 0..1.
inline float Fbm(std::uint32_t seed, float x, float y, int octaves, float lacunarity = 2.0f, float gain = 0.5f) {
    float sum = 0.0f;
    float amplitude = 1.0f;
    float norm = 0.0f;
    for (int i = 0; i < octaves; ++i) {
        sum += Value(seed + static_cast<std::uint32_t>(i) * 1013u, x, y) * amplitude;
        norm += amplitude;
        x *= lacunarity;
        y *= lacunarity;
        amplitude *= gain;
    }
    return norm > 0.0f ? sum / norm : 0.0f;
}

// Periodic 1D noise around a circle (organic outlines of lakes and regions): -1..1.
inline float Ring(std::uint32_t seed, float angle, int detail) {
    // Sample the 2D noise on a circle so the outline closes without a seam.
    const float r = static_cast<float>(detail) * 0.32f;
    return Fbm(seed, 50.0f + std::cos(angle) * r, 50.0f + std::sin(angle) * r, 3) * 2.0f - 1.0f;
}

}  // namespace elymon::noise
