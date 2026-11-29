#pragma once

#include <string>

#include "raylib.h"

// Lightweight immediate-mode UI toolkit shared by every screen.
// All sizes are in reference pixels (1920x1080) multiplied by Context::scale.
namespace elymon::ui {

namespace theme {
inline constexpr Color kPanel{16, 20, 26, 205};
inline constexpr Color kPanelHover{38, 42, 46, 230};
inline constexpr Color kPanelSolid{22, 26, 32, 240};
inline constexpr Color kBorder{196, 154, 74, 255};
inline constexpr Color kBorderHover{255, 214, 120, 255};
inline constexpr Color kText{255, 246, 226, 255};
inline constexpr Color kTextMuted{184, 178, 164, 255};
inline constexpr Color kTextDisabled{112, 110, 104, 255};
inline constexpr Color kOutline{22, 16, 10, 255};
inline constexpr Color kGold{255, 208, 92, 255};
inline constexpr Color kGoldLight{255, 240, 190, 255};
inline constexpr Color kHpFill{104, 214, 92, 255};
inline constexpr Color kHpBack{44, 30, 30, 235};
inline constexpr Color kExpFill{247, 226, 152, 255};
inline constexpr Color kBarBack{20, 22, 26, 220};
inline constexpr Color kGood{120, 232, 120, 255};
inline constexpr Color kWarn{255, 214, 90, 255};
inline constexpr Color kBad{255, 106, 92, 255};
}  // namespace theme

struct Context {
    const Font* font = nullptr;       // UI text
    const Font* titleFont = nullptr;  // logo / headings
    float scale = 1.0f;
    float dt = 0.0f;
    float time = 0.0f;
    int screenWidth = 0;
    int screenHeight = 0;
    Vector2 mouse{0.0f, 0.0f};
    bool mousePressed = false;
    bool mouseDown = false;  // held, for sliders
    // Outputs collected while drawing.
    bool wantsHandCursor = false;
    std::string tooltip;

    float S(float v) const { return v * scale; }
};

struct ButtonAnim {
    float hover = 0.0f;
    float press = 0.0f;
};

float Roundness(Rectangle r, float radiusPx);
void DrawRoundedBorder(Rectangle r, float radiusPx, float thickness, Color color);
void DrawPanel(Rectangle r, float radiusPx, float borderPx, Color fill = theme::kPanel,
               Color border = theme::kBorder);

Vector2 MeasureText(const Font& font, const std::string& text, float size);
void DrawTextOutlined(const Font& font, const std::string& text, Vector2 position, float size, Color fill,
                      Color outline, float thickness);
// Draws text centred on `center`.
void DrawTextCentered(const Font& font, const std::string& text, Vector2 center, float size, Color fill,
                      Color outline, float thickness);

// Returns true on click. `focused` highlights it for keyboard navigation.
bool Button(Context& ctx, Rectangle rect, const std::string& label, ButtonAnim& anim, bool focused,
            bool enabled = true, const char* tooltip = nullptr, float fontSize = 30.0f);

void DrawBar(Context& ctx, Rectangle rect, float ratio, Color fill, Color back, const std::string& label,
             float fontSize, float shieldRatio = 0.0f);

// Horizontal 0..1 slider. `dragging` is owned by the caller (one per slider). Returns true
// when the value changed this frame (mouse drag/click, or keyboard left/right when focused).
bool Slider(Context& ctx, Rectangle rect, float& value, bool& dragging, bool focused, bool stepLeft, bool stepRight,
            float step = 0.05f);

void DrawTooltip(Context& ctx);
void DimScreen(const Context& ctx, float alpha);

}  // namespace elymon::ui
