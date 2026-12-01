#include "render/TerrainRenderer.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "rlgl.h"
#include "world/Terrain.h"

namespace elymon {

namespace {

// Ground shader. The terrain texture holds, per sample: R = water depth (+ inside water),
// G = distance inside the playable forest, B = trail distance (- on a trail), A = grove density.
// Every boundary is an anti-aliased step on a distance field, so shapes read as clean vector
// fills with soft edges, never blurry gradients (ART_DIRECTION: 2-3 tones per mass, no tiles).
constexpr const char* kGroundFs = R"(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;   // R water depth, G world-border distance, B trail distance, A density
uniform sampler2D weightsA;   // region weights: centre, north, west, east
uniform sampler2D weightsB;   // region weights: south-east, south-west; B = shift front (wipe)
uniform float assignOld[6];   // biome shown by each region before / after a shift (Phase 4A rotation)
uniform float assignNew[6];
uniform float shiftT;         // < 0: no shift in progress
uniform vec2 grid;
uniform float cell;
uniform float time;
uniform vec3 cMeadowLight;
uniform vec3 cMeadow;
uniform vec3 cMeadowDark;
uniform vec3 cGrove;
uniform vec3 cDirt;
uniform vec3 cDirtDark;
uniform vec3 cShore;
uniform vec3 cWaterShallow;
uniform vec3 cWaterMid;
uniform vec3 cWaterDeep;
uniform vec3 cFoam;
uniform vec3 cFrontier;
out vec4 finalColor;

float hash(vec2 p) {
    p = fract(mod(p, 512.0) * vec2(0.12334, 0.45621) * 7.0);
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}
vec2 hash2(vec2 p) {
    p = mod(p, 512.0);
    return fract(sin(vec2(dot(p, vec2(127.1, 311.7)), dot(p, vec2(269.5, 183.3)))) * 43758.5453);
}
float vnoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), u.x), mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), u.x), u.y);
}
float fbm(vec2 p) {
    float s = 0.0;
    float a = 0.5;
    for (int i = 0; i < 3; ++i) {
        s += a * vnoise(p);
        p = p * 2.03 + 17.1;
        a *= 0.5;
    }
    return s / 0.875;
}
// 1 where d > 0, with a one-pixel soft edge.
float aa(float d) {
    float w = max(fwidth(d), 1e-4);
    return clamp(0.5 + d / w, 0.0, 1.0);
}
// Cells: x = distance to the nearest point, y = distance to the cell border, z = cell id.
vec3 voronoi(vec2 x) {
    vec2 n = floor(x);
    vec2 f = fract(x);
    float f1 = 8.0;
    float f2 = 8.0;
    float id = 0.0;
    for (int j = -1; j <= 1; ++j) {
        for (int i = -1; i <= 1; ++i) {
            vec2 g = vec2(float(i), float(j));
            vec2 r = g + hash2(n + g) - f;
            float d = dot(r, r);
            if (d < f1) { f2 = f1; f1 = d; id = hash(n + g); } else if (d < f2) { f2 = d; }
        }
    }
    return vec3(sqrt(f1), sqrt(f2) - sqrt(f1), id);
}
// Rounded masses lit from the top-left (forest canopy or boulders): base, shade, light, cap.
vec3 masses(vec2 p, float size, vec3 base, vec3 gap, vec3 cap, float capAmount) {
    vec2 g = p / size;
    vec2 i = floor(g);
    vec2 f = fract(g);
    float best = -1.0;
    vec2 off = vec2(0.0);
    float rr = 0.5;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            vec2 o = vec2(float(x), float(y));
            vec2 c = o + vec2(hash(i + o), hash(i + o + 7.3)) * 0.8 + 0.1;
            float r = 0.62 + 0.28 * hash(i + o + 3.1);
            float h = r - length(f - c);
            if (h > best) { best = h; off = f - c; rr = r; }
        }
    }
    vec3 m = mix(base * 0.68, base, aa((rr * 0.84 - length(off + vec2(0.10, 0.13) * rr)) * size));
    m = mix(m, base * 1.32, aa((rr * 0.28 - length(off + vec2(0.34, 0.38) * rr)) * size) * 0.75);
    m = mix(m, cap, aa((rr * 0.46 - length(off + vec2(0.24, 0.28) * rr)) * size) * capAmount);
    return mix(gap, m, aa(best * size - 3.0));
}

