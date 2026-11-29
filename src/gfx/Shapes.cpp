#include "gfx/Shapes.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"

namespace elymon::gfx {

using namespace elymon::math;

void FillSplitCapsule(Rectangle b, float splitX, Color left, Color right) {
    if (b.width <= 0.0f || b.height <= 0.0f) return;
    const float rx = std::min(b.height * 0.5f, b.width * 0.5f);
    const float ry = b.height * 0.5f;
    std::vector<Vector2> outline;
    outline.reserve(34);
    for (int side = 0; side < 2; ++side) {
        for (int i = 0; i <= 16; ++i) {
            const float a = -kPi * 0.5f + side * kPi + i * kPi / 16.0f;
            outline.push_back({b.x + (side == 0 ? b.width - rx : rx) + std::cos(a) * rx,
                               b.y + ry + std::sin(a) * ry});
        }
    }
    FillFan(Centroid(outline), outline, right);
    // Clip only the green portion of that same silhouette: no internal rounded cap or gap.
    std::vector<Vector2> clipped;
    clipped.reserve(36);
    Vector2 previous = outline.back();
    for (const Vector2 current : outline) {
        if ((previous.x <= splitX) != (current.x <= splitX)) {
            const float t = (splitX - previous.x) / (current.x - previous.x);
            clipped.push_back({splitX, previous.y + (current.y - previous.y) * t});
        }
        if (current.x <= splitX) clipped.push_back(current);
        previous = current;
    }
    if (clipped.size() >= 3) FillFan(Centroid(clipped), clipped, left);
}

std::vector<Vector2> MakeStar(Vector2 center, int points, float outerRadius, float innerRadius, float rotation,
                              float sharpness, int samples) {
    std::vector<Vector2> ring;
    samples = std::max(samples, points * 8);
    ring.reserve(static_cast<std::size_t>(samples));
    for (int i = 0; i < samples; ++i) {
        const float angle = kTau * static_cast<float>(i) / static_cast<float>(samples);
        const float wave = 0.5f + 0.5f * std::cos(static_cast<float>(points) * (angle - rotation));
        const float shaped = std::pow(wave, sharpness);
        const float radius = innerRadius + (outerRadius - innerRadius) * shaped;
        ring.push_back(Add(center, Scale(FromAngle(angle), radius)));
    }
    return ring;
}

std::vector<Vector2> MakeBlob(Vector2 center, float radius, float wobble, float phaseA, float phaseB, int samples) {
    std::vector<Vector2> ring;
    ring.reserve(static_cast<std::size_t>(samples));
    for (int i = 0; i < samples; ++i) {
        const float angle = kTau * static_cast<float>(i) / static_cast<float>(samples);
        const float r = radius * (1.0f + wobble * std::sin(3.0f * angle + phaseA) +
                                  wobble * 0.6f * std::sin(5.0f * angle + phaseB));
        ring.push_back(Add(center, Scale(FromAngle(angle), r)));
    }
    return ring;
}

std::vector<Vector2> MakeLeaf(Vector2 base, float angle, float length, float width, int samplesPerSide) {
    const Vector2 dir = FromAngle(angle);
    const Vector2 perp{-dir.y, dir.x};
    std::vector<Vector2> leaf;
    leaf.reserve(static_cast<std::size_t>(samplesPerSide * 2 + 2));
    for (int i = 0; i <= samplesPerSide; ++i) {
        const float u = static_cast<float>(i) / static_cast<float>(samplesPerSide);
        const float half = width * 0.5f * std::pow(std::max(0.0f, std::sin(kPi * u)), 0.8f);
        leaf.push_back(Add(Add(base, Scale(dir, length * u)), Scale(perp, half)));
    }
    for (int i = samplesPerSide - 1; i > 0; --i) {
        const float u = static_cast<float>(i) / static_cast<float>(samplesPerSide);
        const float half = width * 0.5f * std::pow(std::max(0.0f, std::sin(kPi * u)), 0.8f);
        leaf.push_back(Add(Add(base, Scale(dir, length * u)), Scale(perp, -half)));
    }
    return leaf;
}

std::vector<Vector2> Inflate(const std::vector<Vector2>& polygon, Vector2 center, float amount) {
    std::vector<Vector2> out;
    out.reserve(polygon.size());
    for (const Vector2& p : polygon) {
        const Vector2 dir = Normalize(Sub(p, center));
        out.push_back(Add(p, Scale(dir, amount)));
    }
    return out;
}

Vector2 Centroid(const std::vector<Vector2>& polygon) {
    Vector2 sum{0.0f, 0.0f};
    if (polygon.empty()) return sum;
    for (const Vector2& p : polygon) sum = Add(sum, p);
    return Scale(sum, 1.0f / static_cast<float>(polygon.size()));
}

std::vector<Vector2> MakeEllipse(Vector2 center, float rx, float ry, float rotation, int samples) {
    std::vector<Vector2> pts;
    pts.reserve(static_cast<std::size_t>(samples));
    const float cr = std::cos(rotation);
    const float sr = std::sin(rotation);
    for (int i = 0; i < samples; ++i) {
        const float a = kTau * static_cast<float>(i) / static_cast<float>(samples);
        const float x = std::cos(a) * rx;
        const float y = std::sin(a) * ry;
        pts.push_back({center.x + x * cr - y * sr, center.y + x * sr + y * cr});
    }
    return pts;
}

std::vector<Vector2> SmoothClosed(const std::vector<Vector2>& polygon, int iterations) {
    std::vector<Vector2> cur = polygon;
    for (int it = 0; it < iterations && cur.size() >= 3; ++it) {
        std::vector<Vector2> next;
        next.reserve(cur.size() * 2);
        for (std::size_t i = 0; i < cur.size(); ++i) {
            const Vector2 a = cur[i];
            const Vector2 b = cur[(i + 1) % cur.size()];
            next.push_back({a.x * 0.75f + b.x * 0.25f, a.y * 0.75f + b.y * 0.25f});
            next.push_back({a.x * 0.25f + b.x * 0.75f, a.y * 0.25f + b.y * 0.75f});
        }
        cur.swap(next);
    }
    return cur;
}

std::vector<Vector2> OffsetPolygon(const std::vector<Vector2>& polygon, float amount) {
    const std::size_t n = polygon.size();
    if (n < 3) return polygon;
    float area = 0.0f;
    for (std::size_t i = 0; i < n; ++i) {
        const Vector2 a = polygon[i];
        const Vector2 b = polygon[(i + 1) % n];
        area += a.x * b.y - b.x * a.y;
    }
    const float sign = area >= 0.0f ? 1.0f : -1.0f;  // outward normal of edge (dx,dy) is sign*(dy,-dx)
    std::vector<Vector2> out;
    out.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        const Vector2 prev = polygon[(i + n - 1) % n];
        const Vector2 cur = polygon[i];
        const Vector2 next = polygon[(i + 1) % n];
        const Vector2 e1 = Normalize(Sub(cur, prev));
        const Vector2 e2 = Normalize(Sub(next, cur));
        const Vector2 n1{sign * e1.y, -sign * e1.x};
        const Vector2 n2{sign * e2.y, -sign * e2.x};
        Vector2 vn = Normalize(Add(n1, n2));
        if (LengthSq(vn) < 1e-6f) vn = n1;
        const float miter = amount / std::max(0.35f, n1.x * vn.x + n1.y * vn.y);
        out.push_back(Add(cur, Scale(vn, miter)));
    }
    return out;
}

