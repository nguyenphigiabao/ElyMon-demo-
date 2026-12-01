// Procedural art for pets, training targets, Phase 3 items and skill icons.
// Pets are drawn top-down, facing +X, in the same thick-outline cartoon style as
// the player. Each pet has a body sprite and a tail sprite (pivot at the tail base)
// so the tail can sway independently.

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

#include "core/AssetManager.h"
#include "core/MathUtils.h"
#include "data/PetDatabase.h"
#include "gfx/Palette.h"
#include "gfx/PetArt.h"
#include "gfx/Shapes.h"

namespace elymon {

using namespace elymon::math;
using namespace elymon::gfx;

namespace sprites {
std::string PetBody(const std::string& petId) { return "pets/basic/" + petId + "_body"; }
std::string PetTail(const std::string& petId) { return "pets/basic/" + petId + "_tail"; }
std::string PetPaw(const std::string& petId) { return "pets/basic/" + petId + "_paw"; }
std::string PetWing(const std::string& petId) { return "pets/basic/" + petId + "_wing"; }
std::string SkillIcon(const std::string& skillId) { return "icons/skills/" + skillId; }
}  // namespace sprites

namespace {

constexpr float R = sprites::kPetArtRadius;
constexpr Color kInk = palette::kInk;

std::vector<Vector2> Ellipse(const BakeCanvas& c, float cx, float cy, float rx, float ry, float rot = 0.0f, int n = 64) {
    std::vector<Vector2> pts;
    pts.reserve(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        const float a = kTau * static_cast<float>(i) / static_cast<float>(n);
        const Vector2 local = Rotate({std::cos(a) * rx, std::sin(a) * ry}, rot);
        pts.push_back(c.P(cx + local.x, cy + local.y));
    }
    return pts;
}

std::vector<Vector2> Poly(const BakeCanvas& c, std::initializer_list<Vector2> local) {
    std::vector<Vector2> pts;
    for (const Vector2& p : local) pts.push_back(c.P(p.x, p.y));
    return pts;
}

void Fill(const std::vector<Vector2>& pts, Color color) { FillFan(Centroid(pts), pts, color); }

void FillLined(const BakeCanvas& c, const std::vector<Vector2>& pts, Color color, float outline = 3.5f) {
    const Vector2 cen = Centroid(pts);
    FillFan(cen, Inflate(pts, cen, c.S(outline)), kInk);
    FillFan(cen, pts, color);
}

void Dot(const BakeCanvas& c, float x, float y, float r, Color color) { DrawCircleV(c.P(x, y), c.S(r), color); }

void DotLined(const BakeCanvas& c, float x, float y, float r, Color color, float outline = 3.0f) {
    FillCircleOutlined(c.P(x, y), c.S(r), c.S(outline), color, kInk);
}

void Line(const BakeCanvas& c, Vector2 a, Vector2 b, float w, Color color) {
    DrawLineEx(c.P(a.x, a.y), c.P(b.x, b.y), c.S(w), color);
}

// ---------------------------------------------------------------------------
// Phase 3.5 pet art (docs/ART_DIRECTION.md section 6).
// Every pet: big readable head, large eyes with two highlights, one ink colour,
// soft dome shading (shadow rim + base + sheen) that stays correct when the sprite
// rotates, and a species/element signature visible at gameplay zoom.
// Units below are multiples of the art radius R (30), facing +X, +Y = right side.
// ---------------------------------------------------------------------------
constexpr float kLine = 3.2f;       // main outline, world units at art radius
constexpr float kLineSmall = 2.2f;  // small parts and inner details

Vector2 At(const BakeCanvas& c, float x, float y) { return c.P(x * R, y * R); }

std::vector<Vector2> El(const BakeCanvas& c, float x, float y, float rx, float ry, float rot = 0.0f, int n = 72) {
    return MakeEllipse(At(c, x, y), c.S(rx * R), c.S(ry * R), rot, n);
}

std::vector<Vector2> Shape(const BakeCanvas& c, std::initializer_list<Vector2> local, int smooth = 2) {
    std::vector<Vector2> pts;
    for (const Vector2& p : local) pts.push_back(At(c, p.x, p.y));
    return smooth > 0 ? SmoothClosed(pts, smooth) : pts;
}

void InkOf(const BakeCanvas& c, const std::vector<Vector2>& pts, float line = kLine) {
    FillFan(Centroid(pts), OffsetPolygon(pts, c.S(line)), kInk);
}

void Flat(const std::vector<Vector2>& pts, Color color) { FillFan(Centroid(pts), pts, color); }

// Outlined part with soft dome shading.
void Part(const BakeCanvas& c, const std::vector<Vector2>& pts, Color fill, float line = kLine, float rim = 0.14f) {
    if (line > 0.0f) InkOf(c, pts, line);
    if (rim > 0.0f) {
        Flat(pts, ShadowTone(fill, 0.75f));
        Flat(ScaleAbout(pts, Centroid(pts), 1.0f - rim), fill);
    } else {
        Flat(pts, fill);
    }
}

void Sheen(const BakeCanvas& c, float x, float y, float rx, float ry, Color fill, float amount = 1.0f, float rot = 0.0f) {
    Flat(El(c, x, y, rx, ry, rot, 40), LightTone(fill, amount));
}

void Circle(const BakeCanvas& c, float x, float y, float r, Color color) { DrawCircleV(At(c, x, y), c.S(r * R), color); }

void Stroke(const BakeCanvas& c, Vector2 a, Vector2 b, float w, Color color) {
    DrawLineEx(At(c, a.x, a.y), At(c, b.x, b.y), c.S(w), color);
    DrawCircleV(At(c, a.x, a.y), c.S(w * 0.5f), color);
    DrawCircleV(At(c, b.x, b.y), c.S(w * 0.5f), color);
}

// Big cartoon eye: ink ring, coloured iris, pupil (round or slit) and two highlights.
void BigEye(const BakeCanvas& c, float x, float y, float r, Color iris, bool slit = false) {
    Circle(c, x, y, r + 0.012f, kInk);
    Circle(c, x, y, r * 0.80f, iris);
    Circle(c, x + r * 0.10f, y, r * 0.80f * 0.55f, Mix(iris, WHITE, 0.25f));
    if (slit) {
        Flat(El(c, x + r * 0.08f, y, r * 0.16f, r * 0.62f, 0.0f, 24), kInk);
    } else {
        Circle(c, x + r * 0.08f, y, r * 0.46f, kInk);
    }
    Circle(c, x - r * 0.30f, y - r * 0.32f, r * 0.30f, WHITE);
    Circle(c, x + r * 0.30f, y + r * 0.28f, r * 0.13f, WHITE);
}

// Flame tongue pointing along `angle` (fire pets).
void FlameTongue(const BakeCanvas& c, float x, float y, float angle, float length, float width, bool outline = true) {
    const auto f = MakeLeaf(At(c, x, y), angle, c.S(length * R), c.S(width * R), 14);
    if (outline) InkOf(c, f, kLineSmall);
    Flat(f, Color{255, 104, 38, 255});
    Flat(MakeLeaf(At(c, x, y), angle, c.S(length * R * 0.78f), c.S(width * R * 0.62f), 12), Color{255, 168, 52, 255});
    Flat(MakeLeaf(At(c, x, y), angle, c.S(length * R * 0.48f), c.S(width * R * 0.32f), 10), Color{255, 236, 150, 255});
}

// Fluffy tube made of overlapping discs: tails, coils. `radius(u)` in R units.
template <typename PathFn, typename RadiusFn>
void Tube(const BakeCanvas& c, int samples, PathFn path, RadiusFn radius, Color fill, float line = kLine) {
    for (int pass = 0; pass < 3; ++pass) {
        for (int i = 0; i <= samples; ++i) {
            const float u = static_cast<float>(i) / static_cast<float>(samples);
            const Vector2 p = path(u);
            const float r = radius(u);
            if (pass == 0) Circle(c, p.x, p.y, r + line / R, kInk);
            if (pass == 1) Circle(c, p.x, p.y, r, ShadowTone(fill, 0.7f));
            if (pass == 2) Circle(c, p.x - r * 0.06f, p.y - r * 0.10f, r * 0.80f, fill);
        }
    }
}

// --------------------------------- Red Fox ----------------------------------
// Warm orange, cream mask and cheek tufts, dark ear tips, flame crest, brush tail.
constexpr Color kFoxFur{240, 128, 44, 255};
constexpr Color kFoxCream{255, 238, 212, 255};
constexpr Color kFoxDark{78, 42, 34, 255};

void FoxBody(const BakeCanvas& c) {
    Part(c, El(c, -0.30f, 0.0f, 0.50f, 0.37f), kFoxFur);
    Flat(El(c, -0.40f, 0.0f, 0.28f, 0.13f), Color{214, 94, 36, 255});  // darker saddle
    // Cream ruff between body and head.
    const auto ruff = MakeStar(At(c, 0.02f, 0.0f), 9, c.S(0.31f * R), c.S(0.24f * R), 0.0f, 0.8f, 120);
    InkOf(c, ruff, kLineSmall);
    Flat(ruff, kFoxCream);
    for (float s : {-1.0f, 1.0f}) {
        // Big ears swept back, dark tips, rose inner ear.
        auto ear = Shape(c, {{0.40f, 0.10f * s}, {0.22f, 0.46f * s}, {-0.14f, 0.68f * s}, {0.10f, 0.22f * s}});
        Part(c, ear, kFoxFur, kLine, 0.0f);
        Flat(ScaleAbout(ear, At(c, 0.12f, 0.38f * s), 0.52f), Color{170, 58, 46, 255});
        Flat(ScaleAbout(ear, At(c, -0.14f, 0.68f * s), 0.36f), kFoxDark);
        // Spiky cream cheek tufts peeking out of the head outline.
        const auto tuftA = MakeLeaf(At(c, 0.42f, 0.24f * s), s * (kPi * 0.5f + 0.55f), c.S(0.30f * R), c.S(0.20f * R), 12);
        const auto tuftB = MakeLeaf(At(c, 0.30f, 0.30f * s), s * (kPi * 0.5f + 0.95f), c.S(0.24f * R), c.S(0.16f * R), 12);
        InkOf(c, tuftB, kLineSmall);
        Flat(tuftB, kFoxCream);
        InkOf(c, tuftA, kLineSmall);
        Flat(tuftA, kFoxCream);
    }
    Part(c, El(c, 0.32f, 0.0f, 0.42f, 0.41f), kFoxFur);
    Sheen(c, 0.24f, 0.0f, 0.18f, 0.22f, kFoxFur, 0.7f);
    for (float s : {-1.0f, 1.0f}) Flat(El(c, 0.53f, 0.24f * s, 0.15f, 0.13f), kFoxCream);  // mask
    Flat(El(c, 0.63f, 0.0f, 0.19f, 0.17f), kFoxCream);                                   // muzzle
    Flat(El(c, 0.80f, 0.0f, 0.075f, 0.085f), kInk);                                      // nose
    Circle(c, 0.78f, -0.03f, 0.025f, Color{255, 255, 255, 220});
    BigEye(c, 0.49f, -0.19f, 0.105f, Color{255, 176, 48, 255});
    BigEye(c, 0.49f, 0.19f, 0.105f, Color{255, 176, 48, 255});
    FlameTongue(c, 0.42f, 0.0f, kPi, 0.40f, 0.24f);  // flame crest flowing back over the head
}

void FoxTail(const BakeCanvas& c) {
    auto path = [](float u) { return Vector2{-1.12f * u, 0.07f * std::sin(kPi * u)}; };
    auto radius = [](float u) { return 0.12f + 0.20f * std::sin(kPi * std::pow(u, 0.75f)); };
    Tube(c, 28, path, radius, kFoxFur);
    for (int i = 18; i <= 28; ++i) {  // cream brush tip
        const float u = static_cast<float>(i) / 28.0f;
        const Vector2 p = path(u);
        Circle(c, p.x - 0.02f, p.y - 0.02f, radius(u) * 0.78f, kFoxCream);
    }
    for (float x : {-0.36f, -0.56f}) {  // fur strokes
        Stroke(c, {x, -0.10f}, {x - 0.10f, -0.02f}, 1.6f, Color{206, 92, 34, 255});
        Stroke(c, {x - 0.06f, 0.08f}, {x - 0.15f, 0.02f}, 1.6f, Color{206, 92, 34, 255});
    }
    FlameTongue(c, -1.10f, 0.04f, kPi, 0.36f, 0.22f);
    FlameTongue(c, -1.02f, -0.12f, kPi - 0.55f, 0.24f, 0.14f);
    FlameTongue(c, -1.02f, 0.18f, kPi + 0.55f, 0.24f, 0.14f);
}

// -------------------------------- Snowy Owl ---------------------------------
// Round snow-white ball, golden eyes in a heart facial disc, ice-crystal crest,
// barred back, separate flapping wings.
constexpr Color kOwlWhite{244, 247, 252, 255};
constexpr Color kOwlBar{108, 116, 140, 255};
constexpr Color kIceCrystal{132, 214, 255, 255};

void IceCrystal(const BakeCanvas& c, float x, float y, float angle, float length, float width) {
    const Vector2 d = FromAngle(angle);
    const Vector2 n{-d.y, d.x};
    const Vector2 base{x, y};
    const Vector2 tip{x + d.x * length, y + d.y * length};
    const Vector2 mid{x + d.x * length * 0.35f, y + d.y * length * 0.35f};
    auto pts = Shape(c, {base, {mid.x + n.x * width, mid.y + n.y * width}, tip, {mid.x - n.x * width, mid.y - n.y * width}},
                     0);
    InkOf(c, pts, kLineSmall);
    Flat(pts, kIceCrystal);
    Flat(Shape(c, {base, {mid.x + n.x * width, mid.y + n.y * width}, tip}, 0), Color{214, 246, 255, 255});
}

void OwlBody(const BakeCanvas& c) {
    Part(c, El(c, -0.04f, 0.0f, 0.66f, 0.62f), kOwlWhite, kLine, 0.16f);
    // Barring on the back: little dark chevrons.
    const Vector2 bars[] = {{-0.50f, -0.22f}, {-0.50f, 0.20f}, {-0.36f, 0.0f}, {-0.60f, 0.0f}, {-0.30f, -0.34f}, {-0.30f, 0.34f}};
    for (const Vector2& b : bars) {
        Stroke(c, {b.x + 0.05f, b.y - 0.06f}, {b.x, b.y}, 1.9f, kOwlBar);
        Stroke(c, {b.x, b.y}, {b.x + 0.05f, b.y + 0.06f}, 1.9f, kOwlBar);
    }
    // Icy ear tufts: the owl's element signature and a distinctive silhouette.
    IceCrystal(c, 0.12f, -0.36f, -1.95f, 0.30f, 0.075f);
    IceCrystal(c, 0.12f, 0.36f, 1.95f, 0.30f, 0.075f);
    IceCrystal(c, 0.02f, -0.30f, -2.35f, 0.20f, 0.06f);
    IceCrystal(c, 0.02f, 0.30f, 2.35f, 0.20f, 0.06f);
    // Heart-shaped facial disc (two lobes, one outline).
    const auto lobeA = El(c, 0.30f, -0.17f, 0.25f, 0.27f);
    const auto lobeB = El(c, 0.30f, 0.17f, 0.25f, 0.27f);
    InkOf(c, lobeA, 1.6f);
    InkOf(c, lobeB, 1.6f);
    Flat(lobeA, Color{226, 234, 246, 255});
    Flat(lobeB, Color{226, 234, 246, 255});
    Flat(El(c, 0.32f, -0.17f, 0.21f, 0.23f), WHITE);
    Flat(El(c, 0.32f, 0.17f, 0.21f, 0.23f), WHITE);
    BigEye(c, 0.36f, -0.17f, 0.15f, Color{255, 198, 52, 255});
    BigEye(c, 0.36f, 0.17f, 0.15f, Color{255, 198, 52, 255});
    auto beak = Shape(c, {{0.50f, -0.07f}, {0.68f, 0.0f}, {0.50f, 0.07f}}, 1);
    InkOf(c, beak, 1.6f);
    Flat(beak, Color{96, 88, 104, 255});
}

void OwlTail(const BakeCanvas& c) {
    for (float a : {-0.45f, 0.45f, -0.15f, 0.15f}) {
        const auto f = MakeLeaf(c.P(0.0f, 0.0f), kPi + a, c.S(0.52f * R), c.S(0.24f * R), 12);
        InkOf(c, f, kLineSmall);
        Flat(f, kOwlWhite);
        const Vector2 d = FromAngle(kPi + a);
        Stroke(c, {d.x * 0.30f - d.y * 0.05f, d.y * 0.30f + d.x * 0.05f},
               {d.x * 0.30f + d.y * 0.05f, d.y * 0.30f - d.x * 0.05f}, 1.6f, kOwlBar);
    }
}

void OwlWing(const BakeCanvas& c) {
    // Root at (0,0); the wing sweeps back and out to -Y (left wing; the right one is mirrored).
    const auto wing = MakeLeaf(c.P(0.0f, 0.0f), kPi + 0.14f, c.S(0.74f * R), c.S(0.40f * R), 18);
    for (int i = 0; i < 3; ++i) {  // primary feathers at the trailing edge
        const float a = kPi + 0.04f + 0.12f * static_cast<float>(i);
        const auto f = MakeLeaf(At(c, -0.40f, -0.04f - 0.04f * static_cast<float>(i)), a, c.S(0.46f * R), c.S(0.16f * R), 10);
        InkOf(c, f, kLineSmall);
        Flat(f, Color{214, 224, 240, 255});
        Flat(MakeLeaf(At(c, -0.62f, -0.08f - 0.05f * static_cast<float>(i)), a, c.S(0.24f * R), c.S(0.10f * R), 8),
             Color{176, 192, 218, 255});
    }
    InkOf(c, wing, kLine);
    Flat(wing, kOwlWhite);
    Flat(MakeLeaf(At(c, -0.05f, 0.03f), kPi + 0.14f, c.S(0.56f * R), c.S(0.18f * R), 12), Color{228, 236, 248, 255});
    for (int i = 0; i < 3; ++i) {
        const float x = -0.24f - 0.13f * static_cast<float>(i);
        Stroke(c, {x, -0.02f - 0.02f * static_cast<float>(i)}, {x - 0.06f, -0.09f - 0.02f * static_cast<float>(i)}, 1.6f,
               kOwlBar);
    }
}

// ---------------------------------- Otter -----------------------------------
// Sleek water-blue otter with a pale face, whiskers and a water-drop mark.
constexpr Color kOtterFur{66, 146, 206, 255};
constexpr Color kOtterDeep{40, 98, 162, 255};
constexpr Color kOtterFace{224, 241, 252, 255};

void OtterBody(const BakeCanvas& c) {
    Part(c, El(c, -0.30f, 0.0f, 0.54f, 0.35f), kOtterFur);
    Sheen(c, -0.34f, -0.08f, 0.24f, 0.07f, kOtterFur, 1.1f);  // glossy back
    for (float s : {-1.0f, 1.0f}) {
        Part(c, El(c, 0.17f, 0.33f * s, 0.10f, 0.10f), kOtterDeep, kLineSmall, 0.0f);
        Circle(c, 0.18f, 0.33f * s, 0.05f, Color{232, 168, 184, 255});
    }
    Part(c, El(c, 0.32f, 0.0f, 0.40f, 0.38f), kOtterFur);
    Sheen(c, 0.22f, 0.0f, 0.16f, 0.20f, kOtterFur, 0.6f);
    Flat(El(c, 0.57f, 0.0f, 0.24f, 0.27f), kOtterFace);
    for (float s : {-1.0f, 1.0f}) {
        Flat(El(c, 0.67f, 0.10f * s, 0.11f, 0.10f), WHITE);
        for (int i = 0; i < 3; ++i) {
            const float spread = 0.10f + 0.07f * static_cast<float>(i);
            Stroke(c, {0.68f, 0.12f * s}, {0.88f, (0.12f + spread) * s}, 1.1f, Color{250, 252, 255, 255});
        }
    }
    auto nose = Shape(c, {{0.70f, -0.07f}, {0.80f, 0.0f}, {0.70f, 0.07f}}, 2);
    Flat(OffsetPolygon(nose, c.S(1.2f)), Color{34, 46, 80, 255});
    BigEye(c, 0.45f, -0.19f, 0.10f, Color{36, 62, 110, 255});
    BigEye(c, 0.45f, 0.19f, 0.10f, Color{36, 62, 110, 255});
    // Water drop mark on the forehead.
    auto drop = Shape(c, {{0.30f, 0.0f}, {0.20f, -0.07f}, {0.08f, 0.0f}, {0.20f, 0.07f}}, 2);
    InkOf(c, drop, 1.4f);
    Flat(drop, Color{126, 224, 255, 255});
    Circle(c, 0.22f, -0.025f, 0.025f, WHITE);
}

void OtterTail(const BakeCanvas& c) {
    auto path = [](float u) { return Vector2{-0.90f * u, 0.10f * std::sin(kPi * u)}; };
    auto radius = [](float u) { return 0.21f * std::pow(1.0f - u, 0.8f) + 0.035f; };
    Tube(c, 24, path, radius, kOtterFur);
    for (float u : {0.30f, 0.52f}) {  // ripple bands
        const Vector2 p = path(u);
        const float r = radius(u) * 0.55f;
        Stroke(c, {p.x + 0.02f, p.y - r}, {p.x - 0.02f, p.y + r}, 1.6f, Mix(kOtterFur, WHITE, 0.4f));
    }
    for (int i = 0; i < 4; ++i) {  // water droplets trailing the tip
        const float a = 0.5f + static_cast<float>(i) * 0.9f;
        const float rr = 0.07f + static_cast<float>(i) * 0.03f;
        const Vector2 p{-0.96f + std::cos(a) * rr, std::sin(a) * rr};
        Circle(c, p.x, p.y, 0.05f - 0.008f * static_cast<float>(i) + 1.2f / R, kInk);
        Circle(c, p.x, p.y, 0.05f - 0.008f * static_cast<float>(i), Color{150, 226, 255, 255});
    }
}

// --------------------------------- Pangolin ---------------------------------
// Shingled armour scales with moss sprouts (earth), small pale face and long snout.
constexpr Color kPangoScale{196, 142, 86, 255};
constexpr Color kPangoScaleB{178, 124, 74, 255};
constexpr Color kPangoFace{238, 206, 168, 255};
constexpr Color kMoss{122, 184, 72, 255};

void PangolinBody(const BakeCanvas& c) {
    Part(c, El(c, -0.18f, 0.0f, 0.62f, 0.52f), Color{128, 84, 52, 255}, kLine, 0.0f);
    int index = 0;
    for (float x = -0.70f; x <= 0.15f; x += 0.16f) {
        const float t = (x + 0.18f) / 0.64f;
        const float half = 0.50f * std::sqrt(std::max(0.0f, 1.0f - t * t));
        const int count = std::max(2, static_cast<int>(std::round(half / 0.15f)) + 1);
        for (int k = 0; k < count; ++k) {
            const float y = Lerp(-(half - 0.10f), half - 0.10f, static_cast<float>(k) / static_cast<float>(count - 1));
            const float size = 0.14f + 0.03f * (1.0f - std::fabs(y) / 0.5f);
            auto scale = Shape(c, {{x + size * 0.9f, y}, {x + size * 0.2f, y - size}, {x - size * 0.9f, y - size * 0.55f},
                                   {x - size * 1.1f, y}, {x - size * 0.9f, y + size * 0.55f}, {x + size * 0.2f, y + size}},
                               2);
            const Color fill = (index++ % 2 == 0) ? kPangoScale : kPangoScaleB;
            InkOf(c, scale, 1.5f);
            Flat(scale, ShadowTone(fill, 0.55f));
            Flat(ScaleAbout(scale, At(c, x + size * 0.5f, y), 0.70f), fill);
            Flat(El(c, x + size * 0.25f, y, size * 0.35f, size * 0.42f, 0.0f, 24), LightTone(fill, 0.9f));
        }
    }
    // Moss sprouts growing on the armour (earth element signature).
    const Vector2 moss[] = {{-0.46f, -0.22f}, {-0.30f, 0.26f}, {-0.60f, 0.10f}};
    for (const Vector2& m : moss) {
        for (float a : {-0.7f, 0.1f, 0.9f}) {
            const auto leaf = MakeLeaf(At(c, m.x, m.y), kPi + a, c.S(0.17f * R), c.S(0.09f * R), 8);
            InkOf(c, leaf, 1.3f);
            Flat(leaf, kMoss);
        }
    }
    for (float s : {-1.0f, 1.0f}) Part(c, El(c, 0.30f, 0.24f * s, 0.06f, 0.08f), kPangoFace, kLineSmall, 0.0f);
    Part(c, El(c, 0.66f, 0.0f, 0.22f, 0.13f), kPangoFace);  // long snout
    Part(c, El(c, 0.42f, 0.0f, 0.27f, 0.25f), kPangoFace);
    Sheen(c, 0.36f, 0.0f, 0.11f, 0.13f, kPangoFace, 0.8f);
    Flat(El(c, 0.84f, 0.0f, 0.06f, 0.065f), Color{122, 78, 62, 255});
    for (float s : {-1.0f, 1.0f}) Flat(El(c, 0.38f, 0.19f * s, 0.06f, 0.04f), Color{244, 150, 150, 255});
    BigEye(c, 0.47f, -0.12f, 0.072f, Color{90, 58, 40, 255});
    BigEye(c, 0.47f, 0.12f, 0.072f, Color{90, 58, 40, 255});
}

void PangolinTail(const BakeCanvas& c) {
    auto path = [](float u) { return Vector2{-0.98f * u, 0.06f * std::sin(kPi * u)}; };
    auto radius = [](float u) { return 0.22f * (1.0f - 0.7f * u) + 0.03f; };
    Tube(c, 20, path, radius, Color{128, 84, 52, 255});
    for (int i = 0; i < 5; ++i) {
        const float u = 0.12f + 0.18f * static_cast<float>(i);
        const Vector2 p = path(u);
        const float r = radius(u) * 0.85f;
        auto scale = Shape(c, {{p.x + r, p.y}, {p.x, p.y - r}, {p.x - r * 1.1f, p.y}, {p.x, p.y + r}}, 2);
        InkOf(c, scale, 1.4f);
        Flat(scale, i % 2 == 0 ? kPangoScale : kPangoScaleB);
        Flat(El(c, p.x + r * 0.2f, p.y, r * 0.35f, r * 0.45f, 0.0f, 20), LightTone(kPangoScale, 0.8f));
    }
}

// --------------------------------- Cheetah ----------------------------------
// Lean golden runner: black spots, tear marks, electric spine bolt, ringed tail.
constexpr Color kCheetahGold{244, 192, 86, 255};
constexpr Color kCheetahCream{255, 241, 214, 255};
constexpr Color kCheetahSpot{60, 44, 34, 255};
constexpr Color kSpark{132, 226, 255, 255};

void CheetahBody(const BakeCanvas& c) {
    Part(c, El(c, -0.32f, 0.0f, 0.58f, 0.31f), kCheetahGold);
    const Vector2 spots[] = {{-0.72f, 0.08f}, {-0.62f, -0.16f}, {-0.52f, 0.17f}, {-0.40f, -0.08f}, {-0.30f, 0.20f},
                             {-0.16f, -0.18f}, {-0.08f, 0.10f}, {-0.66f, -0.02f}, {-0.46f, -0.22f}, {-0.20f, 0.02f}};
    for (const Vector2& s : spots) Flat(El(c, s.x, s.y, 0.045f, 0.040f, 0.0f, 16), kCheetahSpot);
    // Electric bolt along the spine (lightning signature).
    const Vector2 bolt[] = {{-0.66f, 0.05f}, {-0.46f, -0.07f}, {-0.40f, 0.04f}, {-0.18f, -0.06f}};
    for (int i = 0; i < 3; ++i) Stroke(c, bolt[i], bolt[i + 1], 5.0f, kInk);
    for (int i = 0; i < 3; ++i) Stroke(c, bolt[i], bolt[i + 1], 2.8f, kSpark);
    for (int i = 0; i < 3; ++i) Stroke(c, bolt[i], bolt[i + 1], 1.0f, WHITE);
    for (float s : {-1.0f, 1.0f}) {
        Part(c, El(c, 0.18f, 0.27f * s, 0.11f, 0.11f), kCheetahGold, kLineSmall, 0.0f);
        Flat(El(c, 0.15f, 0.28f * s, 0.06f, 0.07f), kCheetahSpot);
    }
    Part(c, El(c, 0.33f, 0.0f, 0.35f, 0.33f), kCheetahGold);
    Sheen(c, 0.25f, 0.0f, 0.14f, 0.17f, kCheetahGold, 0.7f);
    for (const Vector2& s : {Vector2{0.18f, -0.08f}, Vector2{0.20f, 0.09f}, Vector2{0.12f, 0.0f}}) {
        Flat(El(c, s.x, s.y, 0.03f, 0.03f, 0.0f, 12), kCheetahSpot);
    }
    Flat(El(c, 0.57f, 0.0f, 0.17f, 0.18f), kCheetahCream);
    auto nose = Shape(c, {{0.66f, -0.06f}, {0.74f, 0.0f}, {0.66f, 0.06f}}, 2);
    Flat(OffsetPolygon(nose, c.S(1.0f)), Color{92, 52, 44, 255});
    for (float s : {-1.0f, 1.0f}) Stroke(c, {0.50f, 0.10f * s}, {0.63f, 0.10f * s}, 2.0f, kCheetahSpot);  // tear marks
    BigEye(c, 0.44f, -0.16f, 0.095f, Color{252, 170, 36, 255});
    BigEye(c, 0.44f, 0.16f, 0.095f, Color{252, 170, 36, 255});
}

void CheetahTail(const BakeCanvas& c) {
    auto path = [](float u) { return Vector2{-1.30f * u, 0.10f * std::sin(kPi * 1.4f * u)}; };
    auto radius = [](float u) { return 0.10f - 0.02f * u; };
    Tube(c, 30, path, radius, kCheetahGold, kLineSmall);
    for (int i = 0; i < 4; ++i) {  // dark rings towards the tip
        const float u = 0.50f + 0.11f * static_cast<float>(i);
        const Vector2 p = path(u);
        Flat(El(c, p.x, p.y, 0.035f, radius(u) * 0.95f, 0.0f, 16), kCheetahSpot);
    }
    const Vector2 tip = path(1.0f);
    Circle(c, tip.x, tip.y, 0.09f + kLineSmall / R, kInk);
    Circle(c, tip.x, tip.y, 0.09f, WHITE);
    Circle(c, tip.x - 0.02f, tip.y - 0.02f, 0.04f, kSpark);
}

// ---------------------------------- Cobra -----------------------------------
// Coiled violet snake: two-level coil, lime bands, patterned hood, slit eyes.
constexpr Color kCobraBody{126, 84, 170, 255};
constexpr Color kCobraHood{88, 56, 126, 255};
constexpr Color kCobraLime{178, 228, 92, 255};

Vector2 CoilPoint(float t) {
    const float a = t * kTau * 1.3f;
    const float rr = 0.58f - 0.38f * t;
    return {-0.24f + std::cos(a) * rr, std::sin(a) * rr};
}

void CoilSection(const BakeCanvas& c, float t0, float t1) {
    const int n = 36;
    auto at = [&](int i) { return t0 + (t1 - t0) * static_cast<float>(i) / static_cast<float>(n); };
    auto width = [](float t) { return 0.21f - 0.07f * t; };
    for (int pass = 0; pass < 3; ++pass) {
        for (int i = 0; i <= n; ++i) {
            const float t = at(i);
            const Vector2 p = CoilPoint(t);
            const float w = width(t);
            if (pass == 0) Circle(c, p.x, p.y, w + kLine / R, kInk);
            if (pass == 1) Circle(c, p.x, p.y, w, ShadowTone(kCobraBody, 0.75f));
            if (pass == 2) Circle(c, p.x, p.y, w * 0.78f, kCobraBody);
        }
    }
    for (int i = 3; i < n; i += 6) {  // lime cross bands
        const float t = at(i);
        const Vector2 p = CoilPoint(t);
        const Vector2 q = CoilPoint(t + 0.01f);
        const Vector2 d = Normalize(Sub(q, p));
        const Vector2 nrm{-d.y, d.x};
        const float w = width(t) * 0.5f;
        Stroke(c, {p.x + nrm.x * w, p.y + nrm.y * w}, {p.x - nrm.x * w, p.y - nrm.y * w}, 1.9f, kCobraLime);
    }
}

void CobraBody(const BakeCanvas& c) {
    CoilSection(c, 0.0f, 0.55f);
    CoilSection(c, 0.55f, 1.0f);
    // Neck rising from the outer coil into the hood.
    Part(c, El(c, 0.30f, 0.0f, 0.16f, 0.15f), kCobraBody, kLine, 0.0f);
    Part(c, El(c, 0.42f, 0.0f, 0.24f, 0.50f), kCobraHood);
    for (float s : {-1.0f, 1.0f}) {  // hood eye-spots
        Part(c, El(c, 0.38f, 0.24f * s, 0.08f, 0.11f), kCobraLime, 1.5f, 0.0f);
        Circle(c, 0.39f, 0.24f * s, 0.04f, kCobraHood);
    }
    Part(c, El(c, 0.63f, 0.0f, 0.22f, 0.18f), kCobraBody);
    Sheen(c, 0.58f, 0.0f, 0.09f, 0.08f, kCobraBody, 0.8f);
    BigEye(c, 0.67f, -0.10f, 0.068f, Color{132, 236, 96, 255}, true);
    BigEye(c, 0.67f, 0.10f, 0.068f, Color{132, 236, 96, 255}, true);
    Stroke(c, {0.86f, 0.0f}, {1.00f, 0.0f}, 1.8f, Color{236, 82, 112, 255});  // forked tongue
    Stroke(c, {1.00f, 0.0f}, {1.08f, -0.05f}, 1.6f, Color{236, 82, 112, 255});
    Stroke(c, {1.00f, 0.0f}, {1.08f, 0.05f}, 1.6f, Color{236, 82, 112, 255});
}

void CobraTail(const BakeCanvas& c) {
    auto path = [](float u) { return Vector2{-0.58f * u, 0.08f * std::sin(kPi * u)}; };
    auto radius = [](float u) { return 0.12f * (1.0f - 0.8f * u) + 0.02f; };
    Tube(c, 16, path, radius, kCobraBody);
    const Vector2 tip = path(0.92f);
    Circle(c, tip.x, tip.y, 0.04f, kCobraLime);
}

// Paw art (radius 10 units): oval pad with toe marks, coloured per pet.
void PawArt(const BakeCanvas& c, Color fill) {
    const auto pad = MakeEllipse(c.P(0.0f, 0.0f), c.S(8.6f), c.S(7.4f), 0.0f, 48);
    FillFan(Centroid(pad), OffsetPolygon(pad, c.S(4.2f)), kInk);
    FillFan(Centroid(pad), pad, ShadowTone(fill, 0.6f));
    FillFan(c.P(-1.0f, 0.0f), MakeEllipse(c.P(-1.0f, -0.6f), c.S(6.6f), c.S(5.6f), 0.0f, 40), fill);
    for (int i = -1; i <= 1; ++i) {
        const Vector2 a = c.P(4.2f, static_cast<float>(i) * 3.4f);
        const Vector2 b = c.P(8.0f, static_cast<float>(i) * 3.8f);
        DrawLineEx(a, b, c.S(1.8f), ShadowTone(fill, 1.4f));
    }
}

struct PetPainter {
    const char* id;
    void (*body)(const BakeCanvas&);
    void (*tail)(const BakeCanvas&);
    float tailLength;
    Color paw;
    PetLook look;
};

PetLook MakeLook(int legs, Vector2 front, Vector2 back, float pawRadius, float stride, float tailBase, Vector2 eye,
                 float eyeRadius, Color lid, float hop) {
    PetLook l;
    l.legs = legs;
    l.frontPaw = front;
    l.backPaw = back;
    l.pawRadius = pawRadius;
    l.stride = stride;
    l.tailBase = tailBase;
    l.eye = eye;
    l.eyeRadius = eyeRadius;
    l.lid = lid;
    l.hop = hop;
    return l;
}

const std::vector<PetPainter>& PetPainters() {
    static const std::vector<PetPainter> painters = [] {
        std::vector<PetPainter> list;
        list.push_back({"red_fox", FoxBody, FoxTail, 1.40f, kFoxDark,
                        MakeLook(4, {0.22f, 0.40f}, {-0.56f, 0.36f}, 0.15f, 0.18f, -0.70f, {0.49f, 0.19f}, 0.105f,
                                 kFoxCream, 0.08f)});
        PetLook owl = MakeLook(0, {0, 0}, {0, 0}, 0.0f, 0.0f, -0.62f, {0.36f, 0.17f}, 0.15f, WHITE, 0.05f);
        owl.wings = true;
        owl.wingRoot = {0.00f, 0.42f};
        owl.tailSway = 0.5f;
        list.push_back({"snowy_owl", OwlBody, OwlTail, 0.60f, kOwlWhite, owl});
        list.push_back({"otter", OtterBody, OtterTail, 1.05f, kOtterDeep,
                        MakeLook(4, {0.18f, 0.38f}, {-0.58f, 0.34f}, 0.14f, 0.15f, -0.78f, {0.45f, 0.19f}, 0.10f,
                                 kOtterFace, 0.06f)});
        list.push_back({"pangolin", PangolinBody, PangolinTail, 1.10f, Color{96, 64, 44, 255},
                        MakeLook(4, {0.16f, 0.50f}, {-0.50f, 0.50f}, 0.14f, 0.12f, -0.74f, {0.47f, 0.12f}, 0.072f,
                                 kPangoFace, 0.04f)});
        list.push_back({"cheetah", CheetahBody, CheetahTail, 1.45f, kCheetahGold,
                        MakeLook(4, {0.18f, 0.34f}, {-0.64f, 0.31f}, 0.12f, 0.24f, -0.86f, {0.44f, 0.16f}, 0.095f,
                                 kCheetahGold, 0.10f)});
        PetLook cobra = MakeLook(0, {0, 0}, {0, 0}, 0.0f, 0.0f, -0.70f, {0.67f, 0.10f}, 0.068f, kCobraBody, 0.0f);
        cobra.slither = true;
        cobra.tailSway = 1.6f;
        list.push_back({"cobra", CobraBody, CobraTail, 0.70f, kCobraBody, cobra});
        return list;
    }();
    return painters;
}

// ---------------------------------------------------------------------------
// Training targets
// ---------------------------------------------------------------------------
void DummyArt(const BakeCanvas& c, bool sparring) {
    const float r = sprites::kUnitArtRadius;
    const Color straw{226, 192, 120, 255};
    const Color strawDark{196, 158, 90, 255};
    const Color rope{140, 96, 56, 255};
    if (sparring) {
        // Padded arms with metal spikes
        for (float s : {-1.0f, 1.0f}) {
            Line(c, {0.0f, 0.0f}, {0.3f * r, s * 1.05f * r}, 0.3f * r + 6.0f, kInk);
            Line(c, {0.0f, 0.0f}, {0.3f * r, s * 1.05f * r}, 0.3f * r, Color{150, 110, 70, 255});
            DotLined(c, 0.3f * r, s * 1.05f * r, 0.2f * r, Color{170, 176, 186, 255}, 2.5f);
        }
    }
    FillLined(c, Ellipse(c, 0.0f, 0.0f, 0.82f * r, 0.82f * r), straw);
    for (int i = 0; i < 8; ++i) {
        const float a = static_cast<float>(i) * kTau / 8.0f;
        Line(c, {std::cos(a) * 0.3f * r, std::sin(a) * 0.3f * r}, {std::cos(a) * 0.76f * r, std::sin(a) * 0.76f * r}, 2.0f,
             strawDark);
    }
    DrawRing(c.P(0.0f, 0.0f), c.S(0.52f * r), c.S(0.62f * r), 0.0f, 360.0f, 48, rope);
    // Target painted on the head
    DotLined(c, 0.0f, 0.0f, 0.36f * r, Color{230, 70, 60, 255}, 3.0f);
    Dot(c, 0.0f, 0.0f, 0.24f * r, WHITE);
    Dot(c, 0.0f, 0.0f, 0.12f * r, Color{230, 70, 60, 255});
}

void MovingTargetArt(const BakeCanvas& c) {
    const float r = sprites::kUnitArtRadius;
    // Little cart with wheels and a target board
    for (float sx : {-0.5f, 0.5f}) {
        for (float sy : {-0.75f, 0.75f}) DotLined(c, sx * r, sy * r, 0.2f * r, Color{80, 70, 60, 255}, 2.5f);
    }
    FillLined(c, Poly(c, {{-0.8f * r, -0.62f * r}, {0.8f * r, -0.62f * r}, {0.8f * r, 0.62f * r}, {-0.8f * r, 0.62f * r}}),
              Color{170, 120, 70, 255});
    for (int i = 0; i < 3; ++i) {
        const float x = -0.5f * r + static_cast<float>(i) * 0.5f * r;
        Line(c, {x, -0.58f * r}, {x, 0.58f * r}, 2.0f, Color{140, 96, 56, 255});
    }
    DotLined(c, 0.0f, 0.0f, 0.5f * r, WHITE, 3.0f);
    Dot(c, 0.0f, 0.0f, 0.38f * r, Color{230, 70, 60, 255});
    Dot(c, 0.0f, 0.0f, 0.25f * r, WHITE);
    Dot(c, 0.0f, 0.0f, 0.12f * r, Color{230, 70, 60, 255});
}

// ---------------------------------------------------------------------------
// Items
// ---------------------------------------------------------------------------
void AppleArt(const BakeCanvas& c) {
    const float r = sprites::kItemArtRadius;
    FillLined(c, Ellipse(c, -0.34f * r, 0.08f * r, 0.58f * r, 0.66f * r), Color{226, 52, 70, 255}, 3.0f);
    FillLined(c, Ellipse(c, 0.34f * r, 0.08f * r, 0.58f * r, 0.66f * r), Color{226, 52, 70, 255}, 3.0f);
    Fill(Ellipse(c, -0.34f * r, 0.1f * r, 0.56f * r, 0.64f * r), Color{226, 52, 70, 255});
    Fill(Ellipse(c, 0.3f * r, 0.18f * r, 0.42f * r, 0.5f * r), Color{196, 34, 80, 255});
    Fill(Ellipse(c, -0.4f * r, -0.18f * r, 0.18f * r, 0.26f * r, 0.4f), Color{255, 140, 150, 255});
    Line(c, {0.0f, -0.48f * r}, {0.08f * r, -0.85f * r}, 3.5f, Color{110, 70, 40, 255});
    const auto leaf = MakeLeaf(c.P(0.06f * r, -0.7f * r), -0.5f, c.S(0.6f * r), c.S(0.3f * r), 10);
    FillFan(Centroid(leaf), Inflate(leaf, Centroid(leaf), c.S(2.0f)), kInk);
    FillFan(Centroid(leaf), leaf, Color{120, 200, 70, 255});
}

void FeederArt(const BakeCanvas& c) {
    // Apple Crossbow, pointing +X: wooden stock, curved bow limbs, string and a loaded apple.
    const float r = sprites::kItemArtRadius;
    const Color wood{170, 112, 62, 255};
    const Color woodDark{128, 80, 44, 255};
    Line(c, {-1.0f * r, 0.0f}, {0.85f * r, 0.0f}, 0.3f * r + 6.0f, kInk);
    Line(c, {-1.0f * r, 0.0f}, {0.85f * r, 0.0f}, 0.3f * r, wood);
    Line(c, {-0.95f * r, -0.05f * r}, {0.8f * r, -0.05f * r}, 2.0f, Color{200, 146, 92, 255});
    // Bow limbs (a curved bar)
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < 16; ++i) {
            const float t0 = static_cast<float>(i) / 16.0f;
            const float t1 = static_cast<float>(i + 1) / 16.0f;
            auto at = [&](float t) {
                const float k = 2.0f * t - 1.0f;
                return Vector2{0.45f * r - 0.35f * r * k * k, k * 1.0f * r};
            };
            const Vector2 a = at(t0);
            const Vector2 b = at(t1);
            Line(c, a, b, pass == 0 ? 0.2f * r + 6.0f : 0.2f * r, pass == 0 ? kInk : woodDark);
        }
    }
    // String
    Line(c, {0.1f * r, -1.0f * r}, {-0.25f * r, 0.0f}, 1.8f, Color{240, 236, 220, 255});
    Line(c, {0.1f * r, 1.0f * r}, {-0.25f * r, 0.0f}, 1.8f, Color{240, 236, 220, 255});
    // Loaded apple
    DotLined(c, 0.72f * r, 0.0f, 0.22f * r, Color{226, 52, 70, 255}, 2.0f);
    Dot(c, 0.68f * r, -0.08f * r, 0.07f * r, Color{255, 160, 160, 255});
    // Grip wrap
    for (int i = 0; i < 3; ++i) {
        const float x = -0.85f * r + static_cast<float>(i) * 0.12f * r;
        Line(c, {x, -0.14f * r}, {x + 0.06f * r, 0.14f * r}, 2.2f, Color{92, 58, 34, 255});
    }
}

