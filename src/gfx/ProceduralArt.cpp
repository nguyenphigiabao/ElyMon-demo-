#include "gfx/ProceduralArt.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "core/AssetManager.h"
#include "core/MathUtils.h"
#include "gfx/Palette.h"
#include "gfx/Shapes.h"

namespace elymon {

using namespace elymon::math;
using namespace elymon::gfx;

namespace sprites {
std::string Variant(const char* base, int variant) { return std::string(base) + "_" + std::to_string(variant); }

std::string ToolSpriteId(ToolKind kind, int tier) {
    switch (kind) {
        case ToolKind::Sword: return Variant(kSword, tier);
        case ToolKind::Axe: return Variant(kAxe, tier);
        case ToolKind::Pickaxe: return Variant(kPickaxe, tier);
        default: return {};
    }
}
}  // namespace sprites

namespace {

// Every painter draws with fully opaque colors so the baked alpha stays clean.
// Phase 3.5: environment props use directional cel shading (light from the top-left,
// docs/ART_DIRECTION.md section 3), so trees, bushes and rocks are drawn unrotated.

void InkFill(const std::vector<Vector2>& pts, float linePx, Color fill, Color ink) {
    FillFan(Centroid(pts), OffsetPolygon(pts, linePx), ink);
    FillFan(Centroid(pts), pts, fill);
}

struct FoliageTone {
    Color ink, shade, base, light;
};

constexpr FoliageTone kTreeTones[4] = {
    {{30, 62, 30, 255}, {76, 138, 52, 255}, {116, 184, 64, 255}, {170, 216, 98, 255}},   // apple tree
    {{28, 60, 34, 255}, {66, 128, 62, 255}, {102, 174, 76, 255}, {152, 208, 108, 255}},  // blossom tree
    {{26, 54, 28, 255}, {58, 112, 50, 255}, {86, 156, 62, 255}, {132, 188, 84, 255}},    // deep oak
    {{40, 66, 30, 255}, {108, 152, 58, 255}, {154, 198, 84, 255}, {204, 230, 132, 255}}, // birch (Phase 4A)
};

struct Clump {
    Vector2 p;  // world units relative to the sprite centre
    float r;
};

// Organic canopy: a ring of leaf clumps around a crown clump. Clumps are shaded one by
// one from back to front so every lump reads as its own rounded mass.
std::vector<Clump> CanopyClumps(float R, int ringCount, float ringDist, float ringRadius, float crown, float seed) {
    std::vector<Clump> clumps;
    for (int i = 0; i < ringCount; ++i) {
        const float a = seed + kTau * static_cast<float>(i) / static_cast<float>(ringCount);
        const float d = R * ringDist * (1.0f + 0.09f * std::sin(seed * 3.0f + static_cast<float>(i) * 2.1f));
        const float r = R * ringRadius * (1.0f + 0.12f * std::sin(seed * 5.0f + static_cast<float>(i) * 1.7f));
        clumps.push_back({{std::cos(a) * d, std::sin(a) * d}, r});
    }
    std::sort(clumps.begin(), clumps.end(), [](const Clump& a, const Clump& b) { return a.p.y < b.p.y; });
    clumps.push_back({{-R * 0.04f, -R * 0.05f}, R * crown});  // crown on top
    return clumps;
}

void PaintFoliage(const BakeCanvas& c, const std::vector<Clump>& clumps, const FoliageTone& t, float line,
                  float detailSeed) {
    for (const Clump& k : clumps) DrawCircleV(c.P(k.p.x, k.p.y), c.S(k.r + line), t.ink);
    for (const Clump& k : clumps) DrawCircleV(c.P(k.p.x, k.p.y), c.S(k.r), t.shade);
    for (std::size_t i = 0; i < clumps.size(); ++i) {
        const Clump& k = clumps[i];
        // The crown clump gets a soft darker rim so it sits above the ring.
        if (i + 1 == clumps.size()) DrawCircleV(c.P(k.p.x, k.p.y), c.S(k.r + line * 0.5f), Mix(t.shade, t.ink, 0.35f));
        DrawCircleV(c.P(k.p.x, k.p.y), c.S(k.r), t.shade);
        DrawCircleV(c.P(k.p.x - k.r * 0.12f, k.p.y - k.r * 0.15f), c.S(k.r * 0.82f), t.base);
        DrawCircleV(c.P(k.p.x - k.r * 0.34f, k.p.y - k.r * 0.38f), c.S(k.r * 0.30f), t.light);
    }
    // Small leaf marks give the masses a foliage texture without noise.
    for (std::size_t i = 0; i < clumps.size(); ++i) {
        const Clump& k = clumps[i];
        const float a = detailSeed + static_cast<float>(i) * 2.3f;
        const Vector2 m{k.p.x + std::cos(a) * k.r * 0.35f, k.p.y + std::sin(a) * k.r * 0.30f + k.r * 0.12f};
        const float s = k.r * 0.16f;
        DrawLineEx(c.P(m.x - s, m.y - s * 0.6f), c.P(m.x, m.y), c.S(line * 0.45f), t.shade);
        DrawLineEx(c.P(m.x, m.y), c.P(m.x + s, m.y - s * 0.6f), c.S(line * 0.45f), t.shade);
    }
}

void PaintTree(const BakeCanvas& c, int variant) {
    const float R = sprites::kTreeRadius;
    const FoliageTone& t = kTreeTones[variant];
    if (variant == 3) {
        // Birch: an airy crown of many small, sunlit clumps with a few yellow leaves.
        const auto clumps = CanopyClumps(R, 10, 0.60f, 0.30f, 0.42f, 2.6f);
        PaintFoliage(c, clumps, t, 5.0f, 4.0f);
        const Vector2 gold[] = {{-0.48f, -0.30f}, {0.40f, -0.44f}, {0.56f, 0.20f}, {-0.20f, 0.50f}, {0.10f, -0.08f}};
        for (const Vector2& g : gold) {
            const auto leaf = MakeLeaf(c.P(g.x * R, g.y * R), -0.8f + g.x * 2.0f, c.S(11.0f), c.S(6.0f), 8);
            FillFan(Centroid(leaf), Inflate(leaf, Centroid(leaf), c.S(1.6f)), t.ink);
            FillFan(Centroid(leaf), leaf, Color{238, 206, 84, 255});
        }
        return;
    }
    const int ring = variant == 1 ? 8 : 7;
    const auto clumps = CanopyClumps(R, ring, 0.56f, 0.38f, 0.50f, 0.35f + 0.9f * static_cast<float>(variant));
    PaintFoliage(c, clumps, t, 5.0f, 1.0f + static_cast<float>(variant));
    if (variant == 0) {
        // Apples (trees drop them): red fruit with a highlight, tucked between clumps.
        const Vector2 apples[] = {{-0.40f, 0.30f}, {0.38f, -0.36f}, {0.52f, 0.30f}, {-0.10f, -0.62f}, {0.08f, 0.22f}};
        for (const Vector2& a : apples) {
            const Vector2 p = c.P(a.x * R, a.y * R);
            DrawCircleV(p, c.S(8.5f), palette::kInk);
            DrawCircleV(p, c.S(6.0f), Color{222, 52, 62, 255});
            DrawCircleV(c.P(a.x * R - 1.8f, a.y * R - 2.0f), c.S(2.2f), Color{255, 170, 170, 255});
        }
    } else if (variant == 1) {
        // Blossoms: five-dot flowers.
        const Vector2 blossoms[] = {{-0.46f, -0.18f}, {0.30f, -0.50f}, {0.50f, 0.16f}, {-0.16f, 0.44f}, {0.02f, -0.12f},
                                    {-0.58f, 0.36f}};
        for (const Vector2& b : blossoms) {
            for (int i = 0; i < 5; ++i) {
                const float a = kTau * static_cast<float>(i) / 5.0f;
                DrawCircleV(c.P(b.x * R + std::cos(a) * 4.0f, b.y * R + std::sin(a) * 4.0f), c.S(3.6f), Color{255, 236, 244, 255});
            }
            DrawCircleV(c.P(b.x * R, b.y * R), c.S(2.6f), Color{255, 200, 90, 255});
        }
    }
}

void PaintTrunk(const BakeCanvas& c) {
    const float R = sprites::kTrunkRadius;
    const Vector2 center = c.P(0.0f, 0.0f);
    // Root flare: five rounded roots spreading into the ground.
    const auto roots = MakeStar(center, 5, c.S(R * 1.08f), c.S(R * 0.78f), -kPi * 0.5f + 0.3f, 1.6f, 160);
    InkFill(roots, c.S(4.0f), palette::kTrunkFill, palette::kTrunkOutline);
    FillFan(center, ScaleAbout(roots, c.P(-R * 0.15f, -R * 0.2f), 0.82f), Color{144, 100, 62, 255});
    FillCircleOutlined(center, c.S(R * 0.74f), c.S(3.0f), palette::kTrunkFill, palette::kTrunkOutline);
    DrawCircleV(center, c.S(R * 0.56f), palette::kTrunkRing);
    DrawCircleV(center, c.S(R * 0.46f), palette::kTrunkFill);
    DrawCircleV(center, c.S(R * 0.22f), palette::kTrunkCore);
    DrawCircleV(c.P(-R * 0.30f, -R * 0.34f), c.S(R * 0.12f), Color{160, 116, 76, 255});
}

void PaintBush(const BakeCanvas& c, int variant) {
    const float R = sprites::kBushRadius;
    const FoliageTone t{{24, 52, 24, 255}, {52, 104, 44, 255}, {80, 146, 56, 255}, {124, 182, 80, 255}};
    const auto clumps = CanopyClumps(R, 5 + variant, 0.50f, 0.44f, 0.52f, 0.6f + 1.1f * static_cast<float>(variant));
    PaintFoliage(c, clumps, t, 3.5f, 2.0f + static_cast<float>(variant));
    if (variant == 2) {
        const Vector2 flowers[] = {{-0.42f, -0.20f}, {0.36f, -0.30f}, {0.10f, 0.40f}};
        for (const Vector2& f : flowers) {
            for (int i = 0; i < 5; ++i) {
                const float a = kTau * static_cast<float>(i) / 5.0f;
                DrawCircleV(c.P(f.x * R + std::cos(a) * 2.6f, f.y * R + std::sin(a) * 2.6f), c.S(2.4f), Color{255, 226, 96, 255});
            }
            DrawCircleV(c.P(f.x * R, f.y * R), c.S(1.6f), Color{232, 128, 40, 255});
        }
    }
}

struct RockTone {
    Color ink{52, 46, 48, 255};
    Color side{116, 110, 108, 255};
    Color top{168, 162, 154, 255};
    Color light{206, 200, 188, 255};
    Color crack{122, 116, 112, 255};
};

// One faceted boulder: irregular rounded polygon, darker side, lit top facet,
// highlight on the top-left and a crack.
void Boulder(const BakeCanvas& c, Vector2 at, float r, int sides, float seed, float line, bool moss = false) {
    const RockTone t;
    std::vector<Vector2> raw;
    for (int i = 0; i < sides; ++i) {
        const float a = seed + kTau * static_cast<float>(i) / static_cast<float>(sides) +
                        0.22f * std::sin(seed * 3.0f + static_cast<float>(i) * 1.7f);
        const float rr = r * (0.90f + 0.12f * std::sin(seed * 5.0f + static_cast<float>(i) * 2.3f));
        raw.push_back(c.P(at.x + std::cos(a) * rr, at.y + std::sin(a) * rr * 0.88f));
    }
    const auto body = SmoothClosed(raw, 2);
    InkFill(body, c.S(line), t.side, t.ink);
    const auto top = ScaleAbout(body, c.P(at.x - r * 0.22f, at.y - r * 0.32f), 0.74f);
    FillFan(Centroid(top), top, t.top);
    const auto shine = ScaleAbout(body, c.P(at.x - r * 0.52f, at.y - r * 0.58f), 0.30f);
    FillFan(Centroid(shine), shine, t.light);
    // Crack from the top facet edge towards the shaded side.
    const Vector2 a = c.P(at.x + r * 0.18f, at.y - r * 0.05f);
    const Vector2 b = c.P(at.x + r * 0.34f, at.y + r * 0.18f);
    const Vector2 d = c.P(at.x + r * 0.30f, at.y + r * 0.36f);
    DrawLineEx(a, b, c.S(line * 0.5f), t.crack);
    DrawLineEx(b, d, c.S(line * 0.45f), t.crack);
    if (moss) {
        const auto patch = MakeBlob(c.P(at.x - r * 0.10f, at.y - r * 0.40f), c.S(r * 0.26f), 0.12f, seed, seed * 2.0f, 40);
        FillFan(Centroid(patch), patch, Color{110, 160, 66, 255});
        DrawCircleV(c.P(at.x - r * 0.18f, at.y - r * 0.47f), c.S(r * 0.08f), Color{150, 196, 92, 255});
    }
}

void PaintRock(const BakeCanvas& c, int variant) {
    const float R = sprites::kRockRadius;
    const float line = 4.2f;
    if (variant == 0) {
        Boulder(c, {-R * 0.08f, -R * 0.04f}, R * 0.80f, 6, 0.4f, line);
        Boulder(c, {R * 0.60f, R * 0.44f}, R * 0.34f, 5, 1.9f, line);
    } else if (variant == 1) {
        Boulder(c, {R * 0.04f, -R * 0.02f}, R * 0.72f, 7, 2.2f, line);
        Boulder(c, {-R * 0.62f, R * 0.40f}, R * 0.30f, 5, 0.9f, line);
        Boulder(c, {R * 0.56f, R * 0.56f}, R * 0.22f, 5, 3.1f, line);
    } else {
        Boulder(c, {-R * 0.16f, -R * 0.08f}, R * 0.72f, 5, 1.3f, line, true);
        Boulder(c, {R * 0.46f, R * 0.30f}, R * 0.46f, 6, 2.7f, line);
    }
}

void PaintPebble(const BakeCanvas& c, int variant) {
    const float R = sprites::kPebbleRadius;
    Boulder(c, {0.0f, 0.0f}, R * 0.95f, 5 + variant, 0.8f + 1.7f * static_cast<float>(variant), 2.4f);
}

void PaintGrass(const BakeCanvas& c, int variant) {
    const float R = sprites::kGrassRadius;
    const Vector2 center = c.P(0.0f, 0.0f);
    const int blades = 4 + variant;
    for (int i = 0; i < blades; ++i) {
        const float angle = -kPi * 0.5f + (static_cast<float>(i) - static_cast<float>(blades - 1) * 0.5f) * 0.62f +
                            0.15f * static_cast<float>(variant);
        const float length = c.S(R * (0.85f + 0.15f * std::sin(static_cast<float>(i) * 2.3f)));
        const auto blade = MakeLeaf(center, angle, length, c.S(R * 0.36f), 10);
        FillFan(Centroid(blade), blade, palette::kGrass[(i + variant) % 3]);
    }
    DrawCircleV(center, c.S(R * 0.16f), palette::kGrass[(variant + 1) % 3]);
}

void PaintFlower(const BakeCanvas& c, int variant) {
    const float R = sprites::kFlowerRadius;
    const Vector2 center = c.P(0.0f, 0.0f);
    const float petalRadius = R * 0.42f;
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < 5; ++i) {
            const float angle = -kPi * 0.5f + kTau * static_cast<float>(i) / 5.0f;
            const Vector2 p = Add(center, Scale(FromAngle(angle), c.S(R * 0.52f)));
            if (pass == 0) {
                DrawCircleV(p, c.S(petalRadius + 1.5f), palette::kFlowerOutline);
            } else {
                DrawCircleV(p, c.S(petalRadius), palette::kFlowerPetal[variant]);
            }
        }
    }
    FillCircleOutlined(center, c.S(R * 0.30f), c.S(1.2f), palette::kFlowerCenter[variant], palette::kFlowerOutline);
}