std::vector<Vector2> ScaleAbout(const std::vector<Vector2>& polygon, Vector2 pivot, float factor) {
    std::vector<Vector2> out;
    out.reserve(polygon.size());
    for (const Vector2& p : polygon) out.push_back(Add(pivot, Scale(Sub(p, pivot), factor)));
    return out;
}

std::vector<Vector2> Translate(const std::vector<Vector2>& polygon, Vector2 offset) {
    std::vector<Vector2> out;
    out.reserve(polygon.size());
    for (const Vector2& p : polygon) out.push_back(Add(p, offset));
    return out;
}

void FillTriangle(Vector2 a, Vector2 b, Vector2 c, Color color) {
    // raylib culls clockwise triangles; reorder so the winding is always accepted.
    const float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (std::fabs(cross) < 1e-6f) return;
    if (cross > 0.0f) std::swap(b, c);
    DrawTriangle(a, b, c, color);
}

void FillFan(Vector2 center, const std::vector<Vector2>& ring, Color color) {
    const std::size_t n = ring.size();
    if (n < 3) return;
    for (std::size_t i = 0; i < n; ++i) FillTriangle(center, ring[i], ring[(i + 1) % n], color);
}

void FillCircleOutlined(Vector2 center, float radius, float outline, Color fill, Color outlineColor) {
    if (outline > 0.0f) DrawCircleV(center, radius + outline, outlineColor);
    DrawCircleV(center, radius, fill);
}

Color Mix(Color a, Color b, float t) {
    t = Clamp(t, 0.0f, 1.0f);
    auto lerp = [t](unsigned char x, unsigned char y) {
        return static_cast<unsigned char>(std::lround(static_cast<float>(x) + (static_cast<float>(y) - x) * t));
    };
    return Color{lerp(a.r, b.r), lerp(a.g, b.g), lerp(a.b, b.b), lerp(a.a, b.a)};
}

Color Shade(Color c, float factor) {
    auto mul = [factor](unsigned char v) {
        return static_cast<unsigned char>(Clamp(static_cast<float>(v) * factor, 0.0f, 255.0f));
    };
    return Color{mul(c.r), mul(c.g), mul(c.b), c.a};
}

Color ShadowTone(Color c, float amount) {
    // Multiply towards a cool violet so shadows never look grey or muddy.
    const Color tone{static_cast<unsigned char>(c.r * 0.74f), static_cast<unsigned char>(c.g * 0.76f),
                     static_cast<unsigned char>(std::min(255.0f, c.b * 0.86f + 10.0f)), c.a};
    return Mix(c, tone, amount);
}

Color LightTone(Color c, float amount) {
    return Mix(c, Color{255, 250, 228, c.a}, 0.34f * amount);
}

Color WithAlpha(Color c, float alpha) {
    c.a = static_cast<unsigned char>(Clamp(alpha, 0.0f, 1.0f) * 255.0f);
    return c;
}

}  // namespace elymon::gfx
