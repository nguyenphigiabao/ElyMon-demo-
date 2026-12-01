#include "ui/SkillSlot.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "rlgl.h"

namespace elymon::ui {

using namespace elymon::math;

namespace {

constexpr Color kInk{30, 21, 17, 255};
// Bezel tones (two flat tones each: bottom / top half).
constexpr Color kBezelIdle{86, 70, 54, 255};
constexpr Color kBezelIdleTop{112, 93, 70, 255};
constexpr Color kBezelHover{150, 122, 82, 255};
constexpr Color kBezelHoverTop{186, 156, 104, 255};
constexpr Color kBezelGold{214, 156, 52, 255};
constexpr Color kBezelGoldTop{255, 210, 96, 255};
constexpr Color kBezelDim{52, 52, 58, 255};
constexpr Color kBezelDimTop{66, 66, 74, 255};
constexpr Color kCream{255, 246, 226, 255};

// Desaturate + darken in one pass (falls back to a plain tint if the shader is unavailable).
// The shader lives for the whole run; it is not unloaded because the GL context goes away
// with the window at exit.
const char* kIconFs = R"(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float desaturate;
out vec4 finalColor;
void main() {
    vec4 t = texture(texture0, fragTexCoord) * colDiffuse * fragColor;
    float l = dot(t.rgb, vec3(0.299, 0.587, 0.114));
    finalColor = vec4(mix(t.rgb, vec3(l), desaturate), t.a);
}
)";

struct IconShader {
    Shader shader{};
    int desaturateLoc = -1;
    bool ok = false;
};

IconShader& GetIconShader() {
    static IconShader s;
    static bool tried = false;
    if (!tried && IsWindowReady()) {
        tried = true;
        s.shader = LoadShaderFromMemory(nullptr, kIconFs);
        s.ok = s.shader.id != 0 && s.shader.id != rlGetShaderIdDefault();
        if (s.ok) s.desaturateLoc = GetShaderLocation(s.shader, "desaturate");
    }
    return s;
}

Rectangle Inset(Rectangle r, float d) { return {r.x + d, r.y + d, r.width - 2.0f * d, r.height - 2.0f * d}; }

Rectangle ScaleAbout(Rectangle r, float k) {
    const float w = r.width * k;
    const float h = r.height * k;
    return {r.x + (r.width - w) * 0.5f, r.y + (r.height - h) * 0.5f, w, h};
}

void FillShape(Rectangle r, float radius, bool round, Color c) {
    if (round) {
        DrawCircleV({r.x + r.width * 0.5f, r.y + r.height * 0.5f}, r.width * 0.5f, c);
    } else {
        DrawRectangleRounded(r, Roundness(r, radius), 16, c);
    }
}

// Signed distance from p (relative to the rectangle centre) to a rounded rectangle.
float RoundedRectSdf(Vector2 p, float hx, float hy, float radius) {
    const float qx = std::fabs(p.x) - (hx - radius);
    const float qy = std::fabs(p.y) - (hy - radius);
    const float ox = std::max(qx, 0.0f);
    const float oy = std::max(qy, 0.0f);
    return std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.0f) - radius;
}

// Point where a ray from the centre at `angle` leaves the rounded rectangle (or circle).
Vector2 EdgePoint(Rectangle r, float radius, bool round, float angle) {
    const Vector2 c{r.x + r.width * 0.5f, r.y + r.height * 0.5f};
    const Vector2 d{std::cos(angle), std::sin(angle)};
    if (round) return {c.x + d.x * r.width * 0.5f, c.y + d.y * r.width * 0.5f};
    const float hx = r.width * 0.5f;
    const float hy = r.height * 0.5f;
    const float rad = std::min(radius, std::min(hx, hy));
    float lo = 0.0f;
    float hi = hx + hy;
    for (int i = 0; i < 16; ++i) {
        const float mid = (lo + hi) * 0.5f;
        if (RoundedRectSdf({d.x * mid, d.y * mid}, hx, hy, rad) < 0.0f) {
            lo = mid;
        } else {
            hi = mid;
        }
    }
    return {c.x + d.x * lo, c.y + d.y * lo};
}

