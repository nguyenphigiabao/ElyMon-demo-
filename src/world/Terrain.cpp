#include "world/Terrain.h"

#include <algorithm>
#include <cmath>
#include <random>

#include "core/MathUtils.h"
#include "world/Noise.h"

namespace elymon {

using namespace elymon::math;

namespace {

constexpr float kFar = 4096.0f;        // "no water / no path here"
constexpr float kDeepLine = 46.0f;     // water deeper than this blocks movement (collision only)
constexpr float kVerdantBlend = 280.0f;  // half width of the Verdant -> outer biome transition
constexpr float kSectorBlend = 340.0f;   // width of the transition between two outer biomes

// Angular centre of each outer biome around the spawn (radians, y points down: -pi/2 = north).
struct Sector {
    Biome biome;
    float angle;
};
constexpr Sector kSectors[] = {
    {Biome::FrozenTundra, -1.5708f},     // north
    {Biome::GoldenDunes, 0.0f},          // east
    {Biome::AzureCoast, 0.87f},          // south-east
    {Biome::InfernoHighlands, 2.44f},    // south-west
    {Biome::ShadowWoods, 3.1416f},       // west
};

float AngleDistance(float a, float b) {
    float d = std::fmod(std::fabs(a - b), kTau);
    return d > kPi ? kTau - d : d;
}

float Smooth01(float t) {
    t = Clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// Catmull-Rom spline through the control points, `steps` samples per segment.
std::vector<Vector2> Spline(const std::vector<Vector2>& pts, int steps) {
    std::vector<Vector2> out;
    if (pts.size() < 2) return pts;
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
        const Vector2 p0 = pts[i == 0 ? 0 : i - 1];
        const Vector2 p1 = pts[i];
        const Vector2 p2 = pts[i + 1];
        const Vector2 p3 = pts[std::min(i + 2, pts.size() - 1)];
        for (int s = 0; s < steps; ++s) {
            const float t = static_cast<float>(s) / static_cast<float>(steps);
            const float t2 = t * t;
            const float t3 = t2 * t;
            auto axis = [&](float a, float b, float c, float d) {
                return 0.5f * ((2.0f * b) + (-a + c) * t + (2.0f * a - 5.0f * b + 4.0f * c - d) * t2 +
                               (-a + 3.0f * b - 3.0f * c + d) * t3);
            };
            out.push_back({axis(p0.x, p1.x, p2.x, p3.x), axis(p0.y, p1.y, p2.y, p3.y)});
        }
    }
    out.push_back(pts.back());
    return out;
}

// Gentle sideways meander so lines never look mechanically smooth.
void Meander(std::vector<Vector2>& line, std::uint32_t seed, float amplitude, float wavelength) {
    if (line.size() < 3) return;
    std::vector<Vector2> moved = line;
    float along = 0.0f;
    for (std::size_t i = 1; i + 1 < line.size(); ++i) {
        along += Distance(line[i], line[i - 1]);
        const Vector2 dir = Normalize(Sub(line[i + 1], line[i - 1]));
        const Vector2 normal{-dir.y, dir.x};
        const float n = noise::Fbm(seed, along / wavelength, 3.7f, 3) * 2.0f - 1.0f;
        // Fade the meander out at both ends so the line still reaches its targets.
        const float t = static_cast<float>(i) / static_cast<float>(line.size() - 1);
        const float fade = std::min(1.0f, std::min(t, 1.0f - t) * 6.0f);
        moved[i] = Add(line[i], Scale(normal, n * amplitude * fade));
    }
    line = std::move(moved);
}

// Closest point on segment ab to p; t in 0..1.
float SegmentParam(Vector2 a, Vector2 b, Vector2 p) {
    const Vector2 ab = Sub(b, a);
    const float len2 = LengthSq(ab);
    return len2 > 1e-6f ? Clamp(Dot(Sub(p, a), ab) / len2, 0.0f, 1.0f) : 0.0f;
}

bool SegmentsIntersect(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Vector2& hit) {
    const Vector2 r = Sub(b, a);
    const Vector2 s = Sub(d, c);
    const float denom = r.x * s.y - r.y * s.x;
    if (std::fabs(denom) < 1e-6f) return false;
    const Vector2 ac = Sub(c, a);
    const float t = (ac.x * s.y - ac.y * s.x) / denom;
    const float u = (ac.x * r.y - ac.y * r.x) / denom;
    if (t < 0.0f || t > 1.0f || u < 0.0f || u > 1.0f) return false;
    hit = Add(a, Scale(r, t));
    return true;
}

}  // namespace

BiomeAssignment IdentityAssignment() {
    BiomeAssignment a{};
    for (int r = 0; r < kRegionCount; ++r) a[static_cast<std::size_t>(r)] = static_cast<Biome>(r);
    return a;
}

template <typename Fn>
void Terrain::ForEachIn(Rectangle area, Fn&& fn) {
    const int x0 = std::max(0, static_cast<int>(std::floor(area.x / cell_)));
    const int y0 = std::max(0, static_cast<int>(std::floor(area.y / cell_)));
    const int x1 = std::min(cols_ - 1, static_cast<int>(std::ceil((area.x + area.width) / cell_)));
    const int y1 = std::min(rows_ - 1, static_cast<int>(std::ceil((area.y + area.height) / cell_)));
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) fn(x, y, Point(x, y));
    }
}

void Terrain::Generate(const WorldConfig& world, Vector2 spawn, Vector2 trainingCenter, float trainingRadius) {
    cfg_ = world.terrain;
    seed_ = world.seed ^ 0x4A11u;
    width_ = world.width;
    // Map size factor against the 14 400 x 14 400 world the layout was tuned on (Phase 4B: the
    // owner doubled the map area). Distances in the outer biomes and feature counts follow it;
    // feature sizes (lakes, rivers, islands) stay the same so the world gets bigger, not zoomed.
    mapScale_ = std::sqrt(std::max(1.0f, world.width * world.height)) / 14400.0f;
    height_ = world.height;
    cell_ = std::max(8.0f, cfg_.cellSize);
    cols_ = static_cast<int>(std::ceil(width_ / cell_)) + 1;
    rows_ = static_cast<int>(std::ceil(height_ / cell_)) + 1;
    const std::size_t n = static_cast<std::size_t>(cols_) * static_cast<std::size_t>(rows_);
    water_.assign(n, -kFar);
    riverWater_.assign(n, -kFar);
    edge_.assign(n, 0.0f);
    verdant_.assign(n, 0.0f);
    path_.assign(n, kFar);
    forest_.assign(n, 0.0f);
    free_.assign(n, 0.0f);
    for (auto& w : weights_) w.assign(n, 0.0f);
    biome_.assign(n, static_cast<std::uint8_t>(Biome::VerdantForest));
    lakes_.clear();
    islands_.clear();
    river_.clear();
    riverHalfWidth_.clear();
    riverParts_.clear();
    riverPartWidths_.clear();
    fords_.clear();
    sandbars_.clear();
    paths_.clear();
    landmarks_.fill(spawn);
    showcase_.clear();
    assignOld_ = assignNew_ = IdentityAssignment();  // generation reads the first layout
    shifting_ = false;
    shiftProgress_ = 1.0f;

    // Verdant Forest first, exactly as approved in 4A-1 (same seeds, same order).
    BuildBiomeField(spawn);
    BuildBorder();
    BuildRiver(spawn);
    BuildPaths(spawn, trainingCenter, trainingRadius);
    BuildLakes(spawn, trainingCenter, trainingRadius);
    verdantPaths_ = paths_.size();
    // 4A-2: the outer biomes.
    BuildTrailExtensions(spawn);
    BuildOuterWater(spawn);
    BuildFords();
    BuildForest(spawn);
    BuildFree();
    BuildShowcase(spawn);
    BuildRegionStats();
}

