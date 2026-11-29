#include "core/AssetManager.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <utility>

namespace elymon {

AssetManager::AssetManager(std::string assetRoot) : assetRoot_(std::move(assetRoot)) {
    if (!assetRoot_.empty() && assetRoot_.back() != '/') assetRoot_ += '/';
}

AssetManager::~AssetManager() { UnloadAll(); }

void AssetManager::Register(SpriteDefinition definition) {
    if (definition.id.empty()) {
        TraceLog(LOG_WARNING, "ASSETS: Ignoring sprite definition without an id");
        return;
    }
    if (lookup_.count(definition.id) != 0) {
        TraceLog(LOG_WARNING, "ASSETS: Sprite '%s' registered twice, keeping the first one", definition.id.c_str());
        return;
    }
    lookup_[definition.id] = static_cast<int>(definitions_.size());
    definitions_.push_back(std::move(definition));
}

void AssetManager::LoadAllSprites() {
    if (missing_.texture.id == 0) {
        Image checker = GenImageChecked(32, 32, 8, 8, Color{255, 0, 255, 255}, Color{30, 0, 30, 255});
        missing_.texture = LoadTextureFromImage(checker);
        UnloadImage(checker);
        missing_.worldWidth = 64.0f;
        missing_.worldHeight = 64.0f;
        missing_.baseRadius = 32.0f;
    }

    sprites_.reserve(definitions_.size());
    for (std::size_t i = sprites_.size(); i < definitions_.size(); ++i) {
        sprites_.push_back(LoadSprite(definitions_[i]));
    }
    TraceLog(LOG_INFO, "ASSETS: %d sprites ready (%d from PNG files, %d procedural)", SpriteCount(),
             FileSpriteCount(), SpriteCount() - FileSpriteCount());
}

Sprite AssetManager::LoadSprite(const SpriteDefinition& def) const {
    const std::string pngPath = assetRoot_ + def.id + ".png";
    if (FileExists(pngPath.c_str())) {
        Sprite sprite;
        sprite.texture = LoadTexture(pngPath.c_str());
        if (sprite.texture.id != 0) {
            FinalizeTexture(sprite.texture);
            sprite.worldWidth = def.worldWidth;
            sprite.worldHeight = def.worldHeight;
            sprite.baseRadius = def.baseRadius;
            sprite.pivot = def.pivot;
            sprite.fromFile = true;
            return sprite;
        }
        TraceLog(LOG_WARNING, "ASSETS: Failed to load '%s', using procedural art", pngPath.c_str());
    }
    return BakeSprite(def);
}

Sprite AssetManager::BakeSprite(const SpriteDefinition& def) const {
    Sprite sprite;
    sprite.worldWidth = def.worldWidth;
    sprite.worldHeight = def.worldHeight;
    sprite.baseRadius = def.baseRadius;
    sprite.pivot = def.pivot;

    if (def.imageGenerator) {
        Image image = def.imageGenerator();
        sprite.texture = LoadTextureFromImage(image);
        UnloadImage(image);
    } else if (def.painter) {
        const float ss = std::max(1.0f, def.supersample);
        const int width = std::max(1, static_cast<int>(std::ceil(def.worldWidth * ss)));
        const int height = std::max(1, static_cast<int>(std::ceil(def.worldHeight * ss)));

        RenderTexture2D target = LoadRenderTexture(width, height);
        if (target.id == 0) {
            TraceLog(LOG_WARNING, "ASSETS: Could not create render target for '%s'", def.id.c_str());
            return missing_;
        }
        BeginTextureMode(target);
        ClearBackground(BLANK);
        BakeCanvas canvas;
        canvas.center = {static_cast<float>(width) * 0.5f, static_cast<float>(height) * 0.5f};
        canvas.scale = ss;
        def.painter(canvas);
        EndTextureMode();

        // Render textures are stored upside down; copy into a regular texture.
        Image image = LoadImageFromTexture(target.texture);
        ImageFlipVertical(&image);
        sprite.texture = LoadTextureFromImage(image);
        UnloadImage(image);
        UnloadRenderTexture(target);
    }

    if (sprite.texture.id == 0) {
        TraceLog(LOG_WARNING, "ASSETS: Sprite '%s' has no art, using the missing-texture marker", def.id.c_str());
        return missing_;
    }
    FinalizeTexture(sprite.texture);
    return sprite;
}

void AssetManager::FinalizeTexture(Texture2D& texture) {
    GenTextureMipmaps(&texture);
    SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);
}