// Dark clock-wipe over the part of the cooldown still remaining: it starts full at 12
// o'clock and the lit part grows clockwise.
void DrawCooldownSweep(Rectangle r, float radius, bool round, float remaining, Color color, Color edge, float edgeWidth) {
    const float k = Clamp(remaining, 0.0f, 1.0f);
    if (k <= 0.0f) return;
    const Vector2 c{r.x + r.width * 0.5f, r.y + r.height * 0.5f};
    const float start = -kPi * 0.5f + kTau * (1.0f - k);
    const float end = -kPi * 0.5f + kTau;
    const int steps = std::max(2, static_cast<int>(std::ceil(96.0f * k)));
    Vector2 prev = EdgePoint(r, radius, round, start);
    for (int i = 1; i <= steps; ++i) {
        const float a = start + (end - start) * static_cast<float>(i) / static_cast<float>(steps);
        const Vector2 p = EdgePoint(r, radius, round, a);
        gfx::FillTriangle(c, prev, p, color);
        prev = p;
    }
    if (k < 1.0f) DrawLineEx(c, EdgePoint(r, radius, round, start), edgeWidth, edge);
}

void DrawLock(Context& ctx, Vector2 c, float s) {
    // Shackle
    const Vector2 sc{c.x, c.y - s * 0.16f};
    DrawRing(sc, s * 0.20f, s * 0.36f, 180.0f, 360.0f, 24, kInk);
    DrawRing(sc, s * 0.235f, s * 0.325f, 180.0f, 360.0f, 24, Color{150, 150, 160, 255});
    DrawRectangleRec({sc.x - s * 0.36f, sc.y - 1.0f, s * 0.16f, s * 0.12f}, kInk);
    DrawRectangleRec({sc.x + s * 0.20f, sc.y - 1.0f, s * 0.16f, s * 0.12f}, kInk);
    DrawRectangleRec({sc.x - s * 0.325f, sc.y - 1.0f, s * 0.09f, s * 0.12f}, Color{150, 150, 160, 255});
    DrawRectangleRec({sc.x + s * 0.235f, sc.y - 1.0f, s * 0.09f, s * 0.12f}, Color{150, 150, 160, 255});
    // Body: ink, two flat tones, keyhole
    const Rectangle body{c.x - s * 0.44f, c.y - s * 0.06f, s * 0.88f, s * 0.62f};
    DrawRectangleRounded(body, 0.32f, 8, kInk);
    const Rectangle inner = Inset(body, ctx.S(2.4f));
    DrawRectangleRounded(inner, 0.3f, 8, Color{176, 138, 70, 255});
    DrawRectangleRounded({inner.x, inner.y, inner.width, inner.height * 0.45f}, 0.3f, 8, Color{214, 176, 98, 255});
    const Vector2 kh{c.x, c.y + s * 0.18f};
    DrawCircleV(kh, s * 0.085f, kInk);
    DrawTriangle({kh.x, kh.y}, {kh.x - s * 0.06f, kh.y + s * 0.2f}, {kh.x + s * 0.06f, kh.y + s * 0.2f}, kInk);
}

}  // namespace

void DrawSkillIconSprite(const Sprite& icon, Rectangle dst, bool fillsTexture, float desaturate, float brightness) {
    if (icon.texture.id == 0) return;
    if (!fillsTexture) dst = ScaleAbout(dst, 1.1f);  // procedural icons keep a 10% margin in their texture
    const unsigned char b = static_cast<unsigned char>(Clamp(brightness, 0.0f, 1.0f) * 255.0f);
    const Color tint{b, b, b, 255};
    IconShader& shader = GetIconShader();
    const bool useShader = desaturate > 0.001f && shader.ok;
    if (useShader) {
        BeginShaderMode(shader.shader);
        SetShaderValue(shader.shader, shader.desaturateLoc, &desaturate, SHADER_UNIFORM_FLOAT);
    }
    const Rectangle src{0.0f, 0.0f, static_cast<float>(icon.texture.width), static_cast<float>(icon.texture.height)};
    DrawTexturePro(icon.texture, src, dst, {0.0f, 0.0f}, 0.0f, tint);
    if (useShader) EndShaderMode();
}