void Terrain::BuildRegionStats() {
    // Area and bounding box of every region (ecology counts scale with the area), and the shift front:
    // a slow noise field rescaled to 0..1 that decides where a biome shift arrives first.
    for (int r = 0; r < kRegionCount; ++r) {
        float area = 0.0f;
        float x0 = width_, y0 = height_, x1 = 0.0f, y1 = 0.0f;
        const auto& w = weights_[static_cast<std::size_t>(r)];
        for (int y = 0; y < rows_; ++y) {
            for (int x = 0; x < cols_; ++x) {
                const float v = w[static_cast<std::size_t>(y * cols_ + x)];
                if (edge_[static_cast<std::size_t>(y * cols_ + x)] > 0.0f) area += v * cell_ * cell_;
                if (v > 0.5f) {
                    x0 = std::min(x0, static_cast<float>(x) * cell_);
                    y0 = std::min(y0, static_cast<float>(y) * cell_);
                    x1 = std::max(x1, static_cast<float>(x) * cell_);
                    y1 = std::max(y1, static_cast<float>(y) * cell_);
                }
            }
        }
        regionArea_[static_cast<std::size_t>(r)] = area;
        regionBounds_[static_cast<std::size_t>(r)] = x1 > x0 ? Rectangle{x0, y0, x1 - x0, y1 - y0} : Rectangle{0.0f, 0.0f, width_, height_};
    }
    wipe_.assign(water_.size(), 0.0f);
    float lo = 1.0f, hi = 0.0f;
    for (int y = 0; y < rows_; ++y) {
        for (int x = 0; x < cols_; ++x) {
            const Vector2 p = Point(x, y);
            const float v = noise::Fbm(seed_ + 901u, p.x / 1300.0f, p.y / 1300.0f, 4);
            At(wipe_, x, y) = v;
            lo = std::min(lo, v);
            hi = std::max(hi, v);
        }
    }
    for (float& v : wipe_) v = hi > lo ? (v - lo) / (hi - lo) : 0.5f;
}

float Terrain::WeightOf(Vector2 p, Biome biome, const BiomeAssignment& a) const {
    float w = 0.0f;
    for (int r = 0; r < kRegionCount; ++r) {
        if (a[static_cast<std::size_t>(r)] == biome) w += Sample(weights_[static_cast<std::size_t>(r)], p);
    }
    return w;
}

float Terrain::BiomeWeightFor(Vector2 p, Biome biome, const BiomeAssignment& assignment) const {
    if (!Valid() || biome == Biome::Count) return biome == Biome::VerdantForest ? 1.0f : 0.0f;
    return WeightOf(p, biome, assignment);
}

float Terrain::RegionWeight(Vector2 p, int region) const {
    if (!Valid() || region < 0 || region >= kRegionCount) return region == 0 ? 1.0f : 0.0f;
    return Sample(weights_[static_cast<std::size_t>(region)], p);
}

int Terrain::RegionAt(Vector2 p) const {
    int best = 0;
    float bestWeight = -1.0f;
    for (int r = 0; r < kRegionCount; ++r) {
        const float w = RegionWeight(p, r);
        if (w > bestWeight) {
            bestWeight = w;
            best = r;
        }
    }
    return best;
}

float Terrain::LocalShift(Vector2 p) const {
    if (!shifting_) return 1.0f;
    constexpr float kSoft = 0.12f;
    const float front = shiftProgress_ * (1.0f + 2.0f * kSoft) - kSoft;
    return Smooth01((front - Wipe(p) + kSoft) / (2.0f * kSoft));
}

void Terrain::SetAssignment(const BiomeAssignment& assignment) {
    assignOld_ = assignNew_ = assignment;
    shifting_ = false;
    shiftProgress_ = 1.0f;
}

void Terrain::BeginShift(const BiomeAssignment& next) {
    assignOld_ = assignNew_;
    assignNew_ = next;
    shifting_ = true;
    shiftProgress_ = 0.0f;
}

void Terrain::EndShift() {
    assignOld_ = assignNew_;
    shifting_ = false;
    shiftProgress_ = 1.0f;
}

Vector2 Terrain::Landmark(Biome biome) const {
    for (int r = 0; r < kRegionCount; ++r) {
        if (assignNew_[static_cast<std::size_t>(r)] == biome) return landmarks_[static_cast<std::size_t>(r)];
    }
    return landmarks_[0];
}

