#pragma once

#include "raylib.h"

// Shared colors of the ELYMON cartoon-vector style: bright fills, thick dark outlines.
namespace elymon::palette {

// One ink for every character, creature, item and UI icon (docs/ART_DIRECTION.md).
inline constexpr Color kInk{43, 33, 30, 255};
// Ground shadows are a deep forest tint, never pure black.
inline constexpr Color kShadowTint{14, 34, 20, 255};
// Pets are drawn larger than their collision circle so faces read at gameplay zoom.
inline constexpr float kPetVisualScale = 1.3f;

// Foliage
inline constexpr Color kLeafOutline{44, 84, 30, 255};
inline constexpr Color kTreeFill[3] = {{138, 203, 59, 255}, {126, 194, 58, 255}, {148, 207, 69, 255}};
inline constexpr Color kTreeInner[3] = {{116, 178, 49, 255}, {106, 170, 48, 255}, {124, 184, 56, 255}};
inline constexpr Color kTreeVein{88, 146, 38, 255};
inline constexpr Color kTreeCenter{176, 223, 102, 255};

inline constexpr Color kBushOutline{40, 78, 26, 255};
inline constexpr Color kBushFill[3] = {{80, 143, 48, 255}, {72, 134, 46, 255}, {88, 150, 52, 255}};
inline constexpr Color kBushInner[3] = {{96, 160, 58, 255}, {88, 152, 56, 255}, {104, 168, 62, 255}};
inline constexpr Color kBushCenter{186, 226, 124, 255};

inline constexpr Color kGrass[3] = {{96, 154, 63, 255}, {88, 146, 58, 255}, {106, 162, 70, 255}};

// Wood and stone
inline constexpr Color kTrunkOutline{60, 40, 22, 255};
inline constexpr Color kTrunkFill{124, 84, 50, 255};
inline constexpr Color kTrunkRing{142, 99, 64, 255};
inline constexpr Color kTrunkCore{108, 72, 41, 255};

inline constexpr Color kRockOutline{60, 64, 72, 255};
inline constexpr Color kRockFill[3] = {{141, 147, 155, 255}, {133, 139, 150, 255}, {148, 150, 152, 255}};
inline constexpr Color kRockLight[3] = {{164, 170, 177, 255}, {157, 163, 173, 255}, {170, 172, 173, 255}};
inline constexpr Color kRockHighlight{192, 197, 203, 255};
inline constexpr Color kRockSpeckle{116, 122, 131, 255};

// Flowers
inline constexpr Color kFlowerOutline{52, 82, 36, 255};
inline constexpr Color kFlowerPetal[3] = {{250, 248, 236, 255}, {255, 222, 92, 255}, {246, 164, 196, 255}};
inline constexpr Color kFlowerCenter[3] = {{255, 204, 64, 255}, {232, 128, 40, 255}, {255, 236, 140, 255}};

// Player
inline constexpr Color kCharacterOutline{42, 31, 23, 255};
inline constexpr Color kSkin{244, 207, 152, 255};
inline constexpr Color kSkinLight{250, 224, 182, 255};
inline constexpr Color kHair{107, 68, 41, 255};
inline constexpr Color kHairLight{138, 92, 56, 255};
inline constexpr Color kEye{42, 31, 23, 255};
inline constexpr Color kSprout{124, 196, 67, 255};
inline constexpr Color kCheek{240, 170, 140, 255};

// Elements (GAME_DESIGN.md section 10)
inline constexpr Color kFire{255, 122, 48, 255};
inline constexpr Color kIce{132, 224, 255, 255};
inline constexpr Color kWater{58, 140, 255, 255};
inline constexpr Color kEarth{176, 128, 78, 255};
inline constexpr Color kLightning{255, 214, 58, 255};
inline constexpr Color kPoison{166, 96, 224, 255};

}  // namespace elymon::palette