SpriteHandle AssetManager::Find(const std::string& id) const {
    const auto it = lookup_.find(id);
    if (it == lookup_.end()) {
        TraceLog(LOG_WARNING, "ASSETS: Unknown sprite id '%s'", id.c_str());
        return kInvalidSprite;
    }
    return it->second;
}

const Sprite& AssetManager::Get(SpriteHandle handle) const {
    if (handle < 0 || handle >= static_cast<int>(sprites_.size())) return missing_;
    return sprites_[static_cast<std::size_t>(handle)];
}

int AssetManager::TextureCount() const {
    int count = 0;
    for (const Sprite& s : sprites_) count += s.texture.id != 0 && s.texture.id != missing_.texture.id ? 1 : 0;
    for (int i = 0; i < 2; ++i) count += ownsFont_[i] ? 1 : 0;
    return count;
}

double AssetManager::TextureBytes() const {
    // Estimated GPU memory: RGBA8 texels, +1/3 for the mipmap chain.
    auto bytes = [](const Texture2D& t) {
        const double base = static_cast<double>(t.width) * static_cast<double>(t.height) * 4.0;
        return t.mipmaps > 1 ? base * 4.0 / 3.0 : base;
    };
    double total = 0.0;
    for (const Sprite& s : sprites_) {
        if (s.texture.id != 0 && s.texture.id != missing_.texture.id) total += bytes(s.texture);
    }
    for (int i = 0; i < 2; ++i) {
        if (ownsFont_[i]) total += bytes(fonts_[i].texture);
    }
    return total;
}

int AssetManager::FileSpriteCount() const {
    int count = 0;
    for (const Sprite& s : sprites_) count += s.fromFile ? 1 : 0;
    return count;
}

void AssetManager::LoadFonts() {
    std::vector<std::string> ui = {assetRoot_ + "fonts/ui.ttf", assetRoot_ + "fonts/ui.otf"};
    std::vector<std::string> title = {assetRoot_ + "fonts/title.ttf", assetRoot_ + "fonts/title.otf"};

    // Fall back to fonts that ship with Windows (located through %WINDIR%, not a fixed path).
    if (const char* windows = std::getenv("WINDIR"); windows != nullptr) {
        const std::string dir = std::string(windows) + "/Fonts/";
        ui.push_back(dir + "segoeuib.ttf");   // Segoe UI Bold
        ui.push_back(dir + "arialbd.ttf");
        title.push_back(dir + "seguibl.ttf"); // Segoe UI Black
        title.push_back(dir + "ariblk.ttf");
        title.push_back(dir + "segoeuib.ttf");
    }

    LoadFont(FontRole::UI, ui, 96);
    LoadFont(FontRole::Title, title, 160);
}

void AssetManager::LoadFont(FontRole role, const std::vector<std::string>& candidates, int size) {
    const int index = static_cast<int>(role);
    for (const std::string& path : candidates) {
        if (!FileExists(path.c_str())) continue;
        Font font = LoadFontEx(path.c_str(), size, nullptr, 0);
        if (font.texture.id == 0 || font.glyphCount <= 0 || font.texture.id == GetFontDefault().texture.id) continue;
        GenTextureMipmaps(&font.texture);
        SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
        fonts_[index] = font;
        ownsFont_[index] = true;
        TraceLog(LOG_INFO, "ASSETS: Font '%s' loaded", path.c_str());
        return;
    }
    fonts_[index] = GetFontDefault();
    ownsFont_[index] = false;
    TraceLog(LOG_WARNING, "ASSETS: No TTF font found, using raylib's default font");
}

const Font& AssetManager::GetFont(FontRole role) const { return fonts_[static_cast<int>(role)]; }

void AssetManager::UnloadAll() {
    for (Sprite& sprite : sprites_) {
        if (sprite.texture.id != 0 && sprite.texture.id != missing_.texture.id) UnloadTexture(sprite.texture);
    }
    sprites_.clear();
    if (missing_.texture.id != 0) UnloadTexture(missing_.texture);
    missing_ = Sprite{};

    for (int i = 0; i < 2; ++i) {
        if (ownsFont_[i]) UnloadFont(fonts_[i]);
        ownsFont_[i] = false;
        fonts_[i] = Font{};
    }
}

}  // namespace elymon