void Terrain::BuildBiomeField(Vector2 spawn) {
    const float R = cfg_.verdantRadius;
    for (int y = 0; y < rows_; ++y) {
        for (int x = 0; x < cols_; ++x) {
            const Vector2 p = Point(x, y);
            const Vector2 d = Sub(p, spawn);
            const float angle = std::atan2(d.y, d.x);
            // Domain warp: the outline bulges and dents instead of following a circle.
            const float warp = (noise::Fbm(seed_ + 11u, p.x / 1800.0f, p.y / 1800.0f, 3) - 0.5f) * 520.0f;
            const float r = Length(d) + warp;
            const float outline = R * (1.0f + cfg_.edgeWobble * noise::Ring(seed_ + 3u, angle, 7) +
                                       0.04f * noise::Ring(seed_ + 5u, angle, 23));
            const float vsd = outline - r;
            At(verdant_, x, y) = vsd;

            // Outer biomes: the two nearest sectors, blended across a soft boundary.
            const float bend = (noise::Fbm(seed_ + 17u, p.x / 2600.0f, p.y / 2600.0f, 3) - 0.5f) * 0.9f;
            int first = 0, second = 1;
            float d1 = 1e9f, d2 = 1e9f;
            for (int s = 0; s < 5; ++s) {
                const float dist = AngleDistance(angle + bend, kSectors[s].angle);
                if (dist < d1) {
                    d2 = d1;
                    second = first;
                    d1 = dist;
                    first = s;
                } else if (dist < d2) {
                    d2 = dist;
                    second = s;
                }
            }
            const float arc = std::max(600.0f, Length(d)) * (d2 - d1) * 0.5f;  // distance to the sector border
            const float w1 = 0.5f + 0.5f * Smooth01(arc / kSectorBlend);
            const float wv = Smooth01((vsd + kVerdantBlend) / (2.0f * kVerdantBlend));
            const std::size_t i = static_cast<std::size_t>(y * cols_ + x);
            weights_[static_cast<std::size_t>(Biome::VerdantForest)][i] = wv;
            weights_[static_cast<std::size_t>(kSectors[first].biome)][i] = (1.0f - wv) * w1;
            weights_[static_cast<std::size_t>(kSectors[second].biome)][i] = (1.0f - wv) * (1.0f - w1);
            biome_[i] = static_cast<std::uint8_t>(vsd > 0.0f ? Biome::VerdantForest : kSectors[first].biome);
        }
    }
}

void Terrain::BuildBorder() {
    // The playable world ends in a natural barrier band along the map edge (mountains, cliffs,
    // dunes, deep forest or the open sea, drawn per biome by the ground shader).
    for (int y = 0; y < rows_; ++y) {
        for (int x = 0; x < cols_; ++x) {
            const Vector2 p = Point(x, y);
            const float d = std::min(std::min(p.x, p.y), std::min(width_ - p.x, height_ - p.y));
            const float band = 640.0f + (noise::Fbm(seed_ + 41u, p.x / 1500.0f, p.y / 1500.0f, 3) - 0.5f) * 600.0f;
            At(edge_, x, y) = d - band;
        }
    }
}

void Terrain::BuildRiver(Vector2 spawn) {
    std::mt19937 rng(seed_ + 101u);
    std::uniform_real_distribution<float> jitter(-1.0f, 1.0f);
    const float R = cfg_.verdantRadius;
    const float out = R + cfg_.frontierBand + 200.0f;
    auto rel = [&](float ux, float uy) {
        return Vector2{spawn.x + (ux + jitter(rng) * 0.045f) * R, spawn.y + (uy + jitter(rng) * 0.045f) * R};
    };
    // From the north-west (Frozen Tundra) round the west and south of the camp, out to the
    // south-east (Azure Coast).
    std::vector<Vector2> control;
    control.push_back(Add(spawn, Scale(FromAngle(-1.78f), out)));
    control.push_back(rel(-0.30f, -0.50f));
    control.push_back(rel(-0.46f, -0.02f));
    control.push_back(rel(-0.24f, 0.44f));
    control.push_back(rel(0.22f, 0.54f));
    control.push_back(Add(spawn, Scale(FromAngle(1.0f), out)));
    river_ = Spline(control, 22);
    Meander(river_, seed_ + 103u, 110.0f, 520.0f);

    riverHalfWidth_.resize(river_.size());
    float along = 0.0f;
    for (std::size_t i = 0; i < river_.size(); ++i) {
        if (i > 0) along += Distance(river_[i], river_[i - 1]);
        const float n = noise::Fbm(seed_ + 107u, along / 700.0f, 1.3f, 2) * 2.0f - 1.0f;
        riverHalfWidth_[i] = cfg_.riverWidth * 0.5f * (1.0f + cfg_.riverWidthVariation * n);
    }
    StampPolyline(riverWater_, river_, riverHalfWidth_, true);

    // 4A-2: the river rises from a frozen lake in the Tundra and runs out into the sea.
    std::mt19937 rng2(seed_ + 121u);
    std::uniform_real_distribution<float> side(-1.0f, 1.0f);
    const Vector2 source = Add(spawn, Scale(FromAngle(-1.66f), R + 2350.0f * mapScale_));
    const Vector2 mouth = Add(spawn, Scale(FromAngle(0.98f), R + 2300.0f * mapScale_));
    const auto extend = [&](Vector2 a, Vector2 b, Vector2 inward, float widthScale, std::uint32_t s) {
        const Vector2 mid = Add(Lerp(a, b, 0.5f), Scale(Vector2{-(b.y - a.y), b.x - a.x}, 0.12f * side(rng2)));
        std::vector<Vector2> line = Spline({Add(a, inward), a, mid, b}, 14);
        line.erase(line.begin(), line.begin() + 14);  // keep a -> b only (the first point sets the tangent)
        Meander(line, s, 70.0f, 420.0f);
        std::vector<float> widths(line.size());
        for (std::size_t i = 0; i < line.size(); ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(line.size() - 1);
            widths[i] = cfg_.riverWidth * 0.5f * widthScale * (0.85f + 0.3f * t);
        }
        StampPolyline(riverWater_, line, widths, true);
        riverParts_.push_back(std::move(line));
        riverPartWidths_.push_back(std::move(widths));
    };
    extend(source, river_.front(), Sub(source, Lerp(source, river_.front(), 1.2f)), 0.75f, seed_ + 131u);
    extend(river_.back(), mouth, Sub(river_[river_.size() - 2], river_.back()), 1.15f, seed_ + 133u);
    for (std::size_t i = 0; i < water_.size(); ++i) water_[i] = std::max(water_[i], riverWater_[i]);
}