void FistArt(const BakeCanvas& c) {
    // A cartoon fist for the Bare Hands slot.
    const float r = sprites::kItemArtRadius;
    const Color skin = palette::kSkin;
    FillLined(c, Ellipse(c, 0.0f, 0.12f * r, 0.62f * r, 0.6f * r), skin);
    for (int i = 0; i < 4; ++i) {
        const float x = -0.42f * r + static_cast<float>(i) * 0.28f * r;
        DotLined(c, x, -0.36f * r, 0.17f * r, skin, 2.5f);
    }
    FillLined(c, Ellipse(c, -0.5f * r, 0.18f * r, 0.18f * r, 0.32f * r, -0.5f), skin, 2.5f);
    Dot(c, -0.2f * r, 0.0f, 0.12f * r, palette::kSkinLight);
}

// ---------------------------------------------------------------------------
// Skill icons: element-coloured badge + a glyph that shows what the skill does.
// ---------------------------------------------------------------------------
Color ElementBase(Element e) {
    switch (e) {
        case Element::Fire: return Color{224, 92, 40, 255};
        case Element::Ice: return Color{88, 170, 224, 255};
        case Element::Water: return Color{48, 112, 214, 255};
        case Element::Earth: return Color{150, 104, 60, 255};
        case Element::Lightning: return Color{220, 168, 30, 255};
        case Element::Poison: return Color{122, 70, 176, 255};
        default: return Color{110, 110, 120, 255};
    }
}