void PaintGroundLeaf(const BakeCanvas& c, int variant, Color color) {
    const float R = sprites::kLeafRadius;
    const Vector2 center = c.P(0.0f, 0.0f);
    if (variant == 0) {
        // Five-lobed leaf with a short stem, like a pressed maple leaf.
        const auto leaf = MakeStar(center, 5, c.S(R * 0.92f), c.S(R * 0.48f), -kPi * 0.5f, 0.75f, 160);
        FillFan(center, leaf, color);
        DrawLineEx(center, c.P(0.0f, R * 0.98f), c.S(5.0f), color);
    } else if (variant == 1) {
        const auto leaf = MakeLeaf(c.P(-R * 0.9f, R * 0.2f), -0.25f, c.S(R * 1.8f), c.S(R * 0.8f), 18);
        FillFan(Centroid(leaf), leaf, color);
    } else {
        // Three small leaves on a sprig.
        for (int i = 0; i < 3; ++i) {
            const float angle = -kPi * 0.5f + (static_cast<float>(i) - 1.0f) * 0.9f;
            const auto leaf = MakeLeaf(center, angle, c.S(R * 0.95f), c.S(R * 0.48f), 14);
            FillFan(Centroid(leaf), leaf, color);
        }
        DrawLineEx(center, c.P(0.0f, R * 0.7f), c.S(4.0f), color);
    }
}

