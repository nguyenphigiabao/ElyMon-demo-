#include "render/Minimap.h"

#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "ui/UI.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

namespace {

Color Lerp3(Color a, Color b, float t) { return gfx::Mix(a, b, Clamp(t, 0.0f, 1.0f)); }

}  // namespace

Minimap::~Minimap() { Unload(); }

void Minimap::Unload() {
    if (texture_.id != 0 && IsWindowReady()) UnloadTexture(texture_);
    if (fog_.id != 0 && IsWindowReady()) UnloadTexture(fog_);
    texture_ = {};
    fog_ = {};
    fogRevision_ = -1;
}

std::vector<Minimap::TreeDot> Minimap::TreesOf(const std::vector<WorldProp>& props) {
    std::vector<TreeDot> out;
    for (const WorldProp& p : props) {
        const bool canopy = p.kind == PropKind::Tree ||
                            (p.kind == PropKind::Scenery && Scenery(p.style).layer == SceneryLayer::Canopy);
        if (canopy && p.shift != PropShift::Withering) out.push_back({p.position, p.radius});
    }
    return out;
}

Minimap::Picture Minimap::Bake(const Terrain& t, Rectangle bounds, const TerrainConfig& c, const BiomeAssignment& assignment,
                               const std::vector<TreeDot>& trees) {
    Picture pic;
    if (!t.Valid()) return pic;
    const float upp = 16.0f;
    pic.width = static_cast<int>(bounds.width / upp);
    pic.height = static_cast<int>(bounds.height / upp);
    pic.pixels.assign(static_cast<std::size_t>(pic.width * pic.height), c.frontier);
    // Per-biome map colours, blended by the biome weights of this layout.
    struct Tones {
        Color land, dense, path, liquid, deep, border;
    };
    const Tones tones[6] = {
        {c.meadow, c.groveFloor, c.dirt, c.waterMid, c.waterDeep, c.frontier},                                    // Verdant
        {{226, 236, 246, 255}, {150, 178, 176, 255}, {176, 190, 208, 255}, {190, 226, 240, 255}, {150, 204, 230, 255}, {120, 130, 150, 255}},  // Tundra
        {{48, 48, 66, 255}, {34, 40, 50, 255}, {92, 74, 72, 255}, {66, 92, 80, 255}, {40, 58, 56, 255}, {30, 26, 42, 255}},             // Shadow
        {{228, 192, 128, 255}, {204, 154, 100, 255}, {204, 164, 104, 255}, c.waterMid, c.waterDeep, {170, 116, 70, 255}},                 // Dunes
        {{238, 224, 182, 255}, {170, 186, 112, 255}, {214, 190, 140, 255}, {70, 196, 210, 255}, {28, 100, 170, 255}, {120, 134, 148, 255}},// Coast
        {{60, 52, 54, 255}, {40, 34, 36, 255}, {110, 100, 98, 255}, {255, 130, 40, 255}, {230, 90, 30, 255}, {50, 40, 42, 255}},          // Inferno
    };
    for (int y = 0; y < pic.height; ++y) {
        for (int x = 0; x < pic.width; ++x) {
            const Vector2 p{(static_cast<float>(x) + 0.5f) * upp, (static_cast<float>(y) + 0.5f) * upp};
            float r = 0.0f, g = 0.0f, bl = 0.0f;
            const float edge = t.Edge(p);
            const float water = t.Water(p);
            const bool trail = t.Path(p) < 0.0f;
            const float dense = Clamp(t.Forest(p) * 1.1f, 0.0f, 1.0f);
            for (int k = 0; k < 6; ++k) {
                const float wgt = t.BiomeWeightFor(p, static_cast<Biome>(k), assignment);
                if (wgt <= 0.0f) continue;
                const Tones& tn = tones[k];
                Color col = Lerp3(tn.land, tn.dense, dense);
                if (trail) col = tn.path;
                if (water > 0.0f) col = water > 60.0f ? tn.deep : tn.liquid;
                if (edge < 0.0f && water <= 0.0f) col = Lerp3(tn.border, gfx::Shade(tn.border, 0.7f), -edge / 900.0f);
                r += col.r * wgt;
                g += col.g * wgt;
                bl += col.b * wgt;
            }
            pic.pixels[static_cast<std::size_t>(y * pic.width + x)] =
                Color{static_cast<unsigned char>(Clamp(r, 0.0f, 255.0f)), static_cast<unsigned char>(Clamp(g, 0.0f, 255.0f)),
                      static_cast<unsigned char>(Clamp(bl, 0.0f, 255.0f)), 255};
        }
    }
    // Trees as small canopy dots, so woods read as woods.
    for (const TreeDot& tree : trees) {
        const int cx = static_cast<int>(tree.position.x / upp);
        const int cy = static_cast<int>(tree.position.y / upp);
        const int rr = std::max(2, static_cast<int>(tree.radius / upp * 0.75f));
        for (int dy = -rr; dy <= rr; ++dy) {
            for (int dx = -rr; dx <= rr; ++dx) {
                const int x = cx + dx, y = cy + dy;
                if (x < 0 || y < 0 || x >= pic.width || y >= pic.height || dx * dx + dy * dy > rr * rr) continue;
                Color& px = pic.pixels[static_cast<std::size_t>(y * pic.width + x)];
                const bool lit = (dx + 1) * (dx + 1) + (dy + 1) * (dy + 1) < (rr - 2) * (rr - 2);
                px = lit ? gfx::Mix(px, WHITE, 0.18f) : gfx::Shade(px, 0.78f);
            }
        }
    }
    return pic;
}