vec3 groundVerdant(vec2 wp, float forest, float big, float mid) {
    vec3 col = cMeadow;
    col = mix(col, cMeadowLight, aa((big - 0.57) * 220.0) * 0.8);
    col = mix(col, cMeadowDark, aa((0.41 - big) * 220.0) * 0.7);
    col = mix(col, mix(col, cMeadowLight, 0.5), aa((mid - 0.70) * 300.0) * 0.6);
    float grove = forest + (mid - 0.5) * 0.3;
    col = mix(col, cMeadowDark, aa((grove - 0.40) * 260.0) * 0.65);
    col = mix(col, cGrove, aa((grove - 0.63) * 260.0) * 0.85);
    return col;
}
vec3 groundTundra(vec2 wp, float forest, float big, float mid) {
    vec3 col = vec3(0.90, 0.94, 0.98);
    col = mix(col, vec3(0.78, 0.86, 0.94), aa((0.45 - big) * 220.0) * 0.6);
    float drift = fbm(wp / 140.0 + vec2(big * 3.0));
    col = mix(col, vec3(0.83, 0.90, 0.97), aa((drift - 0.60) * 260.0) * 0.5);
    col = mix(col, vec3(0.97, 0.99, 1.0), aa((mid - 0.68) * 260.0) * 0.6);
    col = mix(col, vec3(0.70, 0.78, 0.82), aa((forest + (mid - 0.5) * 0.3 - 0.62) * 260.0) * 0.42);
    float sp = hash(floor(wp / 7.0));
    col += step(0.994, sp) * 0.22 * (0.5 + 0.5 * sin(time * 3.0 + sp * 50.0));
    return col;
}
vec3 groundShadow(vec2 wp, float forest, float big, float mid) {
    vec3 col = vec3(0.17, 0.19, 0.24);
    col = mix(col, vec3(0.24, 0.20, 0.31), aa((big - 0.55) * 220.0) * 0.8);
    col = mix(col, vec3(0.19, 0.27, 0.24), aa((mid - 0.62) * 260.0) * 0.7);
    col *= mix(1.0, 0.82, aa((forest - 0.55) * 200.0));
    vec2 cp = floor(wp / 26.0);
    float h = hash(cp + 3.7);
    if (h > 0.982) {
        float d = length(wp - (cp + 0.5) * 26.0);
        col += vec3(0.25, 0.75, 0.70) * (1.0 - smoothstep(1.0, 4.5, d)) * (0.6 + 0.4 * sin(time * 2.0 + h * 40.0));
    }
    return col;
}
vec3 groundDunes(vec2 wp, float forest, float big, float mid) {
    vec3 sand = vec3(0.90, 0.76, 0.50);
    vec3 dark = vec3(0.80, 0.63, 0.39);
    vec3 light = vec3(0.97, 0.86, 0.63);
    float slope = (big - fbm((wp + vec2(90.0, 90.0)) / 760.0 + 11.0)) * 8.0;
    vec3 col = mix(sand, light, aa(slope * 60.0) * 0.7);
    col = mix(col, dark, aa(-slope * 60.0 - 6.0) * 0.6);
    float rip = sin(dot(wp, vec2(0.052, 0.020)) + fbm(wp / 120.0) * 7.0);
    col = mix(col, dark, smoothstep(0.82, 0.97, rip) * 0.32);
    float flats = aa((forest + (mid - 0.5) * 0.3 - 0.76) * 200.0);
    if (flats > 0.001) {
        vec3 v = voronoi(wp / 42.0);
        vec3 earth = mix(vec3(0.84, 0.66, 0.44), vec3(0.80, 0.61, 0.40), v.z);
        earth = mix(vec3(0.62, 0.44, 0.28), earth, aa(v.y * 42.0 - 1.1));
        col = mix(col, earth, flats);
    }
    return col;
}
vec3 groundCoast(vec2 wp, float forest, float big, float mid) {
    vec3 col = mix(vec3(0.94, 0.88, 0.70), vec3(0.98, 0.94, 0.80), aa((big - 0.55) * 200.0) * 0.6);
    col = mix(col, vec3(0.90, 0.83, 0.64), aa((mid - 0.66) * 260.0) * 0.4);
    col = mix(col, vec3(0.66, 0.73, 0.45), aa((forest + (mid - 0.5) * 0.4 - 0.78) * 220.0) * 0.75);
    return col;
}
vec3 groundInferno(vec2 wp, float forest, float big, float mid) {
    vec3 col = vec3(0.23, 0.20, 0.21);
    col = mix(col, vec3(0.15, 0.13, 0.14), aa((0.42 - big) * 220.0) * 0.8);
    col = mix(col, vec3(0.40, 0.37, 0.37), aa((mid - 0.66) * 240.0) * 0.6);
    float hot = aa((fbm(wp / 420.0 + 5.0) - 0.56) * 200.0);
    if (hot > 0.001) {
        vec3 v = voronoi(wp / 130.0);
        float crack = 1.0 - smoothstep(0.0, 0.035, v.y);
        float pulse = 0.65 + 0.35 * sin(time * 1.3 + v.z * 20.0);
        col = mix(col, vec3(0.45, 0.12, 0.06), (1.0 - smoothstep(0.0, 0.13, v.y)) * hot * 0.45);
        col = mix(col, vec3(1.0, 0.48, 0.14) * pulse, crack * hot * 0.9);
    }
    return col;
}