void Terrain::BuildPaths(Vector2 spawn, Vector2 trainingCenter, float trainingRadius) {
    std::mt19937 rng(seed_ + 201u);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    const float R = cfg_.verdantRadius;
    // Trails leave the camp towards the five neighbouring biomes; BuildTrailExtensions continues
    // each one into its biome.
    const float exits[] = {-1.45f, -0.05f, 0.95f, 2.35f, 3.05f};
    for (float a : exits) {
        const float angle = a + (unit(rng) - 0.5f) * 0.25f;
        std::vector<Vector2> control;
        const Vector2 dir = FromAngle(angle);
        const Vector2 side{-dir.y, dir.x};
        control.push_back(Add(spawn, Scale(dir, 120.0f)));
        for (int k = 1; k <= 3; ++k) {
            const float d = R * (0.22f + 0.26f * static_cast<float>(k));
            const float bend = (unit(rng) - 0.5f) * 0.32f * R;
            control.push_back(Add(Add(spawn, Scale(dir, d)), Scale(side, bend)));
        }
        Vector2 end = Add(spawn, Scale(dir, R * 1.25f));
        for (float d = R * 0.5f; d < R * 1.6f; d += 32.0f) {
            const Vector2 p = Add(spawn, Scale(dir, d));
            if (Verdant(p) < 40.0f) {
                end = p;
                break;
            }
        }
        control.push_back(end);
        std::vector<Vector2> line = Spline(control, 16);
        Meander(line, seed_ + 211u + static_cast<std::uint32_t>(paths_.size()), 45.0f, 260.0f);
        // Trails bend around the Training Ground instead of running through its ring.
        if (trainingRadius > 0.0f) {
            const float keep = trainingRadius + 110.0f;
            for (Vector2& q : line) {
                const Vector2 d = Sub(q, trainingCenter);
                const float len = Length(d);
                if (len < keep && len > 1.0f) q = Add(trainingCenter, Scale(d, keep / len));
            }
        }
        paths_.push_back(std::move(line));
    }
    // The camp: a trampled clearing around the spawn where every trail starts.
    const float campRadius = 175.0f;
    ForEachIn({spawn.x - 400.0f, spawn.y - 400.0f, 800.0f, 800.0f}, [&](int x, int y, Vector2 p) {
        const Vector2 d = Sub(p, spawn);
        const float r = campRadius * (1.0f + 0.12f * noise::Ring(seed_ + 231u, std::atan2(d.y, d.x), 5));
        float& v = At(path_, x, y);
        v = std::min(v, Length(d) - r);
    });
    for (std::size_t i = 0; i < paths_.size(); ++i) {
        std::vector<float> half(paths_[i].size());
        for (std::size_t k = 0; k < half.size(); ++k) {
            const float n = noise::Fbm(seed_ + 221u + static_cast<std::uint32_t>(i), static_cast<float>(k) * 0.11f, 0.7f, 2);
            half[k] = cfg_.pathWidth * 0.5f * (0.8f + 0.4f * n);
        }
        StampPolyline(path_, paths_[i], half, false);
    }
}

void Terrain::StampBlob(Vector2 c, float radius, std::uint32_t s, float lobeAngle, bool land) {
    // Two overlapping organic blobs: kidney / pear shapes rather than circles.
    const Vector2 lobe = Add(c, Scale(FromAngle(lobeAngle), radius * 0.62f));
    const float lobeR = radius * (0.5f + 0.2f * noise::Lattice(s, 3, 7));
    const float reach = radius * 1.8f + 64.0f;
    ForEachIn({c.x - reach, c.y - reach, reach * 2.0f, reach * 2.0f}, [&](int x, int y, Vector2 p) {
        const Vector2 d1 = Sub(p, c);
        const Vector2 d2 = Sub(p, lobe);
        const float r1 = radius * (1.0f + 0.16f * noise::Ring(s, std::atan2(d1.y, d1.x), 5));
        const float r2 = lobeR * (1.0f + 0.16f * noise::Ring(s + 1u, std::atan2(d2.y, d2.x), 4));
        const float sd = std::max(r1 - Length(d1), r2 - Length(d2));
        float& w = At(water_, x, y);
        w = land ? std::min(w, -sd) : std::max(w, sd);
    });
}

void Terrain::BuildLakes(Vector2 spawn, Vector2 trainingCenter, float trainingRadius) {
    std::mt19937 rng(seed_ + 301u);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    const float R = cfg_.verdantRadius;
    for (int i = 0; i < ScaledCount(cfg_.lakeCount); ++i) {
        for (int attempt = 0; attempt < 200; ++attempt) {
            const float radius = Lerp(cfg_.lakeMinRadius, cfg_.lakeMaxRadius, unit(rng));
            // The first lake is close enough to be found in the first minutes.
            const float minD = i == 0 ? cfg_.lakeMinSpawnDistance : cfg_.lakeMinSpawnDistance + 500.0f;
            const float maxD = i == 0 ? cfg_.lakeMinSpawnDistance + 650.0f : R * 0.74f;
            const Vector2 c = Add(spawn, Scale(FromAngle(unit(rng) * kTau), Lerp(minD, maxD, unit(rng))));
            if (Verdant(c) < radius * 1.6f + 250.0f) continue;
            if (Distance(c, trainingCenter) < trainingRadius + radius * 1.6f + 220.0f) continue;
            if (DistanceToPolyline(river_, c) < radius * 1.6f + cfg_.riverWidth + 160.0f) continue;
            bool clear = true;
            for (const auto& line : paths_) clear = clear && DistanceToPolyline(line, c) > radius * 1.6f + 110.0f;
            for (const Lake& other : lakes_) clear = clear && Distance(c, other.center) > radius + other.radius * 1.6f + 700.0f;
            if (!clear) continue;

            const float lobeAngle = unit(rng) * kTau;
            const Vector2 lobe = Add(c, Scale(FromAngle(lobeAngle), radius * 0.62f));
            const float lobeR = radius * Lerp(0.5f, 0.7f, unit(rng));
            const std::uint32_t s = seed_ + 311u + static_cast<std::uint32_t>(i) * 7u;
            const float reach = radius * 1.8f + 64.0f;
            ForEachIn({c.x - reach, c.y - reach, reach * 2.0f, reach * 2.0f}, [&](int x, int y, Vector2 p) {
                const Vector2 d1 = Sub(p, c);
                const Vector2 d2 = Sub(p, lobe);
                const float r1 = radius * (1.0f + 0.16f * noise::Ring(s, std::atan2(d1.y, d1.x), 5));
                const float r2 = lobeR * (1.0f + 0.16f * noise::Ring(s + 1u, std::atan2(d2.y, d2.x), 4));
                const float sd = std::max(r1 - Length(d1), r2 - Length(d2));
                float& w = At(water_, x, y);
                w = std::max(w, sd);
            });
            lakes_.push_back({c, radius, Biome::VerdantForest});
            break;
        }
    }
    // A short trail from the camp to the first lake shore.
    if (!lakes_.empty()) {
        const Vector2 c = lakes_[0].center;
        const Vector2 dir = Normalize(Sub(c, spawn));
        Vector2 shore = c;
        for (float d = 0.0f; d < Distance(c, spawn); d += 16.0f) {
            const Vector2 p = Sub(c, Scale(dir, d));
            if (Water(p) < -30.0f) {
                shore = p;
                break;
            }
        }
        const Vector2 side{-dir.y, dir.x};
        std::vector<Vector2> control{Add(spawn, Scale(dir, 120.0f)),
                                     Add(Lerp(spawn, shore, 0.6f), Scale(side, 120.0f * (unit(rng) - 0.5f))), shore};
        std::vector<Vector2> line = Spline(control, 18);
        Meander(line, seed_ + 331u, 35.0f, 220.0f);
        std::vector<float> half(line.size(), cfg_.pathWidth * 0.42f);
        StampPolyline(path_, line, half, false);
        paths_.push_back(std::move(line));
    }
}