void SkillIconArt(const BakeCanvas& c, const SkillData& s) {
    const float r = sprites::kIconArtRadius;
    const Color base = ElementBase(s.element);
    const Color light = Mix(base, WHITE, 0.45f);
    const Color glyph{255, 250, 236, 255};
    // Badge
    const Rectangle rect{c.P(-r, -r).x, c.P(-r, -r).y, c.S(2.0f * r), c.S(2.0f * r)};
    DrawRectangleRounded(rect, 0.32f, 12, kInk);
    const Rectangle inner{rect.x + c.S(3.0f), rect.y + c.S(3.0f), rect.width - c.S(6.0f), rect.height - c.S(6.0f)};
    DrawRectangleRounded(inner, 0.3f, 12, base);
    DrawRectangleRounded({inner.x, inner.y, inner.width, inner.height * 0.5f}, 0.3f, 12, Mix(base, WHITE, 0.15f));

    auto glyphLine = [&](Vector2 a, Vector2 b, float w) { Line(c, a, b, w, glyph); };
    switch (s.behavior) {
        case SkillBehavior::Projectile:
            Line(c, {-0.6f * r, 0.45f * r}, {0.05f * r, -0.1f * r}, 5.0f, light);
            DotLined(c, 0.25f * r, -0.25f * r, 0.32f * r, glyph, 2.5f);
            Dot(c, 0.25f * r, -0.25f * r, 0.16f * r, light);
            break;
        case SkillBehavior::Cone: {
            const Vector2 o{-0.6f * r, 0.0f};
            for (int i = -2; i <= 2; ++i) {
                const Vector2 d = FromAngle(static_cast<float>(i) * 0.22f);
                glyphLine(o, {o.x + d.x * 1.2f * r, d.y * 1.2f * r}, 3.5f);
            }
            break;
        }
        case SkillBehavior::Dash:
            for (int i = 0; i < 3; ++i) {
                const float y = (static_cast<float>(i) - 1.0f) * 0.35f * r;
                glyphLine({-0.65f * r, y}, {0.1f * r, y}, 3.5f);
            }
            FillLined(c, Poly(c, {{0.1f * r, -0.5f * r}, {0.7f * r, 0.0f}, {0.1f * r, 0.5f * r}}), glyph, 1.5f);
            break;
        case SkillBehavior::GroundZone:
            DrawRing(c.P(0.0f, 0.15f * r), c.S(0.48f * r), c.S(0.62f * r), 0.0f, 360.0f, 40, glyph);
            Dot(c, 0.0f, 0.15f * r, 0.36f * r, light);
            glyphLine({0.0f, -0.65f * r}, {0.0f, -0.1f * r}, 3.0f);
            break;
        case SkillBehavior::SelfPulse:
            DrawRing(c.P(0.0f, 0.0f), c.S(0.62f * r), c.S(0.74f * r), 0.0f, 360.0f, 40, glyph);
            DrawRing(c.P(0.0f, 0.0f), c.S(0.32f * r), c.S(0.44f * r), 0.0f, 360.0f, 40, light);
            Dot(c, 0.0f, 0.0f, 0.16f * r, glyph);
            break;
        case SkillBehavior::HealAllies:
            glyphLine({0.0f, -0.6f * r}, {0.0f, 0.6f * r}, 0.36f * r);
            glyphLine({-0.6f * r, 0.0f}, {0.6f * r, 0.0f}, 0.36f * r);
            break;
        case SkillBehavior::ShieldAllies:
        case SkillBehavior::SelfBuff:
            if (s.Has("attackSpeedPct")) {
                for (float x : {-0.35f, 0.25f}) {
                    FillLined(c, Poly(c, {{x * r - 0.3f * r, 0.1f * r}, {x * r, -0.5f * r}, {x * r + 0.3f * r, 0.1f * r}}),
                              glyph, 1.5f);
                    glyphLine({x * r, 0.0f}, {x * r, 0.55f * r}, 0.16f * r);
                }
            } else {
                FillLined(c, Poly(c, {{-0.55f * r, -0.55f * r}, {0.55f * r, -0.55f * r}, {0.5f * r, 0.15f * r},
                                      {0.0f, 0.68f * r}, {-0.5f * r, 0.15f * r}}),
                          glyph, 1.5f);
                Fill(Poly(c, {{-0.3f * r, -0.36f * r}, {0.3f * r, -0.36f * r}, {0.28f * r, 0.08f * r}, {0.0f, 0.4f * r},
                              {-0.28f * r, 0.08f * r}}),
                     light);
            }
            break;
        case SkillBehavior::ChainLightning:
            glyphLine({-0.6f * r, -0.5f * r}, {-0.05f * r, 0.05f * r}, 4.0f);
            glyphLine({-0.05f * r, 0.05f * r}, {0.2f * r, -0.25f * r}, 4.0f);
            glyphLine({0.2f * r, -0.25f * r}, {0.65f * r, 0.55f * r}, 4.0f);
            Dot(c, -0.6f * r, -0.5f * r, 0.12f * r, light);
            Dot(c, 0.65f * r, 0.55f * r, 0.12f * r, light);
            break;
        case SkillBehavior::TargetDebuff:
            DotLined(c, 0.0f, -0.12f * r, 0.46f * r, glyph, 2.0f);
            Dot(c, -0.17f * r, -0.15f * r, 0.12f * r, base);
            Dot(c, 0.17f * r, -0.15f * r, 0.12f * r, base);
            glyphLine({-0.2f * r, 0.45f * r}, {0.2f * r, 0.45f * r}, 0.2f * r);
            break;
        case SkillBehavior::BasicMelee:
            for (int i = -1; i <= 1; ++i) {
                const float x = static_cast<float>(i) * 0.26f * r;
                glyphLine({x - 0.25f * r, -0.55f * r}, {x + 0.25f * r, 0.55f * r}, 4.0f);
            }
            break;
        case SkillBehavior::BasicRanged:
            DotLined(c, 0.15f * r, 0.0f, 0.24f * r, glyph, 2.0f);
            glyphLine({-0.65f * r, 0.0f}, {-0.15f * r, 0.0f}, 3.5f);
            glyphLine({-0.55f * r, -0.25f * r}, {-0.2f * r, -0.1f * r}, 2.5f);
            glyphLine({-0.55f * r, 0.25f * r}, {-0.2f * r, 0.1f * r}, 2.5f);
            break;
        case SkillBehavior::Passive:
        default: {
            const auto star = MakeStar(c.P(0.0f, 0.0f), 5, c.S(0.62f * r), c.S(0.28f * r), -kPi * 0.5f, 1.0f, 80);
            FillFan(c.P(0.0f, 0.0f), Inflate(star, c.P(0.0f, 0.0f), c.S(1.5f)), kInk);
            FillFan(c.P(0.0f, 0.0f), star, glyph);
            break;
        }
    }
}

