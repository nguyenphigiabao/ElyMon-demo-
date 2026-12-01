#pragma once

#include <string>
#include <vector>

#include "raylib.h"

// SvgLite: loads the small SVG subset used by ELYMON's hand-authored vector art and
// rasterises it into a baked sprite (Phase 3.5H).
//
// Supported: <svg viewBox data-pivot data-units>, <path d>, <circle>, <ellipse>, <polygon>,
// <g>, <defs> + <use href="#id">, transform (translate/scale/rotate/matrix), fill, stroke,
// stroke-width, opacity, fill-opacity. Path commands M L H V C S Q T Z (absolute and relative).
//
// Cel-shading convention: every element inside a <g clip-path="..."> is drawn "source-atop",
// i.e. only where the part already has colour. The files stay valid SVG (the clipPath points
// at the part silhouette), so they render the same in a browser or Inkscape.
// Layers (Phase 3.5H-C): a <g data-layer="name"> is rasterised into its own transparent
// target and composited over the layers below it, so "source-atop" shading inside it only
// sees that layer's own silhouette (e.g. a fireball's shading never spills onto its tail).
// Elements outside any data-layer group form layers of their own, in document order.
// Layers need RasterizeToImage(); Rasterize() draws everything into one target.
// Not supported: arcs (A), holes/even-odd fills, gradients, text.
namespace elymon::svg {

struct Shape {
    std::vector<std::vector<Vector2>> subpaths;  // flattened, in SVG user units
    std::vector<bool> closed;
    Color fill{0, 0, 0, 0};
    Color stroke{0, 0, 0, 0};
    float strokeWidth = 0.0f;  // already scaled by the element transform
    bool clipped = false;      // draw source-atop
    int layer = 0;             // compositing layer, increasing in document order
};

struct Document {
    bool ok = false;
    std::string error;
    Rectangle viewBox{0.0f, 0.0f, 100.0f, 100.0f};
    Vector2 pivot{0.0f, 0.0f};  // data-pivot, in user units (default: viewBox centre)
    float unitsPerWorld = 4.0f; // data-units: SVG units per world unit at the art radius
    std::vector<Shape> shapes;
    int layerCount = 1;
};

Document Parse(const std::string& text);
Document Load(const std::string& path);

// Draws the document into the current render target. `origin` is where the viewBox's
// top-left lands (pixels) and `pixelsPerUnit` the scale. Requires an active BeginTextureMode.
// `layer` < 0 draws every shape; otherwise only that layer.
void Rasterize(const Document& doc, Vector2 origin, float pixelsPerUnit, int layer = -1);

// Rasterises the whole viewBox into a new width x height RGBA image, compositing layers
// separately. Uses its own render targets: call it outside BeginTextureMode/BeginDrawing.
Image RasterizeToImage(const Document& doc, int width, int height);

// Triangulates a simple polygon (any winding) by ear clipping; output is a triangle list.
std::vector<Vector2> Triangulate(const std::vector<Vector2>& polygon);

}  // namespace elymon::svg