void Terrain::BuildTrailExtensions(Vector2 spawn) {
    // Each Verdant trail continues to a landmark deep in its biome.
    const Biome targets[] = {Biome::FrozenTundra, Biome::GoldenDunes, Biome::AzureCoast, Biome::InfernoHighlands,
                             Biome::ShadowWoods};
    const float R = cfg_.verdantRadius;
    std::mt19937 rng(seed_ + 501u);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    const std::size_t exits = std::min<std::size_t>(5, verdantPaths_);
    for (std::size_t k = 0; k < exits; ++k) {
        const std::vector<Vector2>& trail = paths_[k];
        const Vector2 end = trail.back();
        const Vector2 dir = Normalize(Sub(end, spawn));
        const Vector2 side{-dir.y, dir.x};
        // The coast landmark stays on the beach, the others well inside their biome.
        const float reach = targets[k] == Biome::AzureCoast ? R + 1050.0f * mapScale_ : R + 1750.0f * mapScale_;
        Vector2 mark = Add(spawn, Scale(dir, reach));
        mark = Add(mark, Scale(side, (unit(rng) - 0.5f) * 500.0f));
        landmarks_[static_cast<std::size_t>(targets[k])] = mark;
        const Vector2 mid = Add(Lerp(end, mark, 0.5f), Scale(side, (unit(rng) - 0.5f) * 420.0f));
        std::vector<Vector2> line = Spline({trail[trail.size() - 2], end, mid, mark}, 16);
        line.erase(line.begin(), line.begin() + 16);
        Meander(line, seed_ + 511u + static_cast<std::uint32_t>(k), 60.0f, 300.0f);
        std::vector<float> half(line.size());
        for (std::size_t i = 0; i < half.size(); ++i) {
            const float n = noise::Fbm(seed_ + 521u + static_cast<std::uint32_t>(k), static_cast<float>(i) * 0.11f, 0.7f, 2);
            half[i] = cfg_.pathWidth * 0.5f * (0.8f + 0.4f * n);
        }
        StampPolyline(path_, line, half, false);
        paths_.push_back(std::move(line));
    }
    landmarks_[static_cast<std::size_t>(Biome::VerdantForest)] = spawn;
}

