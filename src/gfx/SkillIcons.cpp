#include "gfx/SkillIcons.h"

#include <algorithm>
#include <cctype>
#include <memory>
#include <set>
#include <utility>

#include "core/AssetManager.h"
#include "core/GameTypes.h"
#include "data/PetDatabase.h"
#include "gfx/PetArt.h"
#include "gfx/SvgLite.h"

namespace elymon {

namespace {

// Final texture size and the oversampling used before the high-quality downscale
// (SvgLite has no anti-aliasing of its own).
constexpr int kIconPixels = 384;
constexpr int kOversample = 2;

std::set<std::string>& Authored() {
    static std::set<std::string> ids;
    return ids;
}

const char* ShapeName(SkillIconShape shape) {
    switch (shape) {
        case SkillIconShape::Round: return "round";
        case SkillIconShape::Basic: return "basic";
        case SkillIconShape::Square: break;
    }
    return "square";
}

std::string Lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

}  // namespace

SkillIconShape SkillIconShapeForSlot(const std::string& slot) {
    if (slot == "Passive") return SkillIconShape::Round;
    if (slot == "Basic") return SkillIconShape::Basic;
    return SkillIconShape::Square;
}

bool IsAuthoredSkillIcon(const std::string& skillId) { return Authored().count(skillId) != 0; }

void RegisterSkillIcons(AssetManager& assets, const PetDatabase& pets, const std::string& assetRoot) {
    std::string root = assetRoot;
    if (!root.empty() && root.back() != '/') root += '/';

    for (const PetData& pet : pets.Pets()) {
        std::vector<std::string> ids{pet.basicAttack, pet.passive};
        for (const std::string& s : pet.skills) ids.push_back(s);
        for (const std::string& id : ids) {
            const SkillData* skill = id.empty() ? nullptr : pets.Skill(id);
            if (skill == nullptr || assets.Has(sprites::SkillIcon(id))) continue;
            const std::string glyphPath = root + "svg/icons/skills/" + id + ".svg";
            if (!FileExists(glyphPath.c_str())) continue;  // procedural fallback (RegisterPetArt)

            auto glyph = std::make_shared<svg::Document>(svg::Load(glyphPath));
            if (!glyph->ok) {
                TraceLog(LOG_WARNING, "SVG: %s", glyph->error.c_str());
                continue;
            }
            const std::string platePath = root + "svg/icons/plates/" + Lower(ElementName(skill->element)) + "_" +
                                          ShapeName(SkillIconShapeForSlot(skill->slot)) + ".svg";
            auto plate = std::make_shared<svg::Document>();
            if (FileExists(platePath.c_str())) {
                *plate = svg::Load(platePath);
                if (!plate->ok) TraceLog(LOG_WARNING, "SVG: %s", plate->error.c_str());
            } else {
                TraceLog(LOG_WARNING, "ICONS: no plate '%s' for skill '%s'", platePath.c_str(), id.c_str());
            }

            SpriteDefinition def;
            def.id = sprites::SkillIcon(id);
            def.baseRadius = sprites::kIconArtRadius;
            def.worldWidth = sprites::kIconArtRadius * 2.2f;  // same footprint as the procedural icons
            def.worldHeight = def.worldWidth;
            def.imageGenerator = [glyph, plate]() {
                const int big = kIconPixels * kOversample;
                Image image = plate->ok ? svg::RasterizeToImage(*plate, big, big) : GenImageColor(big, big, BLANK);
                Image art = svg::RasterizeToImage(*glyph, big, big);
                ImageDrawImage(&image, art, 0, 0, WHITE);
                UnloadImage(art);
                ImageResize(&image, kIconPixels, kIconPixels);  // filtered downscale = anti-aliasing
                return image;
            };
            assets.Register(std::move(def));
            Authored().insert(id);
            TraceLog(LOG_INFO, "ICONS: SVG skill icon '%s' registered", id.c_str());
        }
    }
}

}  // namespace elymon
