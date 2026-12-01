#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include "raylib.h"

namespace elymon {

using SpriteHandle = int;
constexpr SpriteHandle kInvalidSprite = -1;

// A drawable image plus the world size it represents. Gameplay code only uses
// world sizes, so a PNG can replace a procedural sprite without code changes.
struct Sprite {
    Texture2D texture{};
    float worldWidth = 0.0f;   // size in world units when drawn at baseRadius
    float worldHeight = 0.0f;
    float baseRadius = 1.0f;   // logical radius the art was designed for
    Vector2 pivot{0.5f, 0.5f}; // rotation / placement point, normalized (tools: the grip)
    bool fromFile = false;
};

// Coordinate helper handed to procedural painters: (0,0) is the sprite centre,
// units are world units, P()/S() convert to texture pixels.
struct BakeCanvas {
    Vector2 center{0.0f, 0.0f};
    float scale = 1.0f;
    Vector2 P(float x, float y) const { return {center.x + x * scale, center.y + y * scale}; }
    float S(float v) const { return v * scale; }
};

struct SpriteDefinition {
    std::string id;                 // e.g. "environment/tree_0" -> assets/environment/tree_0.png
    float worldWidth = 64.0f;
    float worldHeight = 64.0f;
    float baseRadius = 32.0f;
    float supersample = 2.0f;       // bake resolution multiplier (smooth edges)
    Vector2 pivot{0.5f, 0.5f};
    std::function<void(const BakeCanvas&)> painter;  // vector art drawn with opaque colors
    std::function<Image()> imageGenerator;           // alternative: build the Image directly
};

enum class FontRole { UI = 0, Title = 1 };

// Owns every texture and font (RAII). Sprites are looked up by id; if a PNG with
// the same id exists under assets/, it is used instead of the procedural art.
class AssetManager {
public:
    explicit AssetManager(std::string assetRoot);
    ~AssetManager();

    AssetManager(const AssetManager&) = delete;
    AssetManager& operator=(const AssetManager&) = delete;

    void Register(SpriteDefinition definition);
    void LoadAllSprites();  // requires an open window
    void LoadFonts();       // requires an open window

    SpriteHandle Find(const std::string& id) const;
    bool Has(const std::string& id) const { return lookup_.count(id) != 0; }
    const Sprite& Get(SpriteHandle handle) const;
    const Font& GetFont(FontRole role) const;

    int SpriteCount() const { return static_cast<int>(sprites_.size()); }
    int FileSpriteCount() const;
    int TextureCount() const;      // textures owned by the manager (sprites + fonts)
    double TextureBytes() const;   // estimated GPU memory of those textures (RGBA8 + mipmaps)

private:
    Sprite LoadSprite(const SpriteDefinition& definition) const;
    Sprite BakeSprite(const SpriteDefinition& definition) const;
    static void FinalizeTexture(Texture2D& texture);
    void LoadFont(FontRole role, const std::vector<std::string>& candidates, int size);
    void UnloadAll();

    std::string assetRoot_;
    std::vector<SpriteDefinition> definitions_;
    std::vector<Sprite> sprites_;
    std::unordered_map<std::string, int> lookup_;
    Sprite missing_{};
    Font fonts_[2]{};
    bool ownsFont_[2]{false, false};
};

}  // namespace elymon