void Terrain::BuildOuterWater(Vector2 spawn) {
    const float R = cfg_.verdantRadius;
    const auto seaStart = [&](float angle) { return R + 1450.0f * mapScale_ + 320.0f * noise::Ring(seed_ + 611u, angle, 6); };

    // The sea: south-east of the forest the land ends in a beach and open water.
    for (int y = 0; y < rows_; ++y) {
        for (int x = 0; x < cols_; ++x) {
            const std::size_t i = static_cast<std::size_t>(y * cols_ + x);
            const float wc = weights_[static_cast<std::size_t>(Biome::AzureCoast)][i];
            if (wc < 0.01f) continue;
            const Vector2 p = Point(x, y);
            const Vector2 d = Sub(p, spawn);
            const float sd = (Length(d) - seaStart(std::atan2(d.y, d.x))) - (1.0f - wc) * 2200.0f;
            water_[i] = std::max(water_[i], sd);
        }
    }
    std::mt19937 rng(seed_ + 601u);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    auto clearOfTrails = [&](Vector2 c, float r) {
        for (std::size_t k = verdantPaths_; k < paths_.size(); ++k) {
            if (DistanceToPolyline(paths_[k], c) < r * 1.6f + 120.0f) return false;
        }
        for (const Vector2& l : landmarks_) {
            if (Distance(l, c) < r * 1.6f + 300.0f) return false;
        }
        return true;
    };
    auto clearOfLakes = [&](Vector2 c, float r) {
        for (const Lake& other : lakes_) {
            if (Distance(c, other.center) < r + other.radius * 1.6f + 450.0f) return false;
        }
        for (const auto& part : riverParts_) {
            if (DistanceToPolyline(part, c) < r * 1.6f + 200.0f) return false;
        }
        return true;
    };

    // Islands in the sea, each tied to the beach by a shallow sandbar.
    for (int i = 0; i < ScaledCount(4); ++i) {
        for (int attempt = 0; attempt < 80; ++attempt) {
            const float angle = 0.87f + (unit(rng) - 0.5f) * 0.9f;
            const float radius = Lerp(190.0f, 320.0f, unit(rng));
            const Vector2 c = Add(spawn, Scale(FromAngle(angle), seaStart(angle) + Lerp(520.0f, 900.0f, unit(rng)) * mapScale_));
            if (Edge(c) < radius + 260.0f || BiomeWeight(c, Biome::AzureCoast) < 0.9f) continue;
            bool clear = true;
            for (const Lake& other : islands_) clear = clear && Distance(c, other.center) > radius + other.radius + 520.0f;
            if (!clear) continue;
            StampBlob(c, radius, seed_ + 621u + static_cast<std::uint32_t>(i) * 5u, unit(rng) * kTau, true);
            islands_.push_back({c, radius, Biome::AzureCoast});
            // Sandbar towards the mainland.
            const Vector2 toLand = Normalize(Sub(spawn, c));
            Vector2 shore = c;
            for (float dd = radius * 0.5f; dd < 2500.0f * mapScale_; dd += 16.0f) {
                const Vector2 p = Add(c, Scale(toLand, dd));
                if (Water(p) < -40.0f && Distance(p, c) > radius) {
                    shore = p;
                    break;
                }
            }
            sandbars_.push_back({Add(c, Scale(toLand, radius * 0.5f)), shore, 62.0f});
            break;
        }
    }
    for (const Sandbar& s : sandbars_) {
        const float reach = s.halfWidth + 140.0f;
        const Rectangle area{std::min(s.a.x, s.b.x) - reach, std::min(s.a.y, s.b.y) - reach, std::fabs(s.a.x - s.b.x) + reach * 2.0f,
                             std::fabs(s.a.y - s.b.y) + reach * 2.0f};
        ForEachIn(area, [&](int x, int y, Vector2 p) {
            const float d = Distance(p, Lerp(s.a, s.b, SegmentParam(s.a, s.b, p)));
            const float cap = cfg_.shallowDepth * 0.5f + std::max(0.0f, d - s.halfWidth * 0.55f) * 1.3f;
            float& w = At(water_, x, y);
            w = std::min(w, cap);
        });
    }

    // Pools of each biome: frozen lakes (walkable ice), swamp pools, desert oases, lava pools.
    struct PoolSet {
        Biome biome;
        int count;
        float minR, maxR, minD, maxD, spread;
    };
    const PoolSet sets[] = {
        {Biome::FrozenTundra, 2, 300.0f, 440.0f, R + 900.0f * mapScale_, R + 2200.0f * mapScale_, 0.55f},
        {Biome::ShadowWoods, 6, 140.0f, 290.0f, R + 650.0f * mapScale_, R + 2600.0f * mapScale_, 0.5f},
        {Biome::GoldenDunes, 2, 170.0f, 250.0f, R + 1000.0f * mapScale_, R + 2400.0f * mapScale_, 0.5f},
        {Biome::InfernoHighlands, 5, 150.0f, 320.0f, R + 650.0f * mapScale_, R + 2600.0f * mapScale_, 0.5f},
    };
    // The river's frozen source lake comes first.
    {
        const Vector2 c = riverParts_.empty() ? Add(spawn, {0.0f, -(R + 2350.0f * mapScale_)}) : riverParts_[0].front();
        StampBlob(c, 360.0f, seed_ + 641u, unit(rng) * kTau, false);
        lakes_.push_back({c, 360.0f, Biome::FrozenTundra});
    }
    std::uint32_t poolSeed = seed_ + 700u;
    for (const PoolSet& set : sets) {
        float centre = 0.0f;
        for (const auto& s : kSectors) {
            if (s.biome == set.biome) centre = s.angle;
        }
        int placed = set.biome == Biome::FrozenTundra ? 1 : 0;
        const int wanted = ScaledCount(set.count);
        for (int attempt = 0; attempt < 600 && placed < wanted; ++attempt) {
            const float angle = centre + (unit(rng) - 0.5f) * 2.0f * set.spread;
            const float radius = Lerp(set.minR, set.maxR, unit(rng));
            const Vector2 c = Add(spawn, Scale(FromAngle(angle), Lerp(set.minD, set.maxD, unit(rng))));
            if (Edge(c) < radius * 1.6f + 200.0f || BiomeWeight(c, set.biome) < 0.85f) continue;
            if (Water(c) > -radius * 1.6f) continue;
            if (!clearOfTrails(c, radius) || !clearOfLakes(c, radius)) continue;
            StampBlob(c, radius, poolSeed += 13u, unit(rng) * kTau, false);
            lakes_.push_back({c, radius, set.biome});
            ++placed;
        }
    }
    // Two short lava channels in the Inferno Highlands (they never cut the land in two).
    for (int k = 0; k < ScaledCount(2); ++k) {
        for (int attempt = 0; attempt < 120; ++attempt) {
            const float angle = 2.44f + (unit(rng) - 0.5f) * 0.8f;
            const Vector2 a = Add(spawn, Scale(FromAngle(angle), Lerp(R + 900.0f * mapScale_, R + 2300.0f * mapScale_, unit(rng))));
            const Vector2 dir = FromAngle(unit(rng) * kTau);
            const Vector2 b = Add(a, Scale(dir, Lerp(520.0f, 760.0f, unit(rng))));
            if (BiomeWeight(a, Biome::InfernoHighlands) < 0.9f || BiomeWeight(b, Biome::InfernoHighlands) < 0.9f) continue;
            if (Edge(a) < 300.0f || Edge(b) < 300.0f || !clearOfTrails(a, 200.0f) || !clearOfTrails(b, 200.0f)) continue;
            if (!clearOfLakes(a, 120.0f) || !clearOfLakes(b, 120.0f)) continue;
            std::vector<Vector2> line = Spline({a, Add(Lerp(a, b, 0.5f), Scale({-dir.y, dir.x}, 120.0f)), b}, 12);
            Meander(line, seed_ + 661u + static_cast<std::uint32_t>(k), 40.0f, 200.0f);
            std::vector<float> half(line.size());
            for (std::size_t i = 0; i < half.size(); ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(half.size() - 1);
                half[i] = 26.0f + 46.0f * std::sin(kPi * t);  // tapers at both ends; the middle is deep enough to block (R2)
            }
            StampPolyline(water_, line, half, true);
            lakes_.push_back({line[line.size() / 2], 90.0f, Biome::InfernoHighlands});  // a point on the channel
            break;
        }
    }
}

void Terrain::BuildFords() {
    // A ford wherever a Verdant trail crosses the river, then more if needed, spread along the river.
    auto addFord = [&](const std::vector<Vector2>& line, const std::vector<float>& widths, std::size_t index, Vector2 at,
                       bool verdant) {
        if (verdant ? Verdant(at) < 260.0f : Edge(at) < 260.0f) return;
        for (const Ford& f : fords_) {
            if (Distance(f.center, at) < 900.0f) return;
        }
        const std::size_t i = std::min(index, line.size() - 2);
        const Vector2 dir = Normalize(Sub(line[i + 1], line[i]));
        fords_.push_back({at, {-dir.y, dir.x}, widths[i]});
    };
    for (std::size_t k = 0; k < verdantPaths_; ++k) {
        const auto& line = paths_[k];
        for (std::size_t a = 0; a + 1 < line.size(); ++a) {
            for (std::size_t b = 0; b + 1 < river_.size(); ++b) {
                Vector2 hit;
                if (SegmentsIntersect(line[a], line[a + 1], river_[b], river_[b + 1], hit)) addFord(river_, riverHalfWidth_, b, hit, true);
            }
        }
    }
    for (float t : {0.35f, 0.55f, 0.75f, 0.25f, 0.85f, 0.45f, 0.65f}) {
        if (static_cast<int>(fords_.size()) >= ScaledCount(cfg_.fordCount)) break;
        const std::size_t i = static_cast<std::size_t>(t * static_cast<float>(river_.size() - 1));
        addFord(river_, riverHalfWidth_, i, river_[i], true);
    }
    // 4A-2: trails into the outer biomes ford the lower river too (the upper river is frozen).
    for (std::size_t k = verdantPaths_; k < paths_.size(); ++k) {
        const auto& line = paths_[k];
        for (std::size_t p = 0; p < riverParts_.size(); ++p) {
            const auto& part = riverParts_[p];
            for (std::size_t a = 0; a + 1 < line.size(); ++a) {
                for (std::size_t b = 0; b + 1 < part.size(); ++b) {
                    Vector2 hit;
                    if (SegmentsIntersect(line[a], line[a + 1], part[b], part[b + 1], hit)) addFord(part, riverPartWidths_[p], b, hit, false);
                }
            }
        }
    }
    // Shallow water over the ford: only the river is cut (lakes keep their depth).
    for (const Ford& f : fords_) {
        const float reach = f.halfWidth + cfg_.fordRadius + 64.0f;
        ForEachIn({f.center.x - reach, f.center.y - reach, reach * 2.0f, reach * 2.0f}, [&](int x, int y, Vector2 p) {
            const float d = Distance(p, f.center);
            const float cap = cfg_.shallowDepth * 0.45f + std::max(0.0f, d - (f.halfWidth + cfg_.fordRadius * 0.35f)) * 1.4f;
            float& w = At(water_, x, y);
            if (At(riverWater_, x, y) > 0.0f) w = std::min(w, cap);
        });
    }
}

