#include "ui/UI.h"

#include <algorithm>
#include <cmath>

#include "core/MathUtils.h"
#include "gfx/Shapes.h"

namespace elymon::ui {

using namespace elymon::math;

namespace {

float Spacing(float size) { return size * 0.02f; }

Rectangle ScaleAroundCenter(Rectangle r, float k) {
    const float w = r.width * k;
    const float h = r.height * k;
    return {r.x + (r.width - w) * 0.5f, r.y + (r.height - h) * 0.5f, w, h};
}

}  // namespace

float Roundness(Rectangle r, float radiusPx) {
    const float shortest = std::max(1.0f, std::min(r.width, r.height));
    return Clamp(radiusPx * 2.0f / shortest, 0.0f, 1.0f);
}

void DrawRoundedBorder(Rectangle r, float radiusPx, float thickness, Color color) {
#if (RAYLIB_VERSION_MAJOR > 5) || (RAYLIB_VERSION_MAJOR == 5 && RAYLIB_VERSION_MINOR >= 5)
    DrawRectangleRoundedLinesEx(r, Roundness(r, radiusPx), 16, thickness, color);
#else
    DrawRectangleRoundedLines(r, Roundness(r, radiusPx), 16, thickness, color);
#endif
}

void DrawPanel(Rectangle r, float radiusPx, float borderPx, Color fill, Color border) {
    DrawRectangleRounded(r, Roundness(r, radiusPx), 16, fill);
    if (borderPx > 0.0f) DrawRoundedBorder(r, radiusPx, borderPx, border);
}

Vector2 MeasureText(const Font& font, const std::string& text, float size) {
    return MeasureTextEx(font, text.c_str(), size, Spacing(size));
}

void DrawTextOutlined(const Font& font, const std::string& text, Vector2 position, float size, Color fill,
                      Color outline, float thickness) {
    position = {std::round(position.x), std::round(position.y)};
    if (thickness > 0.0f && outline.a > 0) {
        const int directions = thickness > 3.0f ? 16 : 8;
        for (int i = 0; i < directions; ++i) {
            const float angle = kTau * static_cast<float>(i) / static_cast<float>(directions);
            const Vector2 offset = Scale(FromAngle(angle), thickness);
            DrawTextEx(font, text.c_str(), Add(position, offset), size, Spacing(size), outline);
        }
    }
    DrawTextEx(font, text.c_str(), position, size, Spacing(size), fill);
}

void DrawTextCentered(const Font& font, const std::string& text, Vector2 center, float size, Color fill,
                      Color outline, float thickness) {
    const Vector2 m = MeasureText(font, text, size);
    DrawTextOutlined(font, text, {center.x - m.x * 0.5f, center.y - m.y * 0.5f}, size, fill, outline, thickness);
}

bool Button(Context& ctx, Rectangle rect, const std::string& label, ButtonAnim& anim, bool focused, bool enabled,
            const char* tooltip, float fontSize) {
    const bool hovered = CheckCollisionPointRec(ctx.mouse, rect);
    const bool active = enabled && (hovered || focused);
    anim.hover = Approach(anim.hover, active ? 1.0f : 0.0f, ctx.dt * 8.0f);
    anim.press = Approach(anim.press, 0.0f, ctx.dt * 5.0f);

    if (hovered && enabled) ctx.wantsHandCursor = true;
    if (hovered && tooltip != nullptr) ctx.tooltip = tooltip;

    const bool clicked = enabled && hovered && ctx.mousePressed;
    if (clicked) anim.press = 1.0f;

    const float grow = 1.0f + 0.035f * anim.hover - 0.04f * anim.press;
    const Rectangle r = ScaleAroundCenter(rect, grow);
    const float radius = ctx.S(14.0f);

    // Drop shadow, body, accent border.
    DrawRectangleRounded({r.x, r.y + ctx.S(5.0f), r.width, r.height}, Roundness(r, radius), 16, Color{0, 0, 0, 90});
    const Color fill = gfx::Mix(theme::kPanel, theme::kPanelHover, anim.hover);
    DrawRectangleRounded(r, Roundness(r, radius), 16, fill);
    const Color border = enabled ? gfx::Mix(theme::kBorder, theme::kBorderHover, anim.hover)
                                 : gfx::Mix(theme::kBorder, theme::kTextDisabled, 0.7f);
    DrawRoundedBorder(r, radius, ctx.S(2.0f + anim.hover), border);

    // Small gold gem on the left edge when highlighted.
    if (anim.hover > 0.01f) {
        const Vector2 gem{r.x + ctx.S(22.0f), r.y + r.height * 0.5f};
        const float g = ctx.S(6.0f) * anim.hover;
        gfx::FillTriangle({gem.x, gem.y - g}, {gem.x - g, gem.y}, {gem.x + g, gem.y}, theme::kGold);
        gfx::FillTriangle({gem.x - g, gem.y}, {gem.x, gem.y + g}, {gem.x + g, gem.y}, theme::kGold);
    }

    const Color textColor = enabled ? gfx::Mix(theme::kText, theme::kGoldLight, anim.hover) : theme::kTextDisabled;
    DrawTextCentered(*ctx.font, label, {r.x + r.width * 0.5f, r.y + r.height * 0.5f}, ctx.S(fontSize) * grow,
                     textColor, theme::kOutline, enabled ? ctx.S(2.0f) : 0.0f);
    return clicked;
}

void DrawBar(Context& ctx, Rectangle rect, float ratio, Color fill, Color back, const std::string& label,
             float fontSize, float shieldRatio) {
    shieldRatio = std::max(0.0f, shieldRatio);
    const float capacity = std::max(1.0f, ratio + shieldRatio);
    ratio /= capacity; shieldRatio /= capacity;
    ratio = Clamp(ratio, 0.0f, 1.0f);
    const float radius = rect.height * 0.5f;
    const float pad = ctx.S(3.0f);
    DrawRectangleRounded(Expand(rect, pad), Roundness(Expand(rect, pad), radius + pad), 16, theme::kOutline);
    DrawRectangleRounded(rect, Roundness(rect, radius), 16, back);
    if (shieldRatio > 0.0f) {
        const Rectangle combined{rect.x, rect.y, rect.width * (ratio + shieldRatio), rect.height};
        gfx::FillSplitCapsule(combined, rect.x + rect.width * ratio, fill, Color{171,181,195,255});
        const Rectangle gloss{combined.x + radius * 0.5f, combined.y + combined.height * 0.14f,
                              std::max(0.0f, combined.width - radius), combined.height * 0.26f};
        DrawRectangleRounded(gloss, 1.0f, 8, Color{255,255,255,60});
    } else if (ratio > 0.0f) {
        const Rectangle f{rect.x, rect.y, std::max(rect.height, rect.width * ratio), rect.height};
        DrawRectangleRounded(f, Roundness(f, radius), 16, fill);
        // Glossy top highlight.
        const Rectangle gloss{f.x + radius * 0.5f, f.y + f.height * 0.14f, std::max(0.0f, f.width - radius),
                              f.height * 0.26f};
        DrawRectangleRounded(gloss, 1.0f, 8, Color{255, 255, 255, 60});
    }
    if (!label.empty()) {
        DrawTextCentered(*ctx.font, label, {rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f},
                         ctx.S(fontSize), theme::kText, theme::kOutline, ctx.S(2.0f));
    }
}

bool Slider(Context& ctx, Rectangle rect, float& value, bool& dragging, bool focused, bool stepLeft, bool stepRight,
            float step) {
    const float before = value;
    const float trackH = ctx.S(10.0f);
    const float knobR = ctx.S(13.0f);
    const Rectangle track{rect.x + knobR, rect.y + rect.height * 0.5f - trackH * 0.5f, rect.width - knobR * 2.0f, trackH};
    const bool hovered = CheckCollisionPointRec(ctx.mouse, rect);
    if (hovered) ctx.wantsHandCursor = true;
    if (hovered && ctx.mousePressed) dragging = true;
    if (!ctx.mouseDown) dragging = false;
    if (dragging) value = (ctx.mouse.x - track.x) / std::max(1.0f, track.width);
    if (focused && stepLeft) value -= step;
    if (focused && stepRight) value += step;
    value = Clamp(value, 0.0f, 1.0f);

    // Track, fill, knob (gold), percentage.
    DrawRectangleRounded(Expand(track, ctx.S(2.5f)), 1.0f, 12, theme::kOutline);
    DrawRectangleRounded(track, 1.0f, 12, Color{44, 46, 54, 255});
    if (value > 0.0f) {
        DrawRectangleRounded({track.x, track.y, std::max(trackH, track.width * value), trackH}, 1.0f, 12,
                             focused || dragging ? theme::kGold : Color{214, 170, 70, 255});
    }
    const Vector2 knob{track.x + track.width * value, track.y + trackH * 0.5f};
    DrawCircleV({knob.x, knob.y + ctx.S(2.0f)}, knobR, Color{0, 0, 0, 90});
    DrawCircleV(knob, knobR, theme::kOutline);
    DrawCircleV(knob, knobR - ctx.S(2.5f), focused || dragging ? theme::kGoldLight : theme::kText);
    return std::fabs(value - before) > 1e-5f;
}

void DrawTooltip(Context& ctx) {
    if (ctx.tooltip.empty()) return;
    const float size = ctx.S(20.0f);
    const Vector2 m = MeasureText(*ctx.font, ctx.tooltip, size);
    const float pad = ctx.S(12.0f);
    Rectangle r{ctx.mouse.x + ctx.S(18.0f), ctx.mouse.y + ctx.S(18.0f), m.x + pad * 2.0f, m.y + pad * 1.4f};
    r.x = std::min(r.x, static_cast<float>(ctx.screenWidth) - r.width - ctx.S(8.0f));
    r.y = std::min(r.y, static_cast<float>(ctx.screenHeight) - r.height - ctx.S(8.0f));
    DrawPanel(r, ctx.S(8.0f), ctx.S(1.5f), theme::kPanelSolid, theme::kBorder);
    DrawTextOutlined(*ctx.font, ctx.tooltip, {r.x + pad, r.y + pad * 0.7f}, size, theme::kText, theme::kOutline, 0.0f);
}

void DimScreen(const Context& ctx, float alpha) {
    DrawRectangle(0, 0, ctx.screenWidth, ctx.screenHeight, gfx::WithAlpha(BLACK, alpha));
}

}  // namespace elymon::ui
