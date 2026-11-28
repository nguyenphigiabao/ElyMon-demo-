#pragma once

#include <array>
#include <string>

#include "raylib.h"
#include "systems/EffectsSystem.h"

namespace elymon {

// All particle / decal textures of the VFX system packed into one texture (Phase 3.5H-D), so
// thousands of particles draw in a few batches. Built once at startup:
//   - procedural: soft_glow (radial falloff), ring (soft-edged ring)
//   - SVG:        assets/svg/vfx/common/<name>.svg (SvgLite, data-layer aware), baked 2x then
//                 downscaled for clean edges
// Missing files fall back to the soft glow so the game never shows a hole.
class VfxAtlas {
public:
    VfxAtlas() = default;
    ~VfxAtlas();
    VfxAtlas(const VfxAtlas&) = delete;
    VfxAtlas& operator=(const VfxAtlas&) = delete;

    void Build(const std::string& assetRoot);  // requires an open window, outside BeginDrawing
    bool Ready() const { return texture_.id != 0; }
    const Texture2D& Texture() const { return texture_; }
    Rectangle Source(VfxSprite sprite) const { return rects_[static_cast<std::size_t>(sprite)]; }
    // Width / height of the sprite (streaks are wider than tall).
    float Aspect(VfxSprite sprite) const;

private:
    Texture2D texture_{};
    std::array<Rectangle, static_cast<std::size_t>(VfxSprite::Count)> rects_{};
};

}  // namespace elymon
