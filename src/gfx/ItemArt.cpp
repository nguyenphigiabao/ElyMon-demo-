// Phase 4C-1 item art: inventory icons for the new items (Bow, Arrow, Meat and animal materials) and
// the loot bag that lies on the ground when the inventory is full. Same language as the resource icons:
// flat cel tones, a lit side, one ink outline (#2B1D1A). Baked once at startup like every sprite.
#include "gfx/ItemArt.h"

#include <cmath>
#include <vector>

#include "core/MathUtils.h"
#include "gfx/ProceduralArt.h"
#include "gfx/Shapes.h"

namespace elymon {

using namespace elymon::math;
using namespace elymon::gfx;

namespace {
constexpr Color kInk{43, 29, 26, 255};
constexpr float R = sprites::kIconRadius;

SpriteDefinition Icon(const std::string& id, std::function<void(const BakeCanvas&)> painter, float radius = R) {
    SpriteDefinition def;
    def.id = id;
    def.baseRadius = radius;
    def.worldWidth = (radius + 4.0f) * 2.0f;
    def.worldHeight = def.worldWidth;
    def.supersample = 4.0f;
    def.painter = std::move(painter);
    return def;
}

// Thick polyline with round joints, drawn twice (ink, then colour).
void Stroke(const BakeCanvas& c, const std::vector<Vector2>& pts, float width, Color color) {
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) DrawLineEx(c.P(pts[i].x, pts[i].y), c.P(pts[i + 1].x, pts[i + 1].y), c.S(width), color);
    for (const Vector2& p : pts) DrawCircleV(c.P(p.x, p.y), c.S(width * 0.5f), color);
}

void Inked(const BakeCanvas& c, const std::vector<Vector2>& pts, float width, Color color, float ink = 2.2f) {
    Stroke(c, pts, width + ink * 2.0f, kInk);
    Stroke(c, pts, width, color);
}

std::vector<Vector2> Curve(Vector2 a, Vector2 ctrl, Vector2 b, int n = 18) {
    std::vector<Vector2> out;
    for (int i = 0; i <= n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(n);
        const float u = 1.0f - t;
        out.push_back({u * u * a.x + 2.0f * u * t * ctrl.x + t * t * b.x, u * u * a.y + 2.0f * u * t * ctrl.y + t * t * b.y});
    }
    return out;
}

void Poly(const BakeCanvas& c, std::vector<Vector2> pts, Color fill, float ink = 2.0f) {
    for (Vector2& p : pts) p = c.P(p.x, p.y);
    const Vector2 center = Centroid(pts);
    if (ink > 0.0f) FillFan(center, OffsetPolygon(pts, c.S(ink)), kInk);
    FillFan(center, pts, fill);
}

void Bow(const BakeCanvas& c) {
    const Vector2 a{-R * 0.62f, R * 0.78f}, b{R * 0.62f, -R * 0.78f}, ctrl{R * 0.78f, R * 0.7f};
    DrawLineEx(c.P(a.x, a.y), c.P(b.x, b.y), c.S(1.3f), Color{236, 228, 210, 255});  // string
    const std::vector<Vector2> limb = Curve(a, ctrl, b);
    Inked(c, limb, 4.2f, Color{150, 98, 54, 255});
    Stroke(c, Curve({a.x + 1.0f, a.y - 1.4f}, {ctrl.x - 1.4f, ctrl.y - 1.4f}, {b.x - 1.4f, b.y + 1.0f}), 1.4f, Color{206, 152, 96, 255});
    // grip wrap
    const Vector2 mid = limb[limb.size() / 2];
    FillCircleOutlined(c.P(mid.x, mid.y), c.S(3.6f), c.S(1.6f), Color{120, 60, 46, 255}, kInk);
}

void Arrow(const BakeCanvas& c) {
    const Vector2 tail{-R * 0.72f, R * 0.72f}, tip{R * 0.64f, -R * 0.64f};
    Inked(c, {tail, tip}, 2.2f, Color{196, 150, 98, 255}, 1.6f);
    const Vector2 d = Normalize(Sub(tip, tail));
    const Vector2 n{-d.y, d.x};
    const Vector2 h0 = Add(tip, Scale(d, R * 0.28f));
    Poly(c, {h0, Add(tip, Scale(n, R * 0.2f)), Add(tip, Scale(d, -R * 0.06f)), Add(tip, Scale(n, -R * 0.2f))}, Color{176, 182, 192, 255}, 1.6f);
    for (float s : {1.0f, -1.0f}) {
        const Vector2 f0 = Add(tail, Scale(d, R * 0.12f));
        Poly(c, {f0, Add(f0, Scale(d, R * 0.42f)), Add(Add(f0, Scale(d, R * 0.22f)), Scale(n, s * R * 0.26f)),
                 Add(f0, Scale(n, s * R * 0.24f))},
             Color{214, 72, 64, 255}, 1.4f);
    }
}

void Meat(const BakeCanvas& c) {
    // A drumstick: bone end lower-left, meat upper-right.
    Inked(c, {{-R * 0.62f, R * 0.62f}, {-R * 0.12f, R * 0.12f}}, 3.4f, Color{240, 230, 210, 255}, 1.8f);
    for (Vector2 k : {Vector2{-R * 0.78f, R * 0.5f}, Vector2{-R * 0.5f, R * 0.78f}}) {
        FillCircleOutlined(c.P(k.x, k.y), c.S(3.2f), c.S(1.8f), Color{240, 230, 210, 255}, kInk);
    }
    const auto body = MakeEllipse(c.P(R * 0.18f, -R * 0.18f), c.S(R * 0.62f), c.S(R * 0.48f), -0.78f, 40);
    FillFan(c.P(R * 0.18f, -R * 0.18f), OffsetPolygon(body, c.S(2.0f)), kInk);
    FillFan(c.P(R * 0.18f, -R * 0.18f), body, Color{178, 82, 56, 255});
    const auto top = MakeEllipse(c.P(R * 0.08f, -R * 0.3f), c.S(R * 0.4f), c.S(R * 0.26f), -0.78f, 32);
    FillFan(c.P(R * 0.08f, -R * 0.3f), top, Color{214, 120, 80, 255});
    DrawCircleV(c.P(-R * 0.02f, -R * 0.42f), c.S(R * 0.1f), Color{246, 190, 150, 255});
}

void Hide(const BakeCanvas& c) {
    const auto pelt = SmoothClosed(std::vector<Vector2>{c.P(-R * 0.8f, -R * 0.5f), c.P(-R * 0.35f, -R * 0.82f), c.P(0.0f, -R * 0.6f),
                                                        c.P(R * 0.4f, -R * 0.85f), c.P(R * 0.82f, -R * 0.45f), c.P(R * 0.62f, 0.0f),
                                                        c.P(R * 0.85f, R * 0.5f), c.P(R * 0.35f, R * 0.82f), c.P(0.0f, R * 0.62f),
                                                        c.P(-R * 0.42f, R * 0.85f), c.P(-R * 0.82f, R * 0.45f), c.P(-R * 0.6f, 0.0f)},
                                   2);
    FillFan(c.P(0.0f, 0.0f), OffsetPolygon(pelt, c.S(2.0f)), kInk);
    FillFan(c.P(0.0f, 0.0f), pelt, Color{176, 128, 80, 255});
    FillFan(c.P(-R * 0.1f, -R * 0.12f), MakeEllipse(c.P(-R * 0.1f, -R * 0.12f), c.S(R * 0.42f), c.S(R * 0.3f), 0.3f, 28),
            Color{206, 160, 108, 255});
    for (Vector2 s : {Vector2{R * 0.3f, R * 0.2f}, Vector2{-R * 0.3f, R * 0.3f}, Vector2{R * 0.32f, -R * 0.36f}}) {
        DrawCircleV(c.P(s.x, s.y), c.S(R * 0.1f), Color{138, 96, 58, 255});
    }
}

void Fang(const BakeCanvas& c) {
    Poly(c, {{-R * 0.42f, -R * 0.72f}, {R * 0.42f, -R * 0.72f}, {R * 0.3f, -R * 0.1f}, {R * 0.08f, R * 0.5f}, {-R * 0.06f, R * 0.86f},
             {-R * 0.16f, R * 0.4f}, {-R * 0.36f, -R * 0.2f}},
         Color{240, 234, 218, 255});
    Poly(c, {{-R * 0.28f, -R * 0.62f}, {-R * 0.02f, -R * 0.62f}, {-R * 0.12f, R * 0.3f}}, Color{255, 252, 244, 255}, 0.0f);
    Poly(c, {{-R * 0.42f, -R * 0.72f}, {R * 0.42f, -R * 0.72f}, {R * 0.4f, -R * 0.52f}, {-R * 0.4f, -R * 0.52f}}, Color{190, 150, 140, 255}, 0.0f);
}

void Feather(const BakeCanvas& c) {
    const auto leaf = MakeLeaf(c.P(-R * 0.62f, R * 0.66f), -0.82f, c.S(R * 1.85f), c.S(R * 0.62f), 16);
    FillFan(Centroid(leaf), OffsetPolygon(leaf, c.S(1.8f)), kInk);
    FillFan(Centroid(leaf), leaf, Color{236, 232, 224, 255});
    const auto inner = MakeLeaf(c.P(-R * 0.4f, R * 0.44f), -0.82f, c.S(R * 1.2f), c.S(R * 0.28f), 12);
    FillFan(Centroid(inner), inner, Color{204, 198, 190, 255});
    DrawLineEx(c.P(-R * 0.8f, R * 0.84f), c.P(R * 0.56f, -R * 0.56f), c.S(1.4f), Color{150, 140, 130, 255});
}

void Silk(const BakeCanvas& c) {
    FillCircleOutlined(c.P(0.0f, 0.0f), c.S(R * 0.72f), c.S(2.0f), Color{238, 238, 232, 255}, kInk);
    for (int k = 0; k < 4; ++k) {
        const float r = R * (0.62f - 0.13f * static_cast<float>(k));
        DrawRing(c.P(R * 0.04f * static_cast<float>(k), -R * 0.03f * static_cast<float>(k)), c.S(r - 0.9f), c.S(r), 200.0f, 470.0f, 24,
                 Color{196, 198, 204, 255});
    }
    Stroke(c, Curve({R * 0.5f, R * 0.5f}, {R * 0.95f, R * 0.5f}, {R * 0.82f, R * 0.95f}), 1.4f, Color{238, 238, 232, 255});
}

void Chitin(const BakeCanvas& c) {
    Poly(c, {{-R * 0.75f, -R * 0.2f}, {-R * 0.4f, -R * 0.72f}, {R * 0.4f, -R * 0.72f}, {R * 0.78f, -R * 0.12f}, {R * 0.52f, R * 0.68f},
             {-R * 0.5f, R * 0.68f}},
         Color{172, 110, 40, 255});
    Poly(c, {{-R * 0.52f, -R * 0.24f}, {-R * 0.3f, -R * 0.56f}, {R * 0.3f, -R * 0.56f}, {R * 0.52f, -R * 0.18f}}, Color{214, 152, 72, 255}, 0.0f);
    for (float y : {R * 0.1f, R * 0.38f}) DrawLineEx(c.P(-R * 0.6f, y), c.P(R * 0.62f, y), c.S(1.4f), Color{110, 66, 22, 255});
}

void Shell(const BakeCanvas& c) {
    std::vector<Vector2> fan{c.P(0.0f, R * 0.7f)};
    for (int i = 0; i <= 12; ++i) {
        const float a = kPi * (1.08f + 0.84f * static_cast<float>(i) / 12.0f);
        const float bump = (i % 2 == 0) ? 1.0f : 0.93f;
        fan.push_back(c.P(std::cos(a) * R * 0.86f * bump, R * 0.1f + std::sin(a) * R * 0.86f * bump));
    }
    const Vector2 center = c.P(0.0f, 0.0f);
    FillFan(center, OffsetPolygon(fan, c.S(2.0f)), kInk);
    FillFan(center, fan, Color{246, 196, 184, 255});
    for (int i = 1; i < 6; ++i) {
        const float a = kPi * (1.08f + 0.84f * static_cast<float>(i) / 6.0f);
        DrawLineEx(c.P(0.0f, R * 0.62f), c.P(std::cos(a) * R * 0.78f, R * 0.1f + std::sin(a) * R * 0.78f), c.S(1.2f), Color{214, 142, 130, 255});
    }
    FillCircleOutlined(c.P(0.0f, R * 0.66f), c.S(R * 0.18f), c.S(1.6f), Color{232, 170, 156, 255}, kInk);
}

void Ember(const BakeCanvas& c) {
    const auto rock = MakeBlob(c.P(0.0f, 0.0f), c.S(R * 0.78f), 0.12f, 1.1f, 2.6f, 40);
    FillFan(c.P(0.0f, 0.0f), OffsetPolygon(rock, c.S(2.0f)), kInk);
    FillFan(c.P(0.0f, 0.0f), rock, Color{70, 52, 50, 255});
    DrawCircleV(c.P(0.0f, 0.0f), c.S(R * 0.4f), Color{232, 96, 40, 255});
    DrawCircleV(c.P(R * 0.02f, -R * 0.04f), c.S(R * 0.24f), Color{255, 176, 80, 255});
    DrawCircleV(c.P(-R * 0.04f, -R * 0.08f), c.S(R * 0.1f), Color{255, 236, 170, 255});
    for (Vector2 k : {Vector2{-R * 0.6f, -R * 0.2f}, Vector2{R * 0.5f, R * 0.4f}, Vector2{R * 0.3f, -R * 0.55f}}) {
        DrawLineEx(c.P(k.x * 0.5f, k.y * 0.5f), c.P(k.x, k.y), c.S(1.6f), Color{232, 110, 50, 255});
    }
}

// Loot bag on the ground (world sprite, radius 22): tied burlap sack with a rope.
void Bag(const BakeCanvas& c) {
    const float r = 20.0f;
    const auto body = MakeBlob(c.P(0.0f, r * 0.18f), c.S(r * 0.82f), 0.06f, 0.7f, 1.9f, 48);
    FillFan(c.P(0.0f, r * 0.18f), OffsetPolygon(body, c.S(2.4f)), kInk);
    FillFan(c.P(0.0f, r * 0.18f), body, Color{184, 146, 96, 255});
    FillFan(c.P(-r * 0.2f, r * 0.02f), MakeEllipse(c.P(-r * 0.2f, r * 0.02f), c.S(r * 0.42f), c.S(r * 0.3f), 0.2f, 24),
            Color{212, 178, 124, 255});
    Poly(c, {{-r * 0.34f, -r * 0.48f}, {-r * 0.16f, -r * 0.92f}, {r * 0.16f, -r * 0.92f}, {r * 0.34f, -r * 0.48f}}, Color{196, 158, 104, 255}, 2.0f);
    Inked(c, {{-r * 0.36f, -r * 0.5f}, {r * 0.36f, -r * 0.5f}}, 2.0f, Color{150, 70, 50, 255}, 1.6f);
    for (Vector2 p : {Vector2{r * 0.2f, r * 0.5f}, Vector2{-r * 0.36f, r * 0.42f}}) {
        DrawLineEx(c.P(p.x - 3.0f, p.y), c.P(p.x + 3.0f, p.y), c.S(1.2f), Color{150, 112, 70, 255});
    }
}
}  // namespace

std::string ItemSpriteId(ItemId id) { return "items/" + GetItemInfo(id).key; }

void RegisterItemArt(AssetManager& assets) {
    assets.Register(Icon(ItemSpriteId(ItemId::Bow), Bow));
    assets.Register(Icon(ItemSpriteId(ItemId::Arrow), Arrow));
    assets.Register(Icon(ItemSpriteId(ItemId::Meat), Meat));
    assets.Register(Icon(ItemSpriteId(ItemId::Hide), Hide));
    assets.Register(Icon(ItemSpriteId(ItemId::Fang), Fang));
    assets.Register(Icon(ItemSpriteId(ItemId::Feather), Feather));
    assets.Register(Icon(ItemSpriteId(ItemId::Silk), Silk));
    assets.Register(Icon(ItemSpriteId(ItemId::Chitin), Chitin));
    assets.Register(Icon(ItemSpriteId(ItemId::Shell), Shell));
    assets.Register(Icon(ItemSpriteId(ItemId::Ember), Ember));
    assets.Register(Icon(sprites::kLootBag, Bag, 22.0f));
}

}  // namespace elymon
