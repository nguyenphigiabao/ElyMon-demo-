#pragma once

#include <vector>

#include "raylib.h"

// Vector-shape helpers used by the procedural art and the UI.
namespace elymon::gfx {

// Rounded star: `points` tips, radius varies smoothly between inner and outer.
// sharpness > 1 makes the tips narrower; rotation (radians) points the first tip.
std::vector<Vector2> MakeStar(Vector2 center, int points, float outerRadius, float innerRadius, float rotation,
                              float sharpness, int samples = 180);

// Slightly irregular round shape (rocks, pebbles).
std::vector<Vector2> MakeBlob(Vector2 center, float radius, float wobble, float phaseA, float phaseB,
                              int samples = 96);

// Pointed leaf / grass blade starting at `base` and pointing along `angle`.
std::vector<Vector2> MakeLeaf(Vector2 base, float angle, float length, float width, int samplesPerSide = 14);

// Pushes every point away from `center` by `amount` (used to build outlines).
std::vector<Vector2> Inflate(const std::vector<Vector2>& polygon, Vector2 center, float amount);

Vector2 Centroid(const std::vector<Vector2>& polygon);

// Ellipse outline (radians rotation), `samples` points.
std::vector<Vector2> MakeEllipse(Vector2 center, float rx, float ry, float rotation = 0.0f, int samples = 64);
// Chaikin corner cutting: turns a rough polygon into a smooth rounded one.
std::vector<Vector2> SmoothClosed(const std::vector<Vector2>& polygon, int iterations = 3);
// Moves every vertex along its outward normal: constant-width outlines for any smooth shape.
std::vector<Vector2> OffsetPolygon(const std::vector<Vector2>& polygon, float amount);
// Scales a polygon about `pivot` (used for cel-shading: a shrunk copy shifted towards the light).
std::vector<Vector2> ScaleAbout(const std::vector<Vector2>& polygon, Vector2 pivot, float factor);
std::vector<Vector2> Translate(const std::vector<Vector2>& polygon, Vector2 offset);

// Draws a triangle regardless of vertex winding.
void FillTriangle(Vector2 a, Vector2 b, Vector2 c, Color color);
// Fills a polygon that is star-shaped around `center`.
void FillFan(Vector2 center, const std::vector<Vector2>& ring, Color color);
// One continuous capsule, split vertically into HP and shield colors.
void FillSplitCapsule(Rectangle bounds, float splitX, Color left, Color right);
void FillCircleOutlined(Vector2 center, float radius, float outline, Color fill, Color outlineColor);

Color Mix(Color a, Color b, float t);
Color Shade(Color c, float factor);  // multiplies RGB, keeps alpha
Color WithAlpha(Color c, float alpha);
// ELYMON cel-shading tones (docs/ART_DIRECTION.md): shadows lean cool, lights lean warm.
Color ShadowTone(Color c, float amount = 1.0f);
Color LightTone(Color c, float amount = 1.0f);

}  // namespace elymon::gfx