SpriteDefinition Painted(const std::string& id, float baseRadius, float width, float height, float ss, Vector2 pivot,
                         std::function<void(const BakeCanvas&)> painter) {
    SpriteDefinition d;
    d.id = id;
    d.baseRadius = baseRadius;
    d.worldWidth = width;
    d.worldHeight = height;
    d.supersample = ss;
    d.pivot = pivot;
    d.painter = std::move(painter);
    return d;
}

}  // namespace

const PetLook& PetLookFor(const std::string& petId) {
    static const PetLook fallback{};
    for (const PetPainter& p : PetPainters()) {
        if (petId == p.id) return p.look;
    }
    return fallback;
}

void RegisterPetArt(AssetManager& assets, const PetDatabase& pets) {
    const float bodySize = R * 2.6f;
    for (const PetPainter& p : PetPainters()) {
        assets.Register(Painted(sprites::PetBody(p.id), R, bodySize, bodySize, 4.0f, {0.5f, 0.5f}, p.body));
        const float w = (p.tailLength + 0.25f) * R;
        const float h = R * 1.7f;
        // Tail art starts at x = 0 and points to -X; the pivot is that base point.
        const float pivotX = (w - 0.12f * R) / w;
        auto tail = p.tail;
        assets.Register(Painted(sprites::PetTail(p.id), R, w, h, 4.0f, {pivotX, 0.5f}, [tail, w](const BakeCanvas& c) {
            BakeCanvas shifted = c;
            shifted.center.x += c.S(w * 0.5f - 0.12f * R);
            tail(shifted);
        }));
        const Color paw = p.paw;
        assets.Register(Painted(sprites::PetPaw(p.id), 10.0f, 26.0f, 26.0f, 4.0f, {0.5f, 0.5f},
                                [paw](const BakeCanvas& c) { PawArt(c, paw); }));
        if (p.look.wings) {
            // Wing root sits 0.12R from the right edge and 0.14R from the bottom edge.
            const float ww = R * 1.15f;
            const float wh = R * 0.95f;
            assets.Register(Painted(sprites::PetWing(p.id), R, ww, wh, 4.0f,
                                    {(ww - 0.12f * R) / ww, (wh - 0.14f * R) / wh}, [ww, wh](const BakeCanvas& c) {
                                        BakeCanvas shifted = c;
                                        shifted.center.x += c.S(ww * 0.5f - 0.12f * R);
                                        shifted.center.y += c.S(wh * 0.5f - 0.14f * R);
                                        OwlWing(shifted);
                                    }));
        }
    }

    const float u = sprites::kUnitArtRadius;
    assets.Register(Painted(sprites::kDummy, u, u * 2.6f, u * 2.6f, 3.0f, {0.5f, 0.5f},
                            [](const BakeCanvas& c) { DummyArt(c, false); }));
    assets.Register(Painted(sprites::kSparringDummy, u, u * 2.9f, u * 2.9f, 3.0f, {0.5f, 0.5f},
                            [](const BakeCanvas& c) { DummyArt(c, true); }));
    assets.Register(Painted(sprites::kMovingTarget, u, u * 2.4f, u * 2.4f, 3.0f, {0.5f, 0.5f}, MovingTargetArt));

    const float it = sprites::kItemArtRadius;
    assets.Register(Painted(sprites::kApple, it, it * 2.6f, it * 2.6f, 4.0f, {0.5f, 0.5f}, AppleArt));
    // Feeder pivot on the grip (left end of the stock).
    assets.Register(Painted(sprites::kFeeder, it, it * 2.4f, it * 2.6f, 4.0f, {(0.2f * it) / (it * 2.4f), 0.5f}, FeederArt));
    assets.Register(Painted(sprites::kFist, it, it * 2.4f, it * 2.4f, 4.0f, {0.5f, 0.5f}, FistArt));

    // One icon per skill used by any pet (basic attack, passive, Q, E, F, R).
    for (const PetData& pet : pets.Pets()) {
        std::vector<std::string> ids{pet.basicAttack, pet.passive};
        for (const std::string& s : pet.skills) ids.push_back(s);
        for (const std::string& id : ids) {
            const SkillData* skill = pets.Skill(id);
            if (skill == nullptr || assets.Has(sprites::SkillIcon(id))) continue;
            const SkillData copy = *skill;
            const float ir = sprites::kIconArtRadius;
            assets.Register(Painted(sprites::SkillIcon(id), ir, ir * 2.2f, ir * 2.2f, 3.0f, {0.5f, 0.5f},
                                    [copy](const BakeCanvas& c) { SkillIconArt(c, copy); }));
        }
    }
}

}  // namespace elymon
