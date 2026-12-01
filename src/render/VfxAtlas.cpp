#include "render/VfxAtlas.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "gfx/SvgLite.h"

namespace elymon {

namespace {

constexpr int kCell = 128;  // pixels of the largest sprite side
constexpr int kPad = 4;     // transparent border so mipmaps do not bleed

Image SoftGlow(int size) {
    Image img = GenImageColor(size, size, BLANK);
    auto* px = static_cast<Color*>(img.data);
    const float c = (static_cast<float>(size) - 1.0f) * 0.5f;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float d = std::sqrt((x - c) * (x - c) + (y - c) * (y - c)) / c;
            const float a = std::clamp(1.0f - d, 0.0f, 1.0f);
            // Smooth falloff with a brighter centre.
            const float alpha = a * a * (3.0f - 2.0f * a);
            px[y * size + x] = Color{255, 255, 255, static_cast<unsigned char>(alpha * 255.0f)};
        }
    }
    return img;
}

Image SoftRing(int size) {
    Image img = GenImageColor(size, size, BLANK);
    auto* px = static_cast<Color*>(img.data);
    const float c = (static_cast<float>(size) - 1.0f) * 0.5f;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float d = std::sqrt((x - c) * (x - c) + (y - c) * (y - c)) / c;  // 0 centre .. 1 edge
            // Ring centred at 0.88 of the radius, sharp outside edge, soft inside fade.
            float a = 0.0f;
            if (d <= 0.96f) a = d >= 0.82f ? 1.0f : std::clamp((d - 0.55f) / 0.27f, 0.0f, 1.0f) * 0.6f;
            if (d > 0.96f) a = std::clamp((1.0f - d) / 0.04f, 0.0f, 1.0f);
            px[y * size + x] = Color{255, 255, 255, static_cast<unsigned char>(a * 255.0f)};
        }
    }
    return img;
}

Image FromSvg(const std::string& path) {
    svg::Document doc = svg::Load(path);
    if (!doc.ok) {
        TraceLog(LOG_WARNING, "VFX: %s - using soft glow instead", doc.error.c_str());
        return SoftGlow(kCell / 2);
    }
    const float aspect = doc.viewBox.width / std::max(1.0f, doc.viewBox.height);
    const int w = aspect >= 1.0f ? kCell : static_cast<int>(kCell * aspect);
    const int h = aspect >= 1.0f ? static_cast<int>(kCell / aspect) : kCell;
    Image img = svg::RasterizeToImage(doc, w * 2, h * 2);
    ImageResize(&img, w, h);  // filtered downscale = anti-aliased edges
    return img;
}

}  // namespace

VfxAtlas::~VfxAtlas() {
    if (texture_.id != 0 && IsWindowReady()) UnloadTexture(texture_);
}

float VfxAtlas::Aspect(VfxSprite sprite) const {
    const Rectangle r = Source(sprite);
    return r.height > 0.0f ? r.width / r.height : 1.0f;
}

void VfxAtlas::Build(const std::string& assetRoot) {
    std::string root = assetRoot;
    if (!root.empty() && root.back() != '/') root += '/';
    std::vector<Image> images(static_cast<std::size_t>(VfxSprite::Count));
    for (std::size_t i = 1; i < images.size(); ++i) {
        const VfxSprite s = static_cast<VfxSprite>(i);
        if (s == VfxSprite::SoftGlow) {
            images[i] = SoftGlow(kCell);
        } else if (s == VfxSprite::Ring) {
            images[i] = SoftRing(kCell);
        } else {
            images[i] = FromSvg(root + "svg/vfx/" + VfxSpriteName(s) + ".svg");
        }
    }
    images[0] = SoftGlow(16);  // None: never drawn from the atlas, kept for valid indices

    // Shelf packing in rows of up to 1024 px.
    const int maxWidth = 1024;
    int x = 0, y = 0, rowH = 0, width = 0;
    std::vector<Vector2> at(images.size());
    for (std::size_t i = 0; i < images.size(); ++i) {
        const int w = images[i].width + kPad * 2;
        const int h = images[i].height + kPad * 2;
        if (x + w > maxWidth) {
            x = 0;
            y += rowH;
            rowH = 0;
        }
        at[i] = {static_cast<float>(x), static_cast<float>(y)};
        x += w;
        rowH = std::max(rowH, h);
        width = std::max(width, x);
    }
    const int height = y + rowH;
    Image atlas = GenImageColor(width, height, BLANK);
    for (std::size_t i = 0; i < images.size(); ++i) {
        const Rectangle dst{at[i].x + kPad, at[i].y + kPad, static_cast<float>(images[i].width),
                            static_cast<float>(images[i].height)};
        ImageDrawImage(&atlas, images[i], static_cast<int>(dst.x), static_cast<int>(dst.y), WHITE);
        rects_[i] = dst;
        UnloadImage(images[i]);
    }
    if (texture_.id != 0) UnloadTexture(texture_);
    texture_ = LoadTextureFromImage(atlas);
    UnloadImage(atlas);
    GenTextureMipmaps(&texture_);
    SetTextureFilter(texture_, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(texture_, TEXTURE_WRAP_CLAMP);
    TraceLog(LOG_INFO, "VFX: atlas %dx%d with %d sprites", width, height, static_cast<int>(images.size()) - 1);
}

}  // namespace elymon