void Terrain::BuildForest(Vector2 spawn) {
    const float s = std::max(100.0f, cfg_.forestScale);
    const auto& wv = weights_[static_cast<std::size_t>(Biome::VerdantForest)];
    for (int y = 0; y < rows_; ++y) {
        for (int x = 0; x < cols_; ++x) {
            const Vector2 p = Point(x, y);
            const std::size_t i = static_cast<std::size_t>(y * cols_ + x);
            float f = noise::Fbm(seed_ + 401u, p.x / s, p.y / s, 4);
            f = Clamp((f - 0.40f) / 0.22f, 0.0f, 1.0f);
            f = f * f * (3.0f - 2.0f * f);
            // Open meadow around the camp; the forest thickens towards the Verdant outline.
            const float r = Distance(p, spawn);
            const float camp = Clamp((r - cfg_.spawnMeadowRadius * 0.55f) / (cfg_.spawnMeadowRadius * 0.9f), 0.0f, 1.0f);
            const float rim = Clamp(1.0f - verdant_[i] / 700.0f, 0.0f, 1.0f);
            const float verdantForest = Clamp(std::max(f * camp, rim * 0.85f), 0.0f, 1.0f);
            // Outer biomes: their own density (pine stands, ancient woods, rock fields, palm groves).
            float o = noise::Fbm(seed_ + 451u, p.x / 850.0f, p.y / 850.0f, 4);
            o = Smooth01((o - 0.36f) / 0.3f);
            At(forest_, x, y) = Lerp(o, verdantForest, wv[i]);
        }
    }
}

void Terrain::BuildFree() {
    // Rotation (R2): every liquid blocks the same way and never changes when the biomes shift, so a
    // shift can never trap anyone (ice is drawn as ice but is not walkable; lava blocks like deep water).
    for (std::size_t i = 0; i < free_.size(); ++i) {
        // The river blocks with its full depth (fords open it below); other water as drawn.
        const float other = water_[i] > riverWater_[i] ? water_[i] : -kFar;
        const float depth = std::max(riverWater_[i], other);
        free_[i] = std::min(edge_[i], kDeepLine - depth);
    }
    // Fords and sandbars: walkable strips across the water.
    for (const Ford& f : fords_) {
        const float clearRadius = f.halfWidth + 70.0f;
        const float reach = clearRadius + 64.0f;
        ForEachIn({f.center.x - reach, f.center.y - reach, reach * 2.0f, reach * 2.0f}, [&](int x, int y, Vector2 p) {
            const Vector2 d = Sub(p, f.center);
            const float along = Dot(d, f.across);
            const float side = Dot(d, {-f.across.y, f.across.x});
            const float dist = std::sqrt(along * along * 0.55f + side * side);
            float& v = At(free_, x, y);
            v = std::max(v, std::min(clearRadius - dist, At(edge_, x, y)));
        });
    }
    for (const Sandbar& s : sandbars_) {
        const float reach = s.halfWidth + 120.0f;
        const Rectangle area{std::min(s.a.x, s.b.x) - reach, std::min(s.a.y, s.b.y) - reach, std::fabs(s.a.x - s.b.x) + reach * 2.0f,
                             std::fabs(s.a.y - s.b.y) + reach * 2.0f};
        ForEachIn(area, [&](int x, int y, Vector2 p) {
            const float d = Distance(p, Lerp(s.a, s.b, SegmentParam(s.a, s.b, p)));
            float& v = At(free_, x, y);
            v = std::max(v, std::min(s.halfWidth + 40.0f - d, At(edge_, x, y)));
        });
    }
}

Vector2 Terrain::FindDry(Vector2 from, Vector2 towards, float clearance) const {
    const Vector2 dir = Normalize(Sub(towards, from));
    for (float d = 0.0f; d < 3000.0f; d += 24.0f) {
        const Vector2 p = Add(from, Scale(dir, d));
        if (Free(p) > clearance && Water(p) < -clearance * 0.5f) return p;
    }
    return towards;
}

void Terrain::BuildShowcase(Vector2 spawn) {
    showcase_.push_back({"spawn", spawn});
    if (!lakes_.empty()) {
        const Lake& l = lakes_[0];
        const Vector2 dir = Normalize(Sub(spawn, l.center));
        Vector2 shore = l.center;
        for (float d = 0.0f; d < 1500.0f; d += 8.0f) {
            const Vector2 p = Add(l.center, Scale(dir, d));
            if (Water(p) < -70.0f) {
                shore = p;
                break;
            }
        }
        showcase_.push_back({"lake", shore});
    }
    if (!fords_.empty()) showcase_.push_back({"ford", Add(fords_[0].center, Scale(fords_[0].across, -160.0f))});
    if (river_.size() > 4) {
        const std::size_t i = river_.size() * 2 / 5;
        const Vector2 dir = Normalize(Sub(river_[i + 1], river_[i]));
        const Vector2 bank = Add(river_[i], Scale({-dir.y, dir.x}, riverHalfWidth_[i] + 190.0f));
        showcase_.push_back({"river", Free(bank) > 60.0f ? bank : Add(river_[i], Scale({dir.y, -dir.x}, riverHalfWidth_[i] + 190.0f))});
    }
    Vector2 grove = spawn;
    float best = -1.0f;
    for (int k = 0; k < 64; ++k) {
        const Vector2 p = Add(spawn, Scale(FromAngle(static_cast<float>(k) * 0.618f * kTau), 900.0f + static_cast<float>(k) * 30.0f));
        const float f = Forest(p);
        if (f > best && Free(p) > 120.0f && Path(p) > 60.0f && Verdant(p) > 300.0f) {
            best = f;
            grove = p;
        }
    }
    showcase_.push_back({"grove", grove});
    // Verdant -> Frozen Tundra along the north trail.
    if (!paths_.empty() && !paths_[0].empty()) showcase_.push_back({"transition", paths_[0].back()});
    // 4A-2: one spot per outer biome (its landmark, moved onto dry open ground).
    const std::pair<const char*, Biome> outer[] = {{"tundra", Biome::FrozenTundra},
                                                   {"shadow", Biome::ShadowWoods},
                                                   {"dunes", Biome::GoldenDunes},
                                                   {"coast", Biome::AzureCoast},
                                                   {"inferno", Biome::InfernoHighlands}};
    for (const auto& [name, biome] : outer) {
        showcase_.push_back({name, FindDry(Landmark(biome), spawn, 120.0f)});
    }
    if (!islands_.empty()) showcase_.push_back({"island", islands_[0].center});
    for (const Lake& l : lakes_) {
        if (l.biome == Biome::InfernoHighlands) {
            showcase_.push_back({"lava", FindDry(Add(l.center, Scale(Normalize(Sub(spawn, l.center)), l.radius)), spawn, 90.0f)});
            break;
        }
    }
    // The natural world border north of the Tundra landmark.
    const Vector2 north = Landmark(Biome::FrozenTundra);
    showcase_.push_back({"edge", FindDry({north.x, 1200.0f}, north, 80.0f)});
}