void PaintPlayerBody(const BakeCanvas& c) {
    // Top-down explorer facing +X: round head, swept hair with a fringe, sprout, big eyes,
    // and a travel backpack with a rolled leaf-green blanket that breaks the round silhouette.
    const float R = sprites::kPlayerBodyRadius;
    const float line = 4.5f;
    const Color ink = palette::kInk;
    const Color leather{150, 96, 56, 255};
    const Color leatherDark{116, 72, 42, 255};
    const Color blanket{98, 156, 78, 255};

    // Backpack behind the head.
    const auto pack = SmoothClosed({c.P(-R * 0.55f, -R * 0.56f), c.P(-R * 1.18f, -R * 0.50f), c.P(-R * 1.18f, R * 0.50f),
                                    c.P(-R * 0.55f, R * 0.56f)},
                                   2);
    InkFill(pack, c.S(line), leather, ink);
    FillFan(Centroid(pack), ScaleAbout(pack, c.P(-R * 1.18f, 0.0f), 0.55f), leatherDark);
    // Bedroll strapped across the top of the pack.
    const Vector2 b0 = c.P(-R * 1.02f, -R * 0.70f);
    const Vector2 b1 = c.P(-R * 1.02f, R * 0.70f);
    DrawLineEx(b0, b1, c.S(R * 0.40f + line * 2.0f), ink);
    DrawCircleV(b0, c.S(R * 0.20f + line), ink);
    DrawCircleV(b1, c.S(R * 0.20f + line), ink);
    DrawLineEx(b0, b1, c.S(R * 0.40f), blanket);
    DrawCircleV(b0, c.S(R * 0.20f), Color{120, 178, 96, 255});
    DrawCircleV(b1, c.S(R * 0.20f), Color{120, 178, 96, 255});
    DrawCircleV(b0, c.S(R * 0.08f), blanket);
    DrawCircleV(b1, c.S(R * 0.08f), blanket);
    DrawLineEx(c.P(-R * 1.10f, -R * 0.60f), c.P(-R * 1.10f, R * 0.60f), c.S(2.5f), Color{140, 196, 112, 255});
    for (float y : {-0.34f, 0.34f}) {  // straps
        DrawLineEx(c.P(-R * 1.24f, R * y), c.P(-R * 0.80f, R * y), c.S(4.5f), leatherDark);
        DrawCircleV(c.P(-R * 0.90f, R * y), c.S(2.6f), Color{236, 196, 92, 255});
    }

    // Ears, then the head with a soft rim shade.
    for (float s : {-1.0f, 1.0f}) FillCircleOutlined(c.P(R * 0.02f, s * R * 0.96f), c.S(R * 0.17f), c.S(line * 0.8f), palette::kSkin, ink);
    const Vector2 center = c.P(0.0f, 0.0f);
    FillCircleOutlined(center, c.S(R), c.S(line), gfx::ShadowTone(palette::kSkin, 0.55f), ink);
    DrawCircleV(c.P(R * 0.05f, -R * 0.04f), c.S(R * 0.90f), palette::kSkin);

    // Hair: covers the back of the head and ends in a scalloped fringe.
    std::vector<Vector2> hair;
    for (int i = 0; i <= 24; ++i) {
        const float a = kPi * 0.56f + kPi * 0.88f * static_cast<float>(i) / 24.0f;
        hair.push_back(c.P(std::cos(a) * R * 0.97f, std::sin(a) * R * 0.97f));
    }
    const int bumps = 4;
    for (int i = 0; i <= bumps * 4; ++i) {
        const float u = static_cast<float>(i) / static_cast<float>(bumps * 4);
        const float y = Lerp(-0.86f, 0.86f, u);
        const float x = 0.02f + 0.16f * std::fabs(std::sin(kPi * u * static_cast<float>(bumps))) -
                        0.18f * std::fabs(y);
        hair.push_back(c.P(R * x, R * y));
    }
    const auto hairSmooth = SmoothClosed(hair, 1);
    InkFill(hairSmooth, c.S(2.6f), palette::kHair, ink);
    const auto shine = MakeEllipse(c.P(-R * 0.42f, -R * 0.30f), c.S(R * 0.30f), c.S(R * 0.11f), -0.7f, 40);
    FillFan(Centroid(shine), shine, palette::kHairLight);
    DrawCircleV(c.P(-R * 0.62f, R * 0.18f), c.S(R * 0.07f), palette::kHairLight);

    // Sprout: the little two-leaf sprout that marks an ELYMON explorer.
    DrawLineEx(c.P(-R * 0.30f, 0.0f), c.P(-R * 0.48f, -R * 0.10f), c.S(3.5f), ink);
    for (float a : {-2.2f, -3.6f}) {
        const auto leaf = MakeLeaf(c.P(-R * 0.46f, -R * 0.10f), a, c.S(R * 0.58f), c.S(R * 0.32f), 10);
        InkFill(leaf, c.S(2.2f), palette::kSprout, ink);
        DrawLineEx(c.P(-R * 0.46f, -R * 0.10f),
                   Add(c.P(-R * 0.46f, -R * 0.10f), Scale(FromAngle(a), c.S(R * 0.40f))), c.S(1.4f),
                   Color{92, 160, 52, 255});
    }

    // Face: big friendly eyes with highlights, brows, blush and a hint of a nose.
    for (float s : {-1.0f, 1.0f}) {
        const Vector2 eye = c.P(R * 0.52f, s * R * 0.30f);
        DrawCircleV(eye, c.S(R * 0.14f), ink);
        DrawCircleV(c.P(R * 0.54f, s * R * 0.30f), c.S(R * 0.08f), Color{92, 60, 40, 255});
        DrawCircleV(c.P(R * 0.47f, s * R * 0.30f - R * 0.05f), c.S(R * 0.055f), WHITE);
        DrawCircleV(c.P(R * 0.58f, s * R * 0.30f + R * 0.05f), c.S(R * 0.025f), WHITE);
        DrawLineEx(c.P(R * 0.30f, s * R * 0.20f), c.P(R * 0.28f, s * R * 0.42f), c.S(2.6f), palette::kHair);
        const auto blush = MakeEllipse(c.P(R * 0.40f, s * R * 0.60f), c.S(R * 0.11f), c.S(R * 0.07f), 0.0f, 24);
        FillFan(Centroid(blush), blush, palette::kCheek);
    }
    DrawCircleV(c.P(R * 0.84f, 0.0f), c.S(R * 0.07f), gfx::ShadowTone(palette::kSkin, 0.6f));
}