void DrawSkillPlusButton(Context& ctx, Rectangle rect, bool hot) {
    const Vector2 c{rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f};
    const float pulse = 1.0f + 0.07f * std::sin(ctx.time * 6.0f);
    const float r = rect.width * 0.5f * pulse * (hot ? 1.1f : 1.0f);
    DrawCircleV({c.x, c.y + ctx.S(2.0f)}, r + ctx.S(1.0f), Color{0, 0, 0, 90});
    DrawCircleV(c, r, kInk);
    const float body = r - ctx.S(2.2f);
    DrawCircleV(c, body, hot ? Color{255, 214, 100, 255} : Color{236, 170, 46, 255});
    DrawCircleSector(c, body, 180.0f, 360.0f, 24, hot ? Color{255, 240, 170, 255} : Color{255, 208, 92, 255});
    DrawCircleV({c.x - body * 0.38f, c.y - body * 0.42f}, body * 0.2f, Color{255, 250, 225, 200});
    const float arm = body * 0.62f;
    const float thick = std::max(2.0f, body * 0.3f);
    const float o = ctx.S(1.6f);
    DrawRectangleRec({c.x - arm - o, c.y - thick * 0.5f - o, (arm + o) * 2.0f, thick + 2.0f * o}, kInk);
    DrawRectangleRec({c.x - thick * 0.5f - o, c.y - arm - o, thick + 2.0f * o, (arm + o) * 2.0f}, kInk);
    DrawRectangleRec({c.x - arm, c.y - thick * 0.5f, arm * 2.0f, thick}, kCream);
    DrawRectangleRec({c.x - thick * 0.5f, c.y - arm, thick, arm * 2.0f}, kCream);
}

