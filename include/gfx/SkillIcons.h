#pragma once

#include <string>

namespace elymon {

class AssetManager;
class PetDatabase;

// Hand-authored skill icons (Phase 3.5H-C).
//
// An icon is two SVG files composited at load time and baked into one texture under the
// usual sprite id "icons/skills/<skill id>":
//   assets/svg/icons/plates/<element>_<shape>.svg  background plate, shape by slot:
//                                                   "square" (Q/E/F/R), "round" (Passive),
//                                                   "basic" (Basic attack)
//   assets/svg/icons/skills/<skill id>.svg          the illustration (uses data-layer groups)
// Both use a 128 x 128 viewBox. Skills without an SVG keep the procedural icon from
// RegisterPetArt, so this must run first (the first registration of an id wins).
void RegisterSkillIcons(AssetManager& assets, const PetDatabase& pets, const std::string& assetRoot);

// True when the icon was loaded from SVG (fills its whole texture, no transparent margin).
bool IsAuthoredSkillIcon(const std::string& skillId);

// Shape of the plate / HUD frame for a skill slot name ("Basic", "Passive", "Q"...).
enum class SkillIconShape { Square, Round, Basic };
SkillIconShape SkillIconShapeForSlot(const std::string& slot);

}  // namespace elymon