void PaintHand(const BakeCanvas& c) {
    // Hand with a leaf-green wristband (matches the bedroll), drawn over the head edge
    // so it reads as a hand reaching forward, never as an ear.
    const float R = sprites::kHandRadius;
    const Color band{92, 152, 74, 255};
    FillCircleOutlined(c.P(0.0f, 0.0f), c.S(R), c.S(4.0f), gfx::ShadowTone(palette::kSkin, 0.6f), palette::kInk);
    DrawCircleV(c.P(-R * 0.08f, -R * 0.08f), c.S(R * 0.80f), palette::kSkin);
    DrawCircleV(c.P(-R * 0.30f, -R * 0.32f), c.S(R * 0.26f), palette::kSkinLight);
    // Knuckle line and wristband at the back of the hand.
    DrawLineEx(c.P(R * 0.40f, -R * 0.50f), c.P(R * 0.40f, R * 0.50f), c.S(1.6f), gfx::ShadowTone(palette::kSkin, 0.9f));
    const auto cuff = SmoothClosed({c.P(-R * 0.55f, -R * 0.95f), c.P(-R * 1.05f, -R * 0.75f), c.P(-R * 1.05f, R * 0.75f),
                                    c.P(-R * 0.55f, R * 0.95f)},
                                   2);
    InkFill(cuff, c.S(3.0f), band, palette::kInk);
}


// ---------------------------------------------------------------------------
// Phase 2: tools, logs and resource icons
// ---------------------------------------------------------------------------
constexpr Color kToolOutline{38, 28, 20, 255};
constexpr Color kHandle{138, 90, 50, 255};
constexpr Color kHandleLight{170, 118, 68, 255};
constexpr Color kWrap{92, 58, 34, 255};

// Outline a polygon with a constant thickness (works for long thin shapes too).
void StrokePolygon(const std::vector<Vector2>& pts, float thickness, Color color) {
    const std::size_t n = pts.size();
    for (std::size_t i = 0; i < n; ++i) {
        DrawLineEx(pts[i], pts[(i + 1) % n], thickness, color);
        DrawCircleV(pts[i], thickness * 0.5f, color);
    }
}

void FillOutlined(const BakeCanvas& c, const std::vector<Vector2>& localPts, float outline, Color fill) {
    std::vector<Vector2> pts;
    pts.reserve(localPts.size());
    for (const Vector2& p : localPts) pts.push_back(c.P(p.x, p.y));
    StrokePolygon(pts, c.S(outline * 2.0f), kToolOutline);
    FillFan(Centroid(pts), pts, kToolOutline);
    FillFan(Centroid(pts), pts, fill);
}

void Capsule(const BakeCanvas& c, Vector2 a, Vector2 b, float width, Color color) {
    DrawLineEx(c.P(a.x, a.y), c.P(b.x, b.y), c.S(width), color);
    DrawCircleV(c.P(a.x, a.y), c.S(width * 0.5f), color);
    DrawCircleV(c.P(b.x, b.y), c.S(width * 0.5f), color);
}

void PaintHandle(const BakeCanvas& c, float x0, float x1) {
    Capsule(c, {x0, 0.0f}, {x1, 0.0f}, 12.0f, kToolOutline);
    Capsule(c, {x0, 0.0f}, {x1, 0.0f}, 6.5f, kHandle);
    DrawLineEx(c.P(x0 + 2.0f, -1.2f), c.P(x1 - 2.0f, -1.2f), c.S(2.0f), kHandleLight);
    // Leather wrap at the grip.
    for (int i = 0; i < 3; ++i) {
        const float x = x0 + 4.0f + static_cast<float>(i) * 5.0f;
        DrawLineEx(c.P(x, -3.2f), c.P(x + 2.5f, 3.2f), c.S(2.2f), kWrap);
    }
}

void PaintSword(const BakeCanvas& c, Color tier) {
    const float L = sprites::kSwordLength * 0.5f;  // half length
    const Color light = Mix(tier, WHITE, 0.45f);
    const Color dark = Shade(tier, 0.68f);
    PaintHandle(c, -L, -L + 22.0f);
    FillCircleOutlined(c.P(-L, 0.0f), c.S(4.5f), c.S(3.0f), dark, kToolOutline);
    // Blade
    FillOutlined(c, {{-L + 26.0f, -6.5f}, {L - 14.0f, -6.5f}, {L, 0.0f}, {L - 14.0f, 6.5f}, {-L + 26.0f, 6.5f}}, 2.6f,
                 tier);
    DrawLineEx(c.P(-L + 28.0f, -2.6f), c.P(L - 14.0f, -2.6f), c.S(2.4f), light);
    DrawLineEx(c.P(-L + 28.0f, 3.6f), c.P(L - 15.0f, 3.6f), c.S(1.6f), dark);
    // Cross guard
    Capsule(c, {-L + 23.0f, -14.0f}, {-L + 23.0f, 14.0f}, 10.0f, kToolOutline);
    Capsule(c, {-L + 23.0f, -14.0f}, {-L + 23.0f, 14.0f}, 5.0f, dark);
}