void DrawSkillSlot(Context& ctx, const SkillSlotView& v) {
    const float lift = v.hover * ctx.S(3.0f);
    Rectangle r = ScaleAbout(v.rect, 1.0f + 0.05f * v.hover);
    r.y -= lift;
    const bool round = v.round;
    const float radius = round ? r.width * 0.5f : r.width * 0.2f;
    const float outline = ctx.S(2.2f);
    const float bezel = ctx.S(3.6f);
    const Rectangle iconRect = Inset(r, outline + bezel);
    const float iconRadius = std::max(0.0f, radius - outline - bezel * 0.8f);

    // Glow behind (aiming pulse, hover)
    if (v.aiming) {
        const float pulse = 0.55f + 0.25f * std::sin(ctx.time * 7.0f);
        FillShape(Inset(r, -ctx.S(5.0f)), radius + ctx.S(5.0f), round, gfx::WithAlpha(Color{255, 208, 92, 255}, pulse * 0.6f));
    } else if (v.casting) {
        const float pulse = 0.6f + 0.4f * std::sin(ctx.time * 22.0f);
        FillShape(Inset(r, -ctx.S(6.0f)), radius + ctx.S(6.0f), round, gfx::WithAlpha(gfx::LightTone(v.accent, 0.5f), pulse * 0.7f));
    } else if (v.hover > 0.01f) {
        FillShape(Inset(r, -ctx.S(4.0f)), radius + ctx.S(4.0f), round, gfx::WithAlpha(v.accent, 0.28f * v.hover));
    }
    // Drop shadow
    FillShape({r.x, r.y + ctx.S(4.0f) + lift, r.width, r.height}, radius, round, Color{0, 0, 0, 95});

    // Frame: ink, two-tone bezel
    const bool dim = v.locked || !v.learned;
    Color bz = kBezelIdle;
    Color bzTop = kBezelIdleTop;
    if (dim) {
        bz = kBezelDim;
        bzTop = kBezelDimTop;
    }
    if (v.hover > 0.01f && !v.aiming) {
        bz = gfx::Mix(bz, kBezelHover, v.hover);
        bzTop = gfx::Mix(bzTop, kBezelHoverTop, v.hover);
    }
    if (v.aiming || v.casting) {
        bz = kBezelGold;
        bzTop = kBezelGoldTop;
    }
    FillShape(r, radius, round, kInk);
    const Rectangle bezelRect = Inset(r, outline);
    FillShape(bezelRect, radius - outline, round, bz);
    BeginScissorMode(static_cast<int>(bezelRect.x), static_cast<int>(bezelRect.y), static_cast<int>(bezelRect.width) + 1,
                     static_cast<int>(bezelRect.height * 0.5f));
    FillShape(bezelRect, radius - outline, round, bzTop);
    EndScissorMode();
    FillShape(Inset(iconRect, -ctx.S(1.0f)), iconRadius + ctx.S(1.0f), round, kInk);

    // Icon / lock
    // While charging the slot shows the charge, then the cooldown countdown takes over.
    const bool cooling = v.learned && !v.locked && !v.casting && v.cooldown > 0.0f && v.cooldownTotal > 0.0f;
    if (v.locked) {
        FillShape(iconRect, iconRadius, round, Color{34, 34, 40, 255});
        FillShape({iconRect.x, iconRect.y, iconRect.width, iconRect.height * 0.5f}, iconRadius, round, Color{42, 42, 50, 255});
        DrawLock(ctx, {iconRect.x + iconRect.width * 0.5f, iconRect.y + iconRect.height * 0.52f}, iconRect.width * 0.62f);
    } else if (v.icon != nullptr) {
        float desat = 0.0f;
        float bright = 1.0f;
        if (!v.learned) {
            desat = 1.0f;
            bright = 0.6f;
        } else if (cooling) {
            desat = 0.45f;
            bright = 0.82f;
        }
        if (v.blocked && !cooling) {
            desat = std::max(desat, 0.5f);
            bright = std::min(bright, 0.75f);
        }
        if (v.knockedOut) {
            desat = std::max(desat, 0.6f);
            bright = std::min(bright, 0.7f);
        }
        DrawSkillIconSprite(*v.icon, iconRect, v.iconFillsTexture, desat, bright);
    }

    // Cooldown clock-wipe + countdown
    if (cooling) {
        DrawCooldownSweep(iconRect, iconRadius, round, v.cooldown / v.cooldownTotal, Color{10, 8, 14, 120},
                          gfx::LightTone(v.accent, 0.6f), ctx.S(2.0f));
        char text[16];
        if (v.cooldown < 1.0f) {
            std::snprintf(text, sizeof(text), "%.1f", v.cooldown);
        } else {
            std::snprintf(text, sizeof(text), "%.0f", std::ceil(v.cooldown));
        }
        const float size = ctx.S(v.cooldown < 1.0f ? 26.0f : 30.0f);
        DrawTextCentered(*ctx.font, text, {iconRect.x + iconRect.width * 0.5f, iconRect.y + iconRect.height * 0.5f}, size,
                         v.cooldown < 1.0f ? Color{255, 226, 122, 255} : kCream, kInk, ctx.S(2.6f));
    }
    if (v.casting) {  // dark part shrinks clockwise until the skill fires
        DrawCooldownSweep(iconRect, iconRadius, round, 1.0f - v.castProgress, Color{10, 8, 14, 110},
                          Color{255, 236, 160, 255}, ctx.S(3.0f));
    }
    if (v.knockedOut && v.learned && !v.locked) FillShape(iconRect, iconRadius, round, Color{90, 0, 0, 90});
    if (v.rankFlash > 0.0f) FillShape(iconRect, iconRadius, round, gfx::WithAlpha(Color{255, 214, 100, 255}, 0.6f * v.rankFlash));
    if (v.readyFlash > 0.0f) {
        FillShape(iconRect, iconRadius, round, gfx::WithAlpha(WHITE, 0.4f * v.readyFlash * v.readyFlash));
        const float grow = (1.0f - v.readyFlash) * ctx.S(10.0f);
        const Rectangle ring = Inset(r, -grow);
        const Color rc = gfx::WithAlpha(gfx::LightTone(v.accent, 0.5f), v.readyFlash);
        if (round) {
            DrawRing({ring.x + ring.width * 0.5f, ring.y + ring.height * 0.5f}, ring.width * 0.5f - ctx.S(2.5f),
                     ring.width * 0.5f, 0.0f, 360.0f, 48, rc);
        } else {
            DrawRoundedBorder(ring, radius + grow, ctx.S(2.5f), rc);
        }
    }

    // Unlock level chip on unlearned slots ("Lv 5")
    if (!v.learned && !v.locked && v.unlockLevel > 0) {
        const std::string text = "Lv " + std::to_string(v.unlockLevel);
        const float fs = ctx.S(15.0f);
        const Vector2 m = MeasureText(*ctx.font, text, fs);
        const Rectangle chip{r.x + r.width * 0.5f - m.x * 0.5f - ctx.S(7.0f), r.y + r.height - ctx.S(21.0f),
                             m.x + ctx.S(14.0f), ctx.S(19.0f)};
        DrawRectangleRounded(chip, 1.0f, 8, kInk);
        DrawRectangleRounded(Inset(chip, ctx.S(1.5f)), 1.0f, 8, Color{58, 54, 50, 255});
        DrawTextCentered(*ctx.font, text, {chip.x + chip.width * 0.5f, chip.y + chip.height * 0.5f}, fs,
                         Color{214, 206, 188, 255}, Color{0, 0, 0, 0}, 0.0f);
    }

    // Key cap, top-left corner
    if (v.key != nullptr) {
        const float ks = ctx.S(23.0f);
        const Rectangle cap{r.x - ctx.S(5.0f), r.y - ctx.S(5.0f), ks, ks};
        DrawRectangleRounded({cap.x, cap.y + ctx.S(2.0f), cap.width, cap.height}, 0.4f, 8, Color{0, 0, 0, 100});
        DrawRectangleRounded(cap, 0.4f, 8, kInk);
        const Rectangle face = Inset(cap, ctx.S(1.8f));
        DrawRectangleRounded(face, 0.4f, 8, Color{46, 38, 32, 255});
        DrawRectangleRounded({face.x, face.y, face.width, face.height * 0.5f}, 0.4f, 8, Color{64, 54, 45, 255});
        DrawTextCentered(*ctx.font, v.key, {cap.x + ks * 0.5f, cap.y + ks * 0.5f}, ctx.S(17.0f),
                         v.aiming ? Color{255, 214, 100, 255} : kCream, Color{0, 0, 0, 0}, 0.0f);
    }

    // Rank pips under the slot
    if (v.maxRank > 0) {
        const float pw = ctx.S(v.maxRank > 3 ? 10.0f : 13.0f);
        const float ph = ctx.S(6.0f);
        const float gap = ctx.S(3.0f);
        const float total = pw * static_cast<float>(v.maxRank) + gap * static_cast<float>(v.maxRank - 1);
        float x = v.rect.x + v.rect.width * 0.5f - total * 0.5f;
        const float y = v.rect.y + v.rect.height + ctx.S(8.0f);
        for (int k = 0; k < v.maxRank; ++k, x += pw + gap) {
            const Rectangle pip{x, y, pw, ph};
            DrawRectangleRounded(Inset(pip, -ctx.S(1.3f)), 1.0f, 6, kInk);
            if (k < v.rank) {
                DrawRectangleRounded(pip, 1.0f, 6, Color{236, 170, 46, 255});
                DrawRectangleRounded({pip.x, pip.y, pip.width, pip.height * 0.5f}, 1.0f, 6, Color{255, 226, 130, 255});
            } else {
                DrawRectangleRounded(pip, 1.0f, 6, Color{48, 46, 52, 255});
            }
        }
    }
}

}  // namespace elymon::ui