void main() {
    vec2 wp = (fragTexCoord * grid - 0.5) * cell;
    vec4 t = texture(texture0, fragTexCoord);
    vec4 ra = texture(weightsA, fragTexCoord);
    vec4 rb = texture(weightsB, fragTexCoord);
    float region[6] = float[6](ra.r, ra.g, ra.b, ra.a, rb.r, rb.g);
    // Biome shift: the new layout spreads along a slow noise front (same front as the props use).
    float local = 1.0;
    if (shiftT >= 0.0) {
        float soft = 0.12;
        float front = shiftT * (1.0 + 2.0 * soft) - soft;
        local = smoothstep(0.0, 1.0, (front - rb.b + soft) / (2.0 * soft));
    }
    float bw[6] = float[6](0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
    for (int r = 0; r < 6; ++r) {
        bw[int(assignOld[r] + 0.5)] += region[r] * (1.0 - local);
        bw[int(assignNew[r] + 0.5)] += region[r] * local;
    }
    float wV = bw[0], wT = bw[1], wS = bw[2], wD = bw[3], wC = bw[4], wI = bw[5];
    float sum = max(wV + wT + wS + wD + wC + wI, 1e-3);
    wV /= sum; wT /= sum; wS /= sum; wD /= sum; wC /= sum; wI /= sum;
    float water = t.r;
    float edge = t.g;
    float path = t.b;
    float forest = t.a;
    float wob = (fbm(wp / 95.0) - 0.5) * 16.0;   // organic wobble of every outline
    float big = fbm(wp / 760.0 + 11.0);
    float mid = fbm(wp / 210.0 + 3.1);

    // Ground of each biome, blended across the transitions.
    vec3 col = vec3(0.0);
    if (wV > 0.003) col += groundVerdant(wp, forest, big, mid) * wV;
    if (wT > 0.003) col += groundTundra(wp, forest, big, mid) * wT;
    if (wS > 0.003) col += groundShadow(wp, forest, big, mid) * wS;
    if (wD > 0.003) col += groundDunes(wp, forest, big, mid) * wD;
    if (wC > 0.003) col += groundCoast(wp, forest, big, mid) * wC;
    if (wI > 0.003) col += groundInferno(wp, forest, big, mid) * wI;

    // Trails: dark worn rim, lighter packed middle with a few speckles (colours per biome).
    float pd = path + wob * 0.55;
    if (pd < 20.0) {
        vec3 pathLight = cDirt * wV + vec3(0.74, 0.80, 0.88) * wT + vec3(0.36, 0.29, 0.28) * wS + vec3(0.82, 0.66, 0.42) * wD +
                         vec3(0.86, 0.76, 0.56) * wC + vec3(0.42, 0.38, 0.36) * wI;
        vec3 pathRim = cDirtDark * wV + vec3(0.60, 0.68, 0.78) * wT + vec3(0.24, 0.19, 0.19) * wS + vec3(0.66, 0.50, 0.30) * wD +
                       vec3(0.72, 0.62, 0.44) * wC + vec3(0.28, 0.25, 0.24) * wI;
        vec3 dirt = mix(pathLight, pathRim, aa((fbm(wp / 16.0) - 0.70) * 260.0) * 0.35);
        dirt = mix(pathRim, dirt, aa(-(pd + 6.0)));
        col = mix(col, mix(col, pathLight, 0.22), aa(-(pd - 13.0)));
        col = mix(col, dirt, aa(-pd));
    }

    // Shores and liquids. Each biome has its own: water, ice, swamp, sea, lava.
    float wd = water + wob * 0.8;
    float wWater = wV + wD;
    if (wd > -30.0) {
        vec3 shore = cShore * wV + vec3(0.88, 0.93, 0.98) * wT + vec3(0.27, 0.24, 0.24) * wS + vec3(0.84, 0.72, 0.50) * wD +
                     vec3(0.90, 0.82, 0.64) * wC + vec3(0.16, 0.10, 0.09) * wI;
        col = mix(col, shore, aa(wd + 24.0));
        col = mix(col, shore * mix(0.84, 0.95, wT), aa(wd + 8.0));

        vec3 liquid = vec3(0.0);
        vec3 rim = vec3(0.0);
        if (wWater > 0.003) {
            vec3 wc = cWaterShallow;
            wc = mix(wc, cWaterMid, aa(wd - 22.0));
            float deepWob = (fbm(wp / 170.0 + vec2(time * 0.015, 0.0)) - 0.5) * 26.0;
            wc = mix(wc, cWaterDeep, aa(wd - 68.0 + deepWob));
            float lines = abs(fbm(wp / 52.0 + vec2(time * 0.16, time * 0.09)) - 0.5);
            wc = mix(wc, cFoam, (1.0 - smoothstep(0.0, 0.03, lines)) * 0.20 * clamp(wd / 40.0, 0.0, 1.0));
            float ring = fract((wd - time * 7.0) / 28.0);
            wc = mix(wc, cFoam, (1.0 - smoothstep(0.0, 0.10, abs(ring - 0.5))) * (1.0 - clamp(wd / 55.0, 0.0, 1.0)) * 0.30);
            float foamEdge = 4.5 + 2.5 * sin(time * 1.6 + wp.x * 0.031 + wp.y * 0.023);
            wc = mix(wc, cFoam, (aa(wd) - aa(wd - foamEdge)) * 0.92);
            liquid += wc * wWater;
            rim += cWaterDeep * 0.55 * wWater;
        }
        if (wT > 0.003) {
            vec3 ice = mix(vec3(0.82, 0.93, 0.98), vec3(0.62, 0.82, 0.92), aa(wd - 46.0));
            ice = mix(ice, vec3(0.52, 0.74, 0.88), aa(wd - 120.0) * 0.6);
            vec3 v = voronoi(wp / 70.0);
            ice = mix(ice, vec3(0.97, 0.99, 1.0), (1.0 - smoothstep(0.0, 0.035, v.y)) * 0.8);
            float glint = abs(fbm(wp / 90.0 + vec2(time * 0.02, 0.0)) - 0.5);
            ice = mix(ice, vec3(1.0), (1.0 - smoothstep(0.0, 0.02, glint)) * 0.35);
            ice = mix(ice, vec3(0.94, 0.97, 1.0), 1.0 - aa(wd - 9.0));
            liquid += ice * wT;
            rim += vec3(0.50, 0.66, 0.80) * wT;
        }
        if (wS > 0.003) {
            vec3 sw = mix(vec3(0.33, 0.42, 0.36), vec3(0.20, 0.29, 0.27), aa(wd - 26.0));
            sw = mix(sw, vec3(0.13, 0.19, 0.19), aa(wd - 72.0));
            sw = mix(sw, vec3(0.40, 0.52, 0.34), aa((fbm(wp / 40.0 + vec2(time * 0.01, 0.0)) - 0.66) * 240.0) * 0.7);
            float ring = fract((wd - time * 3.0) / 34.0);
            sw = mix(sw, vec3(0.50, 0.60, 0.52), (1.0 - smoothstep(0.0, 0.08, abs(ring - 0.5))) * (1.0 - clamp(wd / 50.0, 0.0, 1.0)) * 0.25);
            liquid += sw * wS;
            rim += vec3(0.08, 0.10, 0.10) * wS;
        }
        if (wC > 0.003) {
            vec3 sea = vec3(0.43, 0.88, 0.84);
            sea = mix(sea, vec3(0.19, 0.70, 0.81), aa(wd - 30.0));
            sea = mix(sea, vec3(0.09, 0.40, 0.68), aa(wd - 110.0 + (fbm(wp / 220.0 + vec2(time * 0.01)) - 0.5) * 40.0));
            sea = mix(sea, vec3(0.07, 0.26, 0.52), aa(wd - 340.0));
            float lines = abs(fbm(wp / 60.0 + vec2(time * 0.12, time * 0.07)) - 0.5);
            sea = mix(sea, vec3(1.0), (1.0 - smoothstep(0.0, 0.025, lines)) * 0.18 * clamp(wd / 40.0, 0.0, 1.0));
            // Waves roll in towards the beach and break into foam.
            float wave = fract(wd / 70.0 + time * 0.16 + (fbm(wp / 300.0) - 0.5) * 0.6);
            float crest = (1.0 - smoothstep(0.0, 0.07, wave)) * (1.0 - clamp(wd / 190.0, 0.0, 1.0));
            sea = mix(sea, cFoam, crest * 0.75);
            float foamEdge = 6.0 + 4.0 * sin(time * 1.2 + wp.x * 0.02 + wp.y * 0.017);
            sea = mix(sea, cFoam, (aa(wd) - aa(wd - foamEdge)) * 0.95);
            liquid += sea * wC;
            rim += vec3(0.10, 0.42, 0.50) * wC;
        }
        if (wI > 0.003) {
            float flow = fbm(wp / 60.0 + vec2(time * 0.05, time * 0.03));
            vec3 lava = mix(vec3(1.0, 0.82, 0.32), vec3(1.0, 0.46, 0.10), aa((flow - 0.45) * 220.0));
            lava = mix(lava, vec3(0.24, 0.08, 0.06), aa((flow - 0.62) * 220.0) * aa(wd - 18.0));
            lava *= 0.85 + 0.15 * sin(time * 2.0 + flow * 12.0);
            lava = mix(lava, vec3(1.0, 0.70, 0.30), 1.0 - aa(wd - 7.0));
            liquid += lava * wI;
            rim += vec3(0.30, 0.06, 0.04) * wI;
        }
        col = mix(col, liquid, aa(wd));
        col = mix(col, rim, (aa(wd + 2.4) - aa(wd)) * 0.75);
    }

    // The natural world border: snowy ridge, dark canopy, sandstone cliffs, basalt; the sea is
    // its own border on the coast. Darker towards the map edge.
    float e = edge + wob * 1.6;
    if (e < 60.0) {
        vec3 border = vec3(0.0);
        border += masses(wp, 120.0, mix(cGrove, cMeadowDark, 0.25) * 0.9, cFrontier * 0.6, vec3(0.0), 0.0) * (wV + wS * 0.0);
        border += masses(wp, 140.0, vec3(0.56, 0.61, 0.69), vec3(0.32, 0.36, 0.44), vec3(0.95, 0.97, 1.0), 0.9) * wT;
        border += masses(wp, 120.0, vec3(0.22, 0.20, 0.30), vec3(0.08, 0.07, 0.12), vec3(0.0), 0.0) * wS;
        border += masses(wp, 150.0, vec3(0.82, 0.58, 0.36), vec3(0.52, 0.34, 0.20), vec3(0.98, 0.86, 0.62), 0.5) * wD;
        border += masses(wp, 140.0, vec3(0.52, 0.58, 0.64), vec3(0.28, 0.32, 0.38), vec3(0.0), 0.0) * wC;
        border += masses(wp, 140.0, vec3(0.22, 0.19, 0.20), vec3(0.42, 0.12, 0.05), vec3(0.0), 0.0) * wI;
        border *= mix(1.0, 0.72, clamp(-e / 900.0, 0.0, 1.0));
        float seaBorder = aa(wd) * wC;
        col = mix(col, mix(col, border * 0.8, 0.6), aa(-(e - 60.0)) * 0.5 * (1.0 - seaBorder));
        col = mix(col, border, aa(-e) * (1.0 - seaBorder));
    }
    // A soft glimmer runs along the shift front while the world changes.
    if (shiftT >= 0.0 && shiftT < 1.0) {
        float band = 1.0 - clamp(abs(local - 0.5) * 2.0, 0.0, 1.0);
        col += vec3(1.0, 0.96, 0.86) * pow(band, 4.0) * 0.16;
    }
    finalColor = vec4(col, 1.0) * fragColor;
}
)";