void Minimap::Upload(const Picture& picture) {
    if (picture.pixels.empty() || !IsWindowReady()) return;
    if (texture_.id != 0 && (texture_.width != picture.width || texture_.height != picture.height)) {
        UnloadTexture(texture_);
        texture_ = {};
    }
    if (texture_.id == 0) {
        Image img{const_cast<Color*>(picture.pixels.data()), picture.width, picture.height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
        texture_ = LoadTextureFromImage(img);
        SetTextureFilter(texture_, TEXTURE_FILTER_BILINEAR);
    } else {
        UpdateTexture(texture_, picture.pixels.data());
    }
}

void Minimap::Init(const World& world, const TerrainConfig& c) {
    if (!world.GetTerrain().Valid() || !IsWindowReady()) return;
    unitsPerPixel_ = 16.0f;
    Upload(Bake(world.GetTerrain(), world.Bounds(), c, world.GetTerrain().Assignment(), TreesOf(world.Props())));
}

void Minimap::Draw(const ui::Context& ctx, Rectangle area, const Markers& m, float span) const {
    if (!Ready()) return;
    ui::DrawPanel({area.x - ctx.S(6.0f), area.y - ctx.S(6.0f), area.width + ctx.S(12.0f), area.height + ctx.S(12.0f)},
                  ctx.S(16.0f), ctx.S(2.0f));
    const float spanY = span * area.height / area.width;
    const Rectangle src{(m.player.x - span * 0.5f) / unitsPerPixel_, (m.player.y - spanY * 0.5f) / unitsPerPixel_,
                        span / unitsPerPixel_, spanY / unitsPerPixel_};
    BeginScissorMode(static_cast<int>(area.x), static_cast<int>(area.y), static_cast<int>(area.width),
                     static_cast<int>(area.height));
    DrawTexturePro(texture_, src, area, {0.0f, 0.0f}, 0.0f, WHITE);
    auto toScreen = [&](Vector2 w) {
        return Vector2{area.x + (w.x - (m.player.x - span * 0.5f)) / span * area.width,
                       area.y + (w.y - (m.player.y - spanY * 0.5f)) / spanY * area.height};
    };
    // Camp: a small tent; Training Ground: a target ring.
    const Vector2 camp = toScreen(m.camp);
    const float s = ctx.S(7.0f);
    gfx::FillTriangle({camp.x, camp.y - s * 1.1f}, {camp.x - s, camp.y + s * 0.7f}, {camp.x + s, camp.y + s * 0.7f}, ui::theme::kOutline);
    gfx::FillTriangle({camp.x, camp.y - s * 0.7f}, {camp.x - s * 0.62f, camp.y + s * 0.45f}, {camp.x + s * 0.62f, camp.y + s * 0.45f},
                      ui::theme::kGold);
    if (m.hasTraining) {
        const Vector2 tg = toScreen(m.training);
        DrawCircleV(tg, ctx.S(6.0f), ui::theme::kOutline);
        DrawCircleV(tg, ctx.S(4.5f), Color{236, 72, 72, 255});
        DrawCircleV(tg, ctx.S(2.2f), WHITE);
    }
    if (m.hasPet) {
        const Vector2 pet = toScreen(m.pet);
        DrawCircleV(pet, ctx.S(4.6f), ui::theme::kOutline);
        DrawCircleV(pet, ctx.S(3.2f), Color{120, 230, 120, 255});
    }
    // Player: an arrow pointing where they face.
    const Vector2 c = toScreen(m.player);
    const Vector2 f = FromAngle(m.playerFacing);
    const Vector2 side{-f.y, f.x};
    const float a = ctx.S(9.0f);
    const Vector2 tip = Add(c, Scale(f, a));
    const Vector2 l = Add(Sub(c, Scale(f, a * 0.6f)), Scale(side, a * 0.65f));
    const Vector2 r = Sub(Sub(c, Scale(f, a * 0.6f)), Scale(side, a * 0.65f));
    gfx::FillTriangle(Add(tip, Scale(f, ctx.S(2.0f))), Add(l, Scale(Sub(l, c), 0.25f)), Add(r, Scale(Sub(r, c), 0.25f)), ui::theme::kOutline);
    gfx::FillTriangle(tip, l, r, Color{255, 236, 170, 255});
    EndScissorMode();
    // North marker.
    ui::DrawTextCentered(*ctx.font, "N", {area.x + area.width * 0.5f, area.y + ctx.S(10.0f)}, ctx.S(15.0f), ui::theme::kText,
                         ui::theme::kOutline, ctx.S(1.5f));
}

void Minimap::UpdateFog(const std::vector<std::uint8_t>& explored, int columns, int revision) {
    if (revision == fogRevision_ || columns <= 0 || explored.empty()) return;
    const int rows = static_cast<int>(explored.size()) / columns;
    // One pixel per fog cell; bilinear filtering softens the edge of the explored area.
    std::vector<unsigned char> px(explored.size() * 4u);
    for (std::size_t i = 0; i < explored.size(); ++i) {
        px[i * 4 + 0] = 30;
        px[i * 4 + 1] = 34;
        px[i * 4 + 2] = 48;
        px[i * 4 + 3] = explored[i] ? 0 : 212;
    }
    if (fog_.id == 0 || fogColumns_ != columns) {
        if (fog_.id != 0) UnloadTexture(fog_);
        Image img{px.data(), columns, rows, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
        fog_ = LoadTextureFromImage(img);
        SetTextureFilter(fog_, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(fog_, TEXTURE_WRAP_CLAMP);
        fogColumns_ = columns;
    } else {
        UpdateTexture(fog_, px.data());
    }
    fogRevision_ = revision;
}

bool Minimap::DrawWorldMap(ui::Context& ctx, const World& world, const GameSession& session, const Markers& m) const {
    if (!Ready()) return false;
    const float W = static_cast<float>(ctx.screenWidth);
    const float H = static_cast<float>(ctx.screenHeight);
    ui::DimScreen(ctx, 0.55f);
    const float size = std::min(W - ctx.S(120.0f), H - ctx.S(170.0f));
    const Rectangle area{(W - size) * 0.5f, ctx.S(96.0f), size, size};
    ui::DrawPanel({area.x - ctx.S(14.0f), area.y - ctx.S(58.0f), area.width + ctx.S(28.0f), area.height + ctx.S(110.0f)},
                  ctx.S(22.0f), ctx.S(2.5f));
    ui::DrawTextCentered(*ctx.titleFont, "World Map", {W * 0.5f, area.y - ctx.S(30.0f)}, ctx.S(34.0f), ui::theme::kGold,
                         ui::theme::kOutline, ctx.S(2.5f));
    const Rectangle bounds = world.Bounds();
    DrawTexturePro(texture_, {0.0f, 0.0f, static_cast<float>(texture_.width), static_cast<float>(texture_.height)}, area, {0.0f, 0.0f},
                   0.0f, WHITE);
    if (fog_.id != 0) {
        DrawTexturePro(fog_, {0.0f, 0.0f, static_cast<float>(fog_.width), static_cast<float>(fog_.height)}, area, {0.0f, 0.0f}, 0.0f,
                       WHITE);
    }
    DrawRectangleLinesEx(area, ctx.S(3.0f), ui::theme::kOutline);
    auto toScreen = [&](Vector2 w) {
        return Vector2{area.x + (w.x - bounds.x) / bounds.width * area.width, area.y + (w.y - bounds.y) / bounds.height * area.height};
    };
    // Biome names at their landmarks (unknown ones stay a question).
    const Terrain& t = world.GetTerrain();
    for (int r = 0; r < kRegionCount; ++r) {
        const Biome biome = t.Assignment()[static_cast<std::size_t>(r)];
        const Vector2 at = toScreen(r == 0 ? Add(world.SpawnPoint(), {0.0f, 900.0f}) : t.RegionLandmark(r));
        const bool known = session.Discovered(biome);
        ui::DrawTextCentered(*ctx.font, known ? BiomeDisplayName(biome) : "???", at, ctx.S(known ? 20.0f : 24.0f),
                             known ? ui::theme::kText : ui::theme::kTextMuted, ui::theme::kOutline, ctx.S(2.0f));
    }
    // Markers: camp, Training Ground, pet, player.
    const Vector2 camp = toScreen(m.camp);
    const float s = ctx.S(9.0f);
    gfx::FillTriangle({camp.x, camp.y - s * 1.1f}, {camp.x - s, camp.y + s * 0.7f}, {camp.x + s, camp.y + s * 0.7f}, ui::theme::kOutline);
    gfx::FillTriangle({camp.x, camp.y - s * 0.7f}, {camp.x - s * 0.62f, camp.y + s * 0.45f}, {camp.x + s * 0.62f, camp.y + s * 0.45f},
                      ui::theme::kGold);
    if (m.hasPet) {
        const Vector2 pet = toScreen(m.pet);
        DrawCircleV(pet, ctx.S(5.0f), ui::theme::kOutline);
        DrawCircleV(pet, ctx.S(3.5f), Color{120, 230, 120, 255});
    }
    const Vector2 c = toScreen(m.player);
    const Vector2 f = FromAngle(m.playerFacing);
    const Vector2 side{-f.y, f.x};
    const float a = ctx.S(12.0f) * (1.0f + 0.12f * std::sin(ctx.time * 4.0f));
    const Vector2 tip = Add(c, Scale(f, a));
    const Vector2 l = Add(Sub(c, Scale(f, a * 0.6f)), Scale(side, a * 0.65f));
    const Vector2 r = Sub(Sub(c, Scale(f, a * 0.6f)), Scale(side, a * 0.65f));
    gfx::FillTriangle(Add(tip, Scale(f, ctx.S(2.5f))), Add(l, Scale(Sub(l, c), 0.3f)), Add(r, Scale(Sub(r, c), 0.3f)), ui::theme::kOutline);
    gfx::FillTriangle(tip, l, r, Color{255, 236, 170, 255});
    // Footer: where the player is and how to close.
    const std::string here = std::string("You are in: ") + BiomeDisplayName(world.BiomeAt(m.player));
    ui::DrawTextCentered(*ctx.font, here, {W * 0.5f, area.y + area.height + ctx.S(26.0f)}, ctx.S(20.0f), ui::theme::kText,
                         ui::theme::kOutline, ctx.S(1.8f));
    ui::DrawTextCentered(*ctx.font, "M / Esc: close", {W * 0.5f, area.y + area.height + ctx.S(48.0f)}, ctx.S(16.0f),
                         ui::theme::kTextMuted, ui::theme::kOutline, ctx.S(1.5f));
    return false;
}

}  // namespace elymon