void PaintAxe(const BakeCanvas& c, Color tier) {
    const float L = sprites::kAxeLength * 0.5f;
    const Color light = Mix(tier, WHITE, 0.45f);
    const Color dark = Shade(tier, 0.68f);
    PaintHandle(c, -L, L - 4.0f);
    // Fan-shaped blade on the leading (-Y) side: narrow neck, wide curved cutting edge.
    const Vector2 ec{21.0f, -12.0f};
    const float er = 19.0f;
    const float a0 = 3.93f;  // ~225 deg
    const float a1 = 5.50f;  // ~315 deg
    std::vector<Vector2> blade{{17.0f, -5.0f}};
    for (int i = 0; i <= 16; ++i) {
        const float a = a0 + (a1 - a0) * static_cast<float>(i) / 16.0f;
        blade.push_back({ec.x + std::cos(a) * er, ec.y + std::sin(a) * er});
    }
    blade.push_back({26.0f, -5.0f});
    FillOutlined(c, blade, 2.6f, tier);
    for (int i = 1; i < 16; ++i) {
        const float b0 = a0 + (a1 - a0) * static_cast<float>(i - 1) / 16.0f;
        const float b1 = a0 + (a1 - a0) * static_cast<float>(i) / 16.0f;
        DrawLineEx(c.P(ec.x + std::cos(b0) * (er - 4.0f), ec.y + std::sin(b0) * (er - 4.0f)),
                   c.P(ec.x + std::cos(b1) * (er - 4.0f), ec.y + std::sin(b1) * (er - 4.0f)), c.S(2.6f), light);
    }
    // Socket around the handle.
    FillOutlined(c, {{15.0f, -7.0f}, {28.0f, -7.0f}, {28.0f, 6.0f}, {15.0f, 6.0f}}, 2.4f, dark);
}

void PaintPickaxe(const BakeCanvas& c, Color tier) {
    const float L = sprites::kPickaxeLength * 0.5f;
    const Color light = Mix(tier, WHITE, 0.45f);
    const Color dark = Shade(tier, 0.68f);
    PaintHandle(c, -L, L - 6.0f);
    // Curved head bending back towards the handle, pointed at both ends.
    std::vector<Vector2> front;
    std::vector<Vector2> back;
    const int n = 18;
    for (int i = 0; i <= n; ++i) {
        const float u = static_cast<float>(i) / static_cast<float>(n);
        const float k = 2.0f * u - 1.0f;
        const float y = -31.0f + 62.0f * u;
        const float x = 28.0f - 11.0f * k * k;
        const float w = 1.0f + 6.0f * std::sqrt(std::max(0.0f, 1.0f - k * k));
        front.push_back({x + w, y});
        back.push_back({x - w, y});
    }
    std::vector<Vector2> head = front;
    head.insert(head.end(), back.rbegin(), back.rend());
    FillOutlined(c, head, 2.6f, tier);
    for (int i = 3; i < n - 2; ++i) {
        const float u0 = static_cast<float>(i) / static_cast<float>(n);
        const float u1 = static_cast<float>(i + 1) / static_cast<float>(n);
        const float k0 = 2.0f * u0 - 1.0f;
        const float k1 = 2.0f * u1 - 1.0f;
        DrawLineEx(c.P(28.0f - 11.0f * k0 * k0 + 2.5f, -31.0f + 62.0f * u0),
                   c.P(28.0f - 11.0f * k1 * k1 + 2.5f, -31.0f + 62.0f * u1), c.S(2.2f), light);
    }
    FillCircleOutlined(c.P(28.0f, 0.0f), c.S(5.0f), c.S(2.4f), dark, kToolOutline);
}

void PaintLog(const BakeCanvas& c, int variant) {
    const float R = sprites::kLogRadius;
    const float half = R * 0.66f;
    const float w = R * 0.62f;
    const Color bark{123, 82, 50, 255};
    const Color barkDark{98, 64, 38, 255};
    const Color endWood{214, 165, 108, 255};
    const Color ring{185, 131, 79, 255};
    if (variant == 1) {
        // Small broken branch with a leaf.
        Capsule(c, {-R * 0.1f, -w * 0.3f}, {-R * 0.45f, -w * 1.15f}, 8.0f, kToolOutline);
        Capsule(c, {-R * 0.1f, -w * 0.3f}, {-R * 0.45f, -w * 1.15f}, 3.5f, bark);
        const auto leaf = MakeLeaf(c.P(-R * 0.45f, -w * 1.15f), -2.2f, c.S(13.0f), c.S(7.0f), 8);
        FillFan(Centroid(leaf), Inflate(leaf, Centroid(leaf), c.S(1.5f)), palette::kLeafOutline);
        FillFan(Centroid(leaf), leaf, palette::kSprout);
    }
    Capsule(c, {-half, 0.0f}, {half, 0.0f}, w + 8.0f, kToolOutline);
    Capsule(c, {-half, 0.0f}, {half, 0.0f}, w, bark);
    DrawLineEx(c.P(-half, -w * 0.18f), c.P(half * 0.6f, -w * 0.18f), c.S(2.5f), barkDark);
    DrawLineEx(c.P(-half * 0.6f, w * 0.22f), c.P(half * 0.4f, w * 0.22f), c.S(2.5f), barkDark);
    DrawLineEx(c.P(-half * 0.9f, -w * 0.32f), c.P(-half * 0.1f, -w * 0.32f), c.S(2.0f), Color{150, 104, 66, 255});
    // Cut end showing the rings.
    const Vector2 end = c.P(half + w * 0.05f, 0.0f);
    FillCircleOutlined(end, c.S(w * 0.42f), c.S(3.0f), endWood, kToolOutline);
    DrawCircleV(end, c.S(w * 0.28f), ring);
    DrawCircleV(end, c.S(w * 0.2f), endWood);
    DrawCircleV(end, c.S(w * 0.07f), ring);
}

void PaintIconWood(const BakeCanvas& c) {
    const float R = sprites::kIconRadius;
    const float a = -0.55f;
    const Vector2 d{std::cos(a), std::sin(a)};
    const Vector2 p0{-d.x * R * 0.55f, -d.y * R * 0.55f};
    const Vector2 p1{d.x * R * 0.45f, d.y * R * 0.45f};
    Capsule(c, p0, p1, R * 0.95f + 4.0f, kToolOutline);
    Capsule(c, p0, p1, R * 0.95f, Color{123, 82, 50, 255});
    const Vector2 end = c.P(p1.x + d.x * 2.0f, p1.y + d.y * 2.0f);
    FillCircleOutlined(end, c.S(R * 0.42f), c.S(2.0f), Color{214, 165, 108, 255}, kToolOutline);
    DrawCircleV(end, c.S(R * 0.22f), Color{185, 131, 79, 255});
}