void SetColor(const Shader& s, const char* name, Color c) {
    const float v[3] = {c.r / 255.0f, c.g / 255.0f, c.b / 255.0f};
    SetShaderValue(s, GetShaderLocation(s, name), v, SHADER_UNIFORM_VEC3);
}

}  // namespace

TerrainRenderer::~TerrainRenderer() { Unload(); }

void TerrainRenderer::Unload() {
    if (!IsWindowReady()) return;
    if (grid_.id != 0) UnloadTexture(grid_);
    if (weightsA_.id != 0) UnloadTexture(weightsA_);
    if (weightsB_.id != 0) UnloadTexture(weightsB_);
    weightsA_ = {};
    weightsB_ = {};
    if (ready_ && shader_.id != 0 && shader_.id != rlGetShaderIdDefault()) UnloadShader(shader_);
    grid_ = {};
    shader_ = {};
    ready_ = false;
}

void TerrainRenderer::Init(const Terrain& terrain, const TerrainConfig& config) {
    Unload();
    if (!terrain.Valid() || !IsWindowReady()) return;
    cols_ = terrain.Columns();
    rows_ = terrain.Rows();
    cell_ = terrain.CellSize();

    std::vector<float> pixels(static_cast<std::size_t>(cols_) * static_cast<std::size_t>(rows_) * 4u);
    for (std::size_t i = 0; i < static_cast<std::size_t>(cols_ * rows_); ++i) {
        pixels[i * 4 + 0] = terrain.WaterGrid()[i];
        pixels[i * 4 + 1] = terrain.EdgeGrid()[i];
        pixels[i * 4 + 2] = terrain.PathGrid()[i];
        pixels[i * 4 + 3] = terrain.ForestGrid()[i];
    }
    Image image{};
    image.data = pixels.data();
    image.width = cols_;
    image.height = rows_;
    image.mipmaps = 1;
    image.format = PIXELFORMAT_UNCOMPRESSED_R32G32B32A32;
    grid_ = LoadTextureFromImage(image);  // copies the data to the GPU
    if (grid_.id == 0) return;
    SetTextureFilter(grid_, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(grid_, TEXTURE_WRAP_CLAMP);

    // Phase 4A-2: biome weights, 8 bits each (two textures, six biomes).
    std::vector<unsigned char> wa(static_cast<std::size_t>(cols_ * rows_) * 4u, 0), wb(wa.size(), 0);
    for (std::size_t i = 0; i < static_cast<std::size_t>(cols_ * rows_); ++i) {
        auto byte = [](float w) { return static_cast<unsigned char>(std::clamp(w, 0.0f, 1.0f) * 255.0f + 0.5f); };
        wa[i * 4 + 0] = byte(terrain.RegionGrid(0)[i]);
        wa[i * 4 + 1] = byte(terrain.RegionGrid(1)[i]);
        wa[i * 4 + 2] = byte(terrain.RegionGrid(2)[i]);
        wa[i * 4 + 3] = byte(terrain.RegionGrid(3)[i]);
        wb[i * 4 + 0] = byte(terrain.RegionGrid(4)[i]);
        wb[i * 4 + 1] = byte(terrain.RegionGrid(5)[i]);
        wb[i * 4 + 2] = byte(terrain.WipeGrid()[i]);
        wb[i * 4 + 3] = 255;
    }
    for (int k = 0; k < 2; ++k) {
        Image w{};
        w.data = k == 0 ? wa.data() : wb.data();
        w.width = cols_;
        w.height = rows_;
        w.mipmaps = 1;
        w.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        Texture2D& tex = k == 0 ? weightsA_ : weightsB_;
        tex = LoadTextureFromImage(w);
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(tex, TEXTURE_WRAP_CLAMP);
    }

    shader_ = LoadShaderFromMemory(nullptr, kGroundFs);
    if (shader_.id == 0 || shader_.id == rlGetShaderIdDefault()) {
        TraceLog(LOG_WARNING, "TERRAIN: ground shader unavailable, using the flat ground colour");
        return;
    }
    const float gridSize[2] = {static_cast<float>(cols_), static_cast<float>(rows_)};
    SetShaderValue(shader_, GetShaderLocation(shader_, "grid"), gridSize, SHADER_UNIFORM_VEC2);
    SetShaderValue(shader_, GetShaderLocation(shader_, "cell"), &cell_, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, GetShaderLocation(shader_, "band"), &config.frontierBand, SHADER_UNIFORM_FLOAT);
    SetColor(shader_, "cMeadowLight", config.meadowLight);
    SetColor(shader_, "cMeadow", config.meadow);
    SetColor(shader_, "cMeadowDark", config.meadowDark);
    SetColor(shader_, "cGrove", config.groveFloor);
    SetColor(shader_, "cDirt", config.dirt);
    SetColor(shader_, "cDirtDark", config.dirtDark);
    SetColor(shader_, "cShore", config.shore);
    SetColor(shader_, "cWaterShallow", config.waterShallow);
    SetColor(shader_, "cWaterMid", config.waterMid);
    SetColor(shader_, "cWaterDeep", config.waterDeep);
    SetColor(shader_, "cFoam", config.foam);
    SetColor(shader_, "cFrontier", config.frontier);
    timeLoc_ = GetShaderLocation(shader_, "time");
    weightsALoc_ = GetShaderLocation(shader_, "weightsA");
    assignOldLoc_ = GetShaderLocation(shader_, "assignOld");
    assignNewLoc_ = GetShaderLocation(shader_, "assignNew");
    shiftLoc_ = GetShaderLocation(shader_, "shiftT");
    terrain_ = &terrain;
    weightsBLoc_ = GetShaderLocation(shader_, "weightsB");
    ready_ = true;
    TraceLog(LOG_INFO, "TERRAIN: ground grid %dx%d uploaded (%.1f MB)", cols_, rows_,
             static_cast<double>(pixels.size() * sizeof(float)) / (1024.0 * 1024.0));
}

void TerrainRenderer::Draw(Rectangle worldArea, float time) const { DrawRegion(worldArea, worldArea, time); }

void TerrainRenderer::DrawRegion(Rectangle worldSource, Rectangle dest, float time, const BiomeAssignment* preview) const {
    if (!ready_) return;
    // Texel coordinates: sample (i, j) sits at world (i, j) * cell, i.e. texel centre i + 0.5.
    const Rectangle src{worldSource.x / cell_ + 0.5f, worldSource.y / cell_ + 0.5f, worldSource.width / cell_,
                        worldSource.height / cell_};
    const float t = std::fmod(time, 3600.0f);
    BeginShaderMode(shader_);
    SetShaderValue(shader_, timeLoc_, &t, SHADER_UNIFORM_FLOAT);
    SetShaderValueTexture(shader_, weightsALoc_, weightsA_);
    SetShaderValueTexture(shader_, weightsBLoc_, weightsB_);
    // Which biome each region shows (a Graphics Preview card may ask for another layout).
    float oldA[6], newA[6];
    const BiomeAssignment& o = preview != nullptr ? *preview : terrain_->PreviousAssignment();
    const BiomeAssignment& n = preview != nullptr ? *preview : terrain_->Assignment();
    for (int r = 0; r < 6; ++r) {
        oldA[r] = static_cast<float>(static_cast<int>(o[static_cast<std::size_t>(r)]));
        newA[r] = static_cast<float>(static_cast<int>(n[static_cast<std::size_t>(r)]));
    }
    const float shift = preview == nullptr && terrain_->Shifting() ? terrain_->ShiftProgress() : -1.0f;
    SetShaderValueV(shader_, assignOldLoc_, oldA, SHADER_UNIFORM_FLOAT, 6);
    SetShaderValueV(shader_, assignNewLoc_, newA, SHADER_UNIFORM_FLOAT, 6);
    SetShaderValue(shader_, shiftLoc_, &shift, SHADER_UNIFORM_FLOAT);
    DrawTexturePro(grid_, src, dest, {0.0f, 0.0f}, 0.0f, WHITE);
    EndShaderMode();
}

}  // namespace elymon