void Terrain::StampPolyline(std::vector<float>& grid, const std::vector<Vector2>& line, const std::vector<float>& halfWidths,
                            bool positiveInside) {
    for (std::size_t i = 0; i + 1 < line.size(); ++i) {
        const Vector2 a = line[i];
        const Vector2 b = line[i + 1];
        const float wa = halfWidths[i];
        const float wb = halfWidths[i + 1];
        const float reach = std::max(wa, wb) + 160.0f;
        const Rectangle area{std::min(a.x, b.x) - reach, std::min(a.y, b.y) - reach, std::fabs(a.x - b.x) + reach * 2.0f,
                             std::fabs(a.y - b.y) + reach * 2.0f};
        ForEachIn(area, [&](int x, int y, Vector2 p) {
            const float t = SegmentParam(a, b, p);
            const float d = Distance(p, Lerp(a, b, t)) - Lerp(wa, wb, t);
            float& v = At(grid, x, y);
            if (positiveInside) {
                v = std::max(v, -d);
            } else {
                v = std::min(v, d);
            }
        });
    }
}

float Terrain::DistanceToPolyline(const std::vector<Vector2>& line, Vector2 p) const {
    float best = 1e9f;
    for (std::size_t i = 0; i + 1 < line.size(); ++i) {
        const float t = SegmentParam(line[i], line[i + 1], p);
        best = std::min(best, Distance(p, Lerp(line[i], line[i + 1], t)));
    }
    return best;
}

float Terrain::Sample(const std::vector<float>& grid, Vector2 p) const {
    if (!Valid()) return 0.0f;
    const float gx = Clamp(p.x / cell_, 0.0f, static_cast<float>(cols_ - 1) - 0.001f);
    const float gy = Clamp(p.y / cell_, 0.0f, static_cast<float>(rows_ - 1) - 0.001f);
    const int x = static_cast<int>(gx);
    const int y = static_cast<int>(gy);
    const float tx = gx - static_cast<float>(x);
    const float ty = gy - static_cast<float>(y);
    const float a = At(grid, x, y);
    const float b = At(grid, x + 1, y);
    const float c = At(grid, x, y + 1);
    const float d = At(grid, x + 1, y + 1);
    return Lerp(Lerp(a, b, tx), Lerp(c, d, tx), ty);
}

float Terrain::Water(Vector2 p) const { return Sample(water_, p); }
float Terrain::Edge(Vector2 p) const { return Sample(edge_, p); }
float Terrain::Verdant(Vector2 p) const { return Sample(verdant_, p); }
float Terrain::Path(Vector2 p) const { return Sample(path_, p); }
float Terrain::Forest(Vector2 p) const { return Sample(forest_, p); }
float Terrain::Free(Vector2 p) const { return Valid() ? Sample(free_, p) : 1e6f; }
float Terrain::BiomeWeight(Vector2 p, Biome biome) const {
    if (!Valid() || biome == Biome::Count) return biome == Biome::VerdantForest ? 1.0f : 0.0f;
    const float now = WeightOf(p, biome, assignNew_);
    if (!shifting_) return now;
    return Lerp(WeightOf(p, biome, assignOld_), now, LocalShift(p));
}

Vector2 Terrain::FreeGradient(Vector2 p) const {
    const float h = cell_ * 0.5f;
    const Vector2 g{Free({p.x + h, p.y}) - Free({p.x - h, p.y}), Free({p.x, p.y + h}) - Free({p.x, p.y - h})};
    return LengthSq(g) > 1e-8f ? Normalize(g) : Vector2{0.0f, 0.0f};
}

Biome Terrain::BiomeAt(Vector2 p) const {
    if (!Valid()) return Biome::VerdantForest;
    Biome best = Biome::VerdantForest;
    float bestWeight = -1.0f;
    for (int b = 0; b < static_cast<int>(Biome::Count); ++b) {
        const float w = BiomeWeight(p, static_cast<Biome>(b));
        if (w > bestWeight) {
            bestWeight = w;
            best = static_cast<Biome>(b);
        }
    }
    return best;
}

Terrain::Liquid Terrain::LiquidAt(Vector2 p) const {
    if (BiomeWeight(p, Biome::FrozenTundra) > 0.5f) return Liquid::Ice;
    if (BiomeWeight(p, Biome::InfernoHighlands) > 0.5f) return Liquid::Lava;
    if (BiomeWeight(p, Biome::AzureCoast) > 0.5f) return Liquid::Sea;
    if (BiomeWeight(p, Biome::ShadowWoods) > 0.5f) return Liquid::Swamp;
    return Liquid::Water;
}

bool Terrain::NearestWater(Vector2 p, float maxDistance, Vector2& out) const {
    if (!Valid()) return false;
    const int r = static_cast<int>(std::ceil(maxDistance / cell_));
    const int cx = static_cast<int>(std::round(p.x / cell_));
    const int cy = static_cast<int>(std::round(p.y / cell_));
    float best = maxDistance * maxDistance;
    bool found = false;
    for (int y = std::max(0, cy - r); y <= std::min(rows_ - 1, cy + r); ++y) {
        for (int x = std::max(0, cx - r); x <= std::min(cols_ - 1, cx + r); ++x) {
            if (At(water_, x, y) <= 0.0f) continue;
            const Vector2 q = Point(x, y);
            const float d = DistanceSq(p, q);
            if (d < best) {
                best = d;
                out = q;
                found = true;
            }
        }
    }
    return found;
}

}  // namespace elymon