void PaintIconStone(const BakeCanvas& c) {
    const float R = sprites::kIconRadius;
    const Vector2 center = c.P(0.0f, 0.0f);
    const auto body = MakeBlob(center, c.S(R * 0.85f), 0.07f, 1.3f, 2.2f, 64);
    FillFan(center, Inflate(body, center, c.S(2.5f)), palette::kRockOutline);
    FillFan(center, body, palette::kRockFill[0]);
    DrawCircleV(c.P(-R * 0.15f, -R * 0.2f), c.S(R * 0.45f), palette::kRockLight[0]);
    DrawCircleV(c.P(-R * 0.3f, -R * 0.35f), c.S(R * 0.14f), palette::kRockHighlight);
}

void PaintIconGold(const BakeCanvas& c) {
    const float R = sprites::kIconRadius;
    const Vector2 center = c.P(0.0f, 0.0f);
    FillCircleOutlined(center, c.S(R * 0.85f), c.S(2.5f), Color{240, 182, 40, 255}, Color{110, 70, 14, 255});
    DrawCircleV(center, c.S(R * 0.62f), Color{255, 214, 92, 255});
    DrawCircleV(center, c.S(R * 0.48f), Color{246, 196, 58, 255});
    DrawRectangleRec({c.P(-R * 0.1f, -R * 0.32f).x, c.P(-R * 0.1f, -R * 0.32f).y, c.S(R * 0.2f), c.S(R * 0.64f)},
                     Color{255, 232, 150, 255});
    DrawCircleV(c.P(-R * 0.4f, -R * 0.4f), c.S(R * 0.12f), WHITE);
}

void PaintIconShard(const BakeCanvas& c) {
    const float R = sprites::kIconRadius;
    const Color fill{168, 120, 255, 255};
    FillOutlined(c, {{0.0f, -R * 0.95f}, {R * 0.55f, -R * 0.1f}, {0.0f, R * 0.95f}, {-R * 0.55f, -R * 0.1f}}, 1.6f, fill);
    FillOutlined(c, {{0.0f, -R * 0.95f}, {R * 0.55f, -R * 0.1f}, {0.0f, -R * 0.05f}}, 0.0f, Color{214, 190, 255, 255});
}

void PaintIconCore(const BakeCanvas& c) {
    const float R = sprites::kIconRadius;
    const Vector2 center = c.P(0.0f, 0.0f);
    FillCircleOutlined(center, c.S(R * 0.8f), c.S(2.5f), Color{232, 72, 88, 255}, Color{70, 16, 26, 255});
    DrawCircleV(center, c.S(R * 0.5f), Color{255, 122, 120, 255});
    DrawCircleV(center, c.S(R * 0.22f), Color{255, 226, 200, 255});
    DrawCircleV(c.P(-R * 0.35f, -R * 0.38f), c.S(R * 0.12f), WHITE);
}

SpriteDefinition ToolSprite(ToolKind kind, int tier, Color color) {
    const float length = kind == ToolKind::Sword ? sprites::kSwordLength
                         : kind == ToolKind::Axe ? sprites::kAxeLength
                                                  : sprites::kPickaxeLength;
    const float height = kind == ToolKind::Sword ? 34.0f : kind == ToolKind::Axe ? 56.0f : 74.0f;
    const float margin = 6.0f;
    SpriteDefinition def;
    def.id = sprites::ToolSpriteId(kind, tier);
    def.worldWidth = length + margin * 2.0f;
    def.worldHeight = height + margin * 2.0f;
    def.baseRadius = length * 0.5f;
    def.supersample = 4.0f;
    // Pivot on the grip, 9 units from the end of the handle.
    def.pivot = {(margin + 9.0f) / def.worldWidth, 0.5f};
    def.painter = [kind, color](const BakeCanvas& c) {
        if (kind == ToolKind::Sword) PaintSword(c, color);
        if (kind == ToolKind::Axe) PaintAxe(c, color);
        if (kind == ToolKind::Pickaxe) PaintPickaxe(c, color);
    };
    return def;
}

// ---------------------------------------------------------------------------------------------
// Phase 4A - Verdant Forest decoration (top-left light, one ink per material, 2-3 tones).
// ---------------------------------------------------------------------------------------------

void PaintBirchTrunk(const BakeCanvas& c) {
    const float R = sprites::kTrunkRadius;
    const Vector2 center = c.P(0.0f, 0.0f);
    const Color ink{58, 52, 48, 255};
    const auto roots = MakeStar(center, 5, c.S(R * 1.0f), c.S(R * 0.76f), -kPi * 0.5f + 0.9f, 1.6f, 160);
    InkFill(roots, c.S(4.0f), Color{214, 208, 196, 255}, ink);
    FillCircleOutlined(center, c.S(R * 0.70f), c.S(3.0f), Color{240, 236, 226, 255}, ink);
    DrawCircleV(c.P(-R * 0.12f, -R * 0.14f), c.S(R * 0.48f), Color{252, 250, 244, 255});
    // Dark bark marks of the birch.
    const Vector2 marks[] = {{0.30f, -0.30f}, {-0.36f, 0.22f}, {0.18f, 0.40f}};
    for (const Vector2& m : marks) {
        DrawLineEx(c.P(m.x * R - 5.0f, m.y * R), c.P(m.x * R + 5.0f, m.y * R - 1.0f), c.S(3.0f), Color{70, 62, 56, 255});
    }
    DrawCircleV(center, c.S(R * 0.16f), Color{196, 176, 140, 255});
}

void PaintBerryBush(const BakeCanvas& c, int variant) {
    const float R = sprites::kBushRadius;
    const FoliageTone t{{22, 50, 30, 255}, {46, 100, 50, 255}, {72, 140, 62, 255}, {116, 176, 86, 255}};
    const auto clumps = CanopyClumps(R, 6, 0.50f, 0.42f, 0.50f, 1.4f + static_cast<float>(variant));
    PaintFoliage(c, clumps, t, 3.5f, 3.0f + static_cast<float>(variant));
    // Berry clusters: three glossy berries each, red (0) or blue (1).
    const Color berry = variant == 0 ? Color{214, 44, 64, 255} : Color{82, 96, 214, 255};
    const Color shine = variant == 0 ? Color{255, 168, 172, 255} : Color{176, 192, 255, 255};
    const Vector2 clusters[] = {{-0.40f, -0.26f}, {0.36f, -0.34f}, {0.30f, 0.34f}, {-0.30f, 0.38f}, {0.02f, -0.02f}};
    const Vector2 offs[] = {{0.0f, 0.0f}, {5.6f, 2.4f}, {1.6f, 6.0f}};
    for (const Vector2& k : clusters) {
        for (const Vector2& o : offs) DrawCircleV(c.P(k.x * R + o.x, k.y * R + o.y), c.S(4.8f), palette::kInk);
        for (const Vector2& o : offs) {
            DrawCircleV(c.P(k.x * R + o.x, k.y * R + o.y), c.S(3.4f), berry);
            DrawCircleV(c.P(k.x * R + o.x - 1.1f, k.y * R + o.y - 1.2f), c.S(1.2f), shine);
        }
    }
}

