#pragma once

#include "core/AssetManager.h"
#include "raylib.h"

namespace elymon {

// Draws `sprite` with its pivot on `position`, scaled so its logical radius equals `radius`.
inline void DrawSpriteAt(const Sprite& sprite, Vector2 position, float radius, float rotationDegrees, Color tint,
                         Vector2 pivot) {
    if (sprite.texture.id == 0 || sprite.baseRadius <= 0.0f) return;
    const float k = radius / sprite.baseRadius;
    const float w = sprite.worldWidth * k;
    const float h = sprite.worldHeight * k;
    const Rectangle source{0.0f, 0.0f, static_cast<float>(sprite.texture.width),
                           static_cast<float>(sprite.texture.height)};
    DrawTexturePro(sprite.texture, source, {position.x, position.y, w, h}, {w * pivot.x, h * pivot.y},
                   rotationDegrees, tint);
}

// Non-uniform scale along the sprite's own axes (squash & stretch) and optional mirror
// across its X axis (left/right wings share one texture).
inline void DrawSpriteEx(const Sprite& sprite, Vector2 position, float radius, float rotationDegrees, Color tint,
                         float scaleX, float scaleY, bool mirrorY = false) {
    if (sprite.texture.id == 0 || sprite.baseRadius <= 0.0f) return;
    const float k = radius / sprite.baseRadius;
    const float w = sprite.worldWidth * k * scaleX;
    const float h = sprite.worldHeight * k * scaleY;
    const float th = static_cast<float>(sprite.texture.height);
    const Rectangle source{0.0f, 0.0f, static_cast<float>(sprite.texture.width), mirrorY ? -th : th};
    const float py = mirrorY ? 1.0f - sprite.pivot.y : sprite.pivot.y;
    DrawTexturePro(sprite.texture, source, {position.x, position.y, w, h}, {w * sprite.pivot.x, h * py},
                   rotationDegrees, tint);
}

// Uses the sprite's own pivot (the centre for most art, the grip for tools).
inline void DrawSprite(const Sprite& sprite, Vector2 position, float radius, float rotationDegrees, Color tint) {
    DrawSpriteAt(sprite, position, radius, rotationDegrees, tint, sprite.pivot);
}

// Always centred, e.g. for icons in UI slots.
inline void DrawSpriteCentered(const Sprite& sprite, Vector2 center, float radius, float rotationDegrees, Color tint) {
    DrawSpriteAt(sprite, center, radius, rotationDegrees, tint, Vector2{0.5f, 0.5f});
}

}  // namespace elymon