void PaintReed(const BakeCanvas& c, int variant) {
    const float R = sprites::kReedRadius;
    const Vector2 center = c.P(0.0f, 0.0f);
    const Color ink{30, 58, 46, 255};
    const Color blade[3] = {{104, 170, 92, 255}, {136, 194, 104, 255}, {86, 150, 86, 255}};
    const int blades = 7 + variant;
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < blades; ++i) {
            const float angle = -kPi * 0.5f + (static_cast<float>(i) - static_cast<float>(blades - 1) * 0.5f) * 0.42f +
                                0.2f * std::sin(static_cast<float>(i) * 1.7f + static_cast<float>(variant));
            const float length = c.S(R * (0.80f + 0.20f * std::sin(static_cast<float>(i) * 2.9f)));
            const auto leaf = MakeLeaf(center, angle, length, c.S(R * 0.20f), 10);
            if (pass == 0) {
                FillFan(Centroid(leaf), Inflate(leaf, Centroid(leaf), c.S(1.8f)), ink);
            } else {
                FillFan(Centroid(leaf), leaf, blade[(i + variant) % 3]);
            }
        }
    }
    // Cattail heads: brown capsules with a light tip.
    const int heads = 2 + variant % 2;
    for (int h = 0; h < heads; ++h) {
        const float a = -kPi * 0.5f + (static_cast<float>(h) - 0.5f * static_cast<float>(heads - 1)) * 0.55f;
        const Vector2 at = Add(center, Scale(FromAngle(a), c.S(R * 0.72f)));
        DrawLineEx(center, at, c.S(2.6f), ink);
        DrawLineEx(center, at, c.S(1.2f), Color{150, 186, 104, 255});
        const auto body = MakeEllipse(at, c.S(2.8f), c.S(5.6f), a + kPi * 0.5f, 24);
        FillFan(at, Inflate(body, at, c.S(1.6f)), Color{58, 38, 26, 255});
        FillFan(at, body, Color{150, 98, 58, 255});
        DrawCircleV(Add(at, Scale(FromAngle(a + kPi), c.S(1.8f))), c.S(1.2f), Color{200, 152, 104, 255});
    }
}

void PaintLilyPad(const BakeCanvas& c, int variant) {
    const float R = sprites::kLilyRadius;
    const Vector2 center = c.P(0.0f, 0.0f);
    const Color ink{30, 74, 52, 255};
    const Color base{88, 168, 82, 255};
    const Color shade{64, 136, 70, 255};
    const Color light{140, 204, 112, 255};
    // Round pad with a wedge notch (triangle fan around the centre).
    std::vector<Vector2> pad;
    const float notch = 0.42f;
    for (int i = 0; i <= 48; ++i) {
        const float a = notch * 0.5f + (kTau - notch) * static_cast<float>(i) / 48.0f;
        pad.push_back(Add(center, Scale(FromAngle(a), c.S(R * (0.96f + 0.03f * std::sin(a * 5.0f))))));
    }
    std::vector<Vector2> outline = Inflate(pad, center, c.S(2.2f));
    outline.push_back(Add(center, {c.S(-2.0f), 0.0f}));
    FillFan(center, outline, ink);
    std::vector<Vector2> fill = pad;
    fill.push_back(center);
    FillFan(center, fill, shade);
    std::vector<Vector2> top = ScaleAbout(pad, c.P(-R * 0.12f, -R * 0.12f), 0.84f);
    top.push_back(c.P(-R * 0.08f, -R * 0.08f));
    FillFan(c.P(-R * 0.08f, -R * 0.08f), top, base);
    DrawCircleV(c.P(-R * 0.40f, -R * 0.40f), c.S(R * 0.18f), light);
    for (int v = 0; v < 5; ++v) {
        const float a = notch + 0.5f + static_cast<float>(v) * 1.08f;
        DrawLineEx(center, Add(center, Scale(FromAngle(a), c.S(R * 0.7f))), c.S(1.2f), shade);
    }
    if (variant == 1) {
        // A small pink water lily on the pad.
        const Vector2 f = c.P(R * 0.10f, R * 0.18f);
        for (int layer = 0; layer < 2; ++layer) {
            const int n = 6;
            for (int i = 0; i < n; ++i) {
                const float a = kTau * static_cast<float>(i) / static_cast<float>(n) + static_cast<float>(layer) * 0.5f;
                const auto petal = MakeLeaf(f, a, c.S(layer == 0 ? 9.5f : 6.5f), c.S(layer == 0 ? 5.6f : 4.4f), 8);
                FillFan(Centroid(petal), Inflate(petal, Centroid(petal), c.S(1.4f)), Color{120, 54, 82, 255});
                FillFan(Centroid(petal), petal, layer == 0 ? Color{246, 160, 196, 255} : Color{255, 214, 230, 255});
            }
        }
        DrawCircleV(f, c.S(2.6f), Color{255, 214, 92, 255});
    }
}

void PaintFallingLeaf(const BakeCanvas& c, int variant) {
    const float R = sprites::kFallingLeafRadius;
    const Color fill = variant == 0 ? Color{132, 190, 78, 255} : Color{222, 196, 82, 255};
    const Color ink = variant == 0 ? Color{36, 72, 34, 255} : Color{92, 70, 30, 255};
    const auto leaf = MakeLeaf(c.P(-R * 0.9f, 0.0f), 0.0f, c.S(R * 1.8f), c.S(R * 0.9f), 12);
    FillFan(Centroid(leaf), Inflate(leaf, Centroid(leaf), c.S(1.8f)), ink);
    FillFan(Centroid(leaf), leaf, fill);
    DrawLineEx(c.P(-R * 0.8f, 0.0f), c.P(R * 0.6f, 0.0f), c.S(1.2f), Mix(fill, ink, 0.45f));
}

// Butterfly wings seen from above: one sprite holds both wings, flapping = squash across the body.
void PaintButterflyWing(const BakeCanvas& c, int variant) {
    const Color colors[3] = {{255, 196, 70, 255}, {120, 196, 255, 255}, {255, 150, 196, 255}};
    const Color fill = colors[variant % 3];
    for (float side : {-1.0f, 1.0f}) {
        const auto fore = MakeEllipse(c.P(3.0f, side * 6.5f), c.S(6.0f), c.S(7.0f), side * 0.5f, 32);
        const auto hind = MakeEllipse(c.P(-4.0f, side * 5.0f), c.S(4.6f), c.S(5.4f), -side * 0.5f, 32);
        FillFan(Centroid(fore), Inflate(fore, Centroid(fore), c.S(1.6f)), palette::kInk);
        FillFan(Centroid(hind), Inflate(hind, Centroid(hind), c.S(1.6f)), palette::kInk);
        FillFan(Centroid(hind), hind, Mix(fill, WHITE, 0.25f));
        FillFan(Centroid(fore), fore, fill);
        DrawCircleV(c.P(4.5f, side * 8.0f), c.S(1.8f), WHITE);
    }
    Capsule(c, {-6.0f, 0.0f}, {6.0f, 0.0f}, 4.6f, palette::kInk);
    Capsule(c, {-5.0f, 0.0f}, {5.0f, 0.0f}, 2.2f, Color{90, 66, 52, 255});
}

void PaintButterflyBody(const BakeCanvas& c) {
    Capsule(c, {-6.0f, 0.0f}, {6.0f, 0.0f}, 4.6f, palette::kInk);
    Capsule(c, {-5.0f, 0.0f}, {5.0f, 0.0f}, 2.2f, Color{90, 66, 52, 255});
}

SpriteDefinition Painted(const std::string& id, float baseRadius, float margin, float supersample,
                         std::function<void(const BakeCanvas&)> painter) {
    SpriteDefinition def;
    def.id = id;
    def.baseRadius = baseRadius;
    def.worldWidth = (baseRadius + margin) * 2.0f;
    def.worldHeight = def.worldWidth;
    def.supersample = supersample;
    def.painter = std::move(painter);
    return def;
}

SpriteDefinition SoftCircle(const std::string& id, float density) {
    SpriteDefinition def;
    def.id = id;
    def.baseRadius = sprites::kSoftRadius;
    def.worldWidth = sprites::kSoftRadius * 2.0f;
    def.worldHeight = def.worldWidth;
    def.imageGenerator = [density]() {
        return GenImageGradientRadial(256, 256, density, Color{255, 255, 255, 255}, Color{255, 255, 255, 0});
    };
    return def;
}

#include "BiomeArt.inc"

}  // namespace

void RegisterProceduralArt(AssetManager& assets, const GreenForestConfig& forest, const EquipmentConfig& equipment) {
    assets.Register(SoftCircle(sprites::kShadow, 0.35f));
    assets.Register(SoftCircle(sprites::kSoftGlow, 0.0f));

    for (int v = 0; v < 4; ++v) {
        assets.Register(Painted(sprites::Variant(sprites::kTree, v), sprites::kTreeRadius, 10.0f, 2.0f,
                                [v](const BakeCanvas& c) { PaintTree(c, v); }));
    }
    for (int v = 0; v < 3; ++v) {
        assets.Register(Painted(sprites::Variant(sprites::kBush, v), sprites::kBushRadius, 8.0f, 3.0f,
                                [v](const BakeCanvas& c) { PaintBush(c, v); }));
        assets.Register(Painted(sprites::Variant(sprites::kRock, v), sprites::kRockRadius, 12.0f, 3.0f,
                                [v](const BakeCanvas& c) { PaintRock(c, v); }));
        assets.Register(Painted(sprites::Variant(sprites::kGrass, v), sprites::kGrassRadius, 4.0f, 3.0f,
                                [v](const BakeCanvas& c) { PaintGrass(c, v); }));
        assets.Register(Painted(sprites::Variant(sprites::kFlower, v), sprites::kFlowerRadius, 4.0f, 4.0f,
                                [v](const BakeCanvas& c) { PaintFlower(c, v); }));
        const Color leafColor = forest.leafDecalColor;
        assets.Register(Painted(sprites::Variant(sprites::kLeaf, v), sprites::kLeafRadius, 6.0f, 2.0f,
                                [v, leafColor](const BakeCanvas& c) { PaintGroundLeaf(c, v, leafColor); }));
    }
    for (int v = 0; v < 2; ++v) {
        assets.Register(Painted(sprites::Variant(sprites::kPebble, v), sprites::kPebbleRadius, 4.0f, 4.0f,
                                [v](const BakeCanvas& c) { PaintPebble(c, v); }));
    }

    assets.Register(Painted(sprites::kTreeTrunk, sprites::kTrunkRadius, 12.0f, 3.0f, PaintTrunk));
    assets.Register(Painted(sprites::kPlayerBody, sprites::kPlayerBodyRadius, 22.0f, 4.0f, PaintPlayerBody));
    assets.Register(Painted(sprites::kPlayerHandLeft, sprites::kHandRadius, 6.0f, 4.0f, PaintHand));
    assets.Register(Painted(sprites::kPlayerHandRight, sprites::kHandRadius, 6.0f, 4.0f, PaintHand));

    // Phase 2
    for (int v = 0; v < 2; ++v) {
        assets.Register(Painted(sprites::Variant(sprites::kLog, v), sprites::kLogRadius, 10.0f, 3.0f,
                                [v](const BakeCanvas& c) { PaintLog(c, v); }));
    }
    for (int tier = 0; tier < kTierCount; ++tier) {
        const Color color = equipment.tiers[static_cast<std::size_t>(tier)].color;
        for (ToolKind kind : {ToolKind::Sword, ToolKind::Axe, ToolKind::Pickaxe}) {
            assets.Register(ToolSprite(kind, tier, color));
        }
    }
    assets.Register(Painted(sprites::kIconWood, sprites::kIconRadius, 4.0f, 4.0f, PaintIconWood));
    assets.Register(Painted(sprites::kIconStone, sprites::kIconRadius, 4.0f, 4.0f, PaintIconStone));
    assets.Register(Painted(sprites::kIconGold, sprites::kIconRadius, 4.0f, 4.0f, PaintIconGold));
    assets.Register(Painted(sprites::kIconShard, sprites::kIconRadius, 4.0f, 4.0f, PaintIconShard));
    assets.Register(Painted(sprites::kIconCore, sprites::kIconRadius, 4.0f, 4.0f, PaintIconCore));

    // Phase 4A - Verdant Forest decoration.
    assets.Register(Painted(sprites::kTreeTrunkBirch, sprites::kTrunkRadius, 12.0f, 3.0f, PaintBirchTrunk));
    for (int v = 0; v < 2; ++v) {
        assets.Register(Painted(sprites::Variant(sprites::kBerryBush, v), sprites::kBushRadius, 8.0f, 3.0f,
                                [v](const BakeCanvas& c) { PaintBerryBush(c, v); }));
        assets.Register(Painted(sprites::Variant(sprites::kLilyPad, v), sprites::kLilyRadius, 6.0f, 4.0f,
                                [v](const BakeCanvas& c) { PaintLilyPad(c, v); }));
        assets.Register(Painted(sprites::Variant(sprites::kFallingLeaf, v), sprites::kFallingLeafRadius, 4.0f, 5.0f,
                                [v](const BakeCanvas& c) { PaintFallingLeaf(c, v); }));
    }
    for (int v = 0; v < 3; ++v) {
        assets.Register(Painted(sprites::Variant(sprites::kReed, v), sprites::kReedRadius, 6.0f, 4.0f,
                                [v](const BakeCanvas& c) { PaintReed(c, v); }));
        assets.Register(Painted(sprites::Variant(sprites::kButterflyWing, v), 10.0f, 8.0f, 5.0f,
                                [v](const BakeCanvas& c) { PaintButterflyWing(c, v); }));
    }
    assets.Register(Painted(sprites::kButterflyBody, 6.0f, 3.0f, 5.0f, PaintButterflyBody));

    // Phase 4A-2: the five outer biomes.
    RegisterBiomeArt(assets);
}

}  // namespace elymon
