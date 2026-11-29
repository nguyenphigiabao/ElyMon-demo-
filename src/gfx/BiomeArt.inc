// Phase 4A-2: art of the five outer biomes. Included by ProceduralArt.cpp inside its anonymous
// namespace, so it shares the painters' helpers (InkFill, CanopyClumps, PaintFoliage, Capsule...).
// Same rules as the Verdant Forest: top-left light, cel shading in 2-3 tones, one ink colour per
// material, original shapes (docs/ART_DIRECTION.md section 8b).

// ---- shared helpers ------------------------------------------------------------------------

// A faceted boulder in any material (Boulder() above is the Verdant grey stone).
void BoulderT(const BakeCanvas& c, Vector2 at, float r, int sides, float seed, float line, const RockTone& t) {
    std::vector<Vector2> raw;
    for (int i = 0; i < sides; ++i) {
        const float a = seed + kTau * static_cast<float>(i) / static_cast<float>(sides) +
                        0.22f * std::sin(seed * 3.0f + static_cast<float>(i) * 1.7f);
        const float rr = r * (0.90f + 0.12f * std::sin(seed * 5.0f + static_cast<float>(i) * 2.3f));
        raw.push_back(c.P(at.x + std::cos(a) * rr, at.y + std::sin(a) * rr * 0.88f));
    }
    const auto body = SmoothClosed(raw, 2);
    InkFill(body, c.S(line), t.side, t.ink);
    const auto top = ScaleAbout(body, c.P(at.x - r * 0.22f, at.y - r * 0.32f), 0.74f);
    FillFan(Centroid(top), top, t.top);
    const auto shine = ScaleAbout(body, c.P(at.x - r * 0.52f, at.y - r * 0.58f), 0.30f);
    FillFan(Centroid(shine), shine, t.light);
    DrawLineEx(c.P(at.x + r * 0.18f, at.y - r * 0.05f), c.P(at.x + r * 0.34f, at.y + r * 0.18f), c.S(line * 0.5f), t.crack);
}

// Polygon outlined with ink (convex-ish shapes drawn as fans).
void InkPoly(const std::vector<Vector2>& pts, float line, Color fill, Color ink) {
    const Vector2 cc = Centroid(pts);
    FillFan(cc, Inflate(pts, cc, line), ink);
    FillFan(cc, pts, fill);
}

// A crystal prism seen from above: an elongated hexagon with a lit and a shaded half.
void Prism(const BakeCanvas& c, Vector2 base, float angle, float length, float width, Color light, Color mid, Color dark,
           Color ink) {
    const Vector2 dir = FromAngle(angle);
    const Vector2 side{-dir.y, dir.x};
    auto at = [&](float along, float across) {
        return c.P(base.x + dir.x * along + side.x * across, base.y + dir.y * along + side.y * across);
    };
    const std::vector<Vector2> hex{at(0.0f, -width * 0.5f), at(length * 0.78f, -width * 0.5f), at(length, 0.0f),
                                   at(length * 0.78f, width * 0.5f), at(0.0f, width * 0.5f), at(-width * 0.2f, 0.0f)};
    InkPoly(hex, c.S(2.4f), mid, ink);
    // The half facing the top-left light is brighter.
    const bool litLeft = (side.x + side.y) > 0.0f;
    const float s = litLeft ? -1.0f : 1.0f;
    const std::vector<Vector2> facet{at(0.0f, 0.0f), at(length * 0.78f, 0.0f), at(length, 0.0f), at(length * 0.78f, s * width * 0.5f),
                                     at(0.0f, s * width * 0.5f)};
    FillFan(Centroid(facet), facet, light);
    const std::vector<Vector2> shade{at(0.0f, 0.0f), at(length * 0.78f, 0.0f), at(length * 0.78f, -s * width * 0.5f),
                                     at(0.0f, -s * width * 0.5f)};
    FillFan(Centroid(shade), shade, dark);
    DrawLineEx(at(length * 0.1f, s * width * 0.18f), at(length * 0.7f, s * width * 0.18f), c.S(1.4f), WHITE);
}

void CrystalCluster(const BakeCanvas& c, int variant, Color light, Color mid, Color dark, Color ink) {
    const float R = 34.0f;
    const int count = 4 + variant;
    for (int i = 0; i < count; ++i) {
        const float a = -kPi * 0.5f + (static_cast<float>(i) - static_cast<float>(count - 1) * 0.5f) * 0.75f +
                        0.3f * std::sin(static_cast<float>(i * 7 + variant));
        const float len = R * (0.55f + 0.35f * std::fabs(std::sin(static_cast<float>(i) * 1.9f + 0.4f)));
        Prism(c, {0.0f, R * 0.1f}, a, len, R * 0.30f, light, mid, dark, ink);
    }
    Prism(c, {0.0f, R * 0.1f}, -kPi * 0.5f, R * 0.95f, R * 0.36f, light, mid, dark, ink);
    FillCircleOutlined(c.P(0.0f, R * 0.12f), c.S(R * 0.16f), c.S(2.0f), dark, ink);
}

// Star-shaped tier of a conifer seen from above.
std::vector<Vector2> NeedleTier(Vector2 center, int points, float outer, float inner, float rotation) {
    return MakeStar(center, points, outer, inner, rotation, 1.25f, 160);
}

// ---- Frozen Tundra -------------------------------------------------------------------------

void PaintSnowPine(const BakeCanvas& c, int variant) {
    const float R = 100.0f;
    const Color ink{20, 40, 40, 255};
    const Color tiers[3] = {{42, 88, 72, 255}, {56, 112, 86, 255}, {74, 136, 98, 255}};
    const Color snow{238, 246, 252, 255};
    const Color snowShade{186, 214, 236, 255};
    const Vector2 center = c.P(0.0f, 0.0f);
    const int points = 9 + variant;
    const float rot = 0.3f * static_cast<float>(variant);
    const float scales[3] = {1.0f, 0.70f, 0.42f};
    for (int t = 0; t < 3; ++t) {
        const float o = c.S(R * scales[t]);
        const auto tier = NeedleTier(center, points - t, o, o * 0.70f, rot + static_cast<float>(t) * 0.35f);
        FillFan(center, Inflate(tier, center, c.S(4.0f)), ink);
        FillFan(center, tier, Shade(tiers[t], 0.86f));
        FillFan(c.P(-R * 0.05f * scales[t], -R * 0.06f * scales[t]),
                ScaleAbout(tier, c.P(-R * 0.08f * scales[t], -R * 0.10f * scales[t]), 0.86f), tiers[t]);
        // Snow lies on the upper-left tips of each tier.
        const int caps = variant == 2 ? 6 : 4;
        for (int k = 0; k < caps; ++k) {
            const float a = rot + static_cast<float>(t) * 0.35f + kPi * 1.05f + static_cast<float>(k) * kTau / static_cast<float>(points - t) * 1.0f;
            const Vector2 p = Add(center, Scale(FromAngle(a), o * 0.78f));
            const auto blob = MakeBlob(p, c.S(R * 0.09f * (1.2f - 0.25f * static_cast<float>(t))), 0.2f, a, a * 2.0f, 24);
            FillFan(p, blob, snowShade);
            FillFan(Add(p, {-c.S(1.5f), -c.S(1.5f)}), ScaleAbout(blob, Add(p, {-c.S(1.5f), -c.S(1.5f)}), 0.78f), snow);
        }
    }
    // Snow cap on the crown.
    FillCircleOutlined(center, c.S(R * 0.13f), c.S(2.5f), snowShade, ink);
    DrawCircleV(c.P(-R * 0.03f, -R * 0.03f), c.S(R * 0.09f), snow);
}

void PaintPineTrunk(const BakeCanvas& c) {
    const float R = 30.0f;
    const Vector2 center = c.P(0.0f, 0.0f);
    const auto roots = MakeStar(center, 4, c.S(R * 0.9f), c.S(R * 0.62f), 0.5f, 1.5f, 120);
    InkFill(roots, c.S(3.5f), Color{104, 70, 46, 255}, palette::kTrunkOutline);
    FillCircleOutlined(center, c.S(R * 0.55f), c.S(3.0f), Color{126, 86, 56, 255}, palette::kTrunkOutline);
    DrawCircleV(center, c.S(R * 0.3f), Color{168, 122, 80, 255});
}

void PaintSnowRock(const BakeCanvas& c, int variant) {
    const float R = 50.0f;
    RockTone t;
    t.ink = {40, 48, 62, 255};
    t.side = {104, 116, 134, 255};
    t.top = {150, 162, 178, 255};
    t.light = {190, 202, 214, 255};
    t.crack = {110, 122, 140, 255};
    const Color snow{240, 248, 255, 255};
    const Color snowShade{190, 216, 238, 255};
    struct Part {
        Vector2 at;
        float r;
        int sides;
        float seed;
    };
    const Part parts[3][2] = {{{{-4.0f, -2.0f}, 0.80f, 6, 0.4f}, {{30.0f, 22.0f}, 0.34f, 5, 1.9f}},
                              {{{2.0f, -1.0f}, 0.72f, 7, 2.2f}, {{-31.0f, 20.0f}, 0.30f, 5, 0.9f}},
                              {{{-8.0f, -4.0f}, 0.72f, 5, 1.3f}, {{23.0f, 15.0f}, 0.46f, 6, 2.7f}}};
    for (const Part& p : parts[variant]) {
        BoulderT(c, p.at, R * p.r, p.sides, p.seed, 4.2f, t);
        // Snow cap on the lit top of each stone.
        const Vector2 cap = c.P(p.at.x - R * p.r * 0.18f, p.at.y - R * p.r * 0.30f);
        const auto blob = MakeBlob(cap, c.S(R * p.r * 0.56f), 0.14f, p.seed, p.seed * 2.0f, 40);
        FillFan(cap, blob, snowShade);
        FillFan(Add(cap, {-c.S(1.5f), -c.S(2.0f)}), ScaleAbout(blob, Add(cap, {-c.S(1.5f), -c.S(2.0f)}), 0.82f), snow);
    }
}

void PaintIceCrystal(const BakeCanvas& c, int variant) {
    CrystalCluster(c, variant, {214, 246, 255, 255}, {146, 222, 250, 255}, {92, 176, 226, 255}, {28, 70, 112, 255});
}

void PaintFrostShrub(const BakeCanvas& c, int variant) {
    const float R = 40.0f;
    const FoliageTone t{{26, 50, 52, 255}, {70, 110, 104, 255}, {104, 146, 132, 255}, {164, 196, 184, 255}};
    const auto clumps = CanopyClumps(R, 5 + variant, 0.50f, 0.44f, 0.52f, 1.1f + static_cast<float>(variant));
    PaintFoliage(c, clumps, t, 3.5f, 5.0f + static_cast<float>(variant));
    for (int i = 0; i < 9; ++i) {
        const float a = static_cast<float>(i) * 2.4f + static_cast<float>(variant);
        const Vector2 p = c.P(std::cos(a) * R * 0.55f * (0.4f + 0.6f * std::fabs(std::sin(a * 1.3f))), std::sin(a) * R * 0.5f);
        DrawCircleV(p, c.S(2.4f), Color{236, 246, 255, 255});
    }
}

void PaintSnowTuft(const BakeCanvas& c, int variant) {
    const float R = 20.0f;
    const Vector2 center = c.P(0.0f, 0.0f);
    const auto drift = MakeBlob(center, c.S(R * 0.82f), 0.22f, 0.7f + static_cast<float>(variant), 1.9f, 48);
    FillFan(center, ScaleAbout(drift, c.P(R * 0.10f, R * 0.12f), 1.06f), Color{168, 198, 226, 255});
    FillFan(center, drift, Color{232, 242, 252, 255});
    DrawCircleV(c.P(-R * 0.25f, -R * 0.25f), c.S(R * 0.25f), WHITE);
    for (int i = 0; i < 3 + variant; ++i) {
        const float a = -kPi * 0.5f + (static_cast<float>(i) - 1.0f) * 0.55f;
        const auto blade = MakeLeaf(c.P(R * 0.15f, R * 0.1f), a, c.S(R * 0.8f), c.S(R * 0.16f), 8);
        FillFan(Centroid(blade), blade, Color{176, 156, 98, 255});
    }
}

// ---- Shadow Woods --------------------------------------------------------------------------

void PaintAncientTree(const BakeCanvas& c, int variant) {
    const float R = 100.0f;
    const FoliageTone tones[3] = {
        {{16, 20, 32, 255}, {38, 50, 66, 255}, {56, 74, 86, 255}, {84, 110, 108, 255}},
        {{18, 16, 32, 255}, {46, 42, 72, 255}, {66, 62, 94, 255}, {98, 94, 126, 255}},
        {{14, 22, 28, 255}, {32, 56, 58, 255}, {48, 80, 76, 255}, {76, 116, 100, 255}},
    };
    const auto clumps = CanopyClumps(R, 8, 0.58f, 0.36f, 0.48f, 1.4f + 0.8f * static_cast<float>(variant));
    PaintFoliage(c, clumps, tones[variant], 5.0f, 6.0f + static_cast<float>(variant));
    // Hanging moss and luminous spores.
    for (int i = 0; i < 7; ++i) {
        const float a = static_cast<float>(i) * 0.9f + static_cast<float>(variant);
        const Vector2 p = c.P(std::cos(a) * R * 0.62f, std::sin(a) * R * 0.58f);
        DrawLineEx(p, Add(p, {c.S(4.0f), c.S(14.0f)}), c.S(3.0f), Color{96, 132, 112, 255});
    }
    const Color spore = variant == 1 ? Color{200, 150, 255, 255} : Color{120, 240, 220, 255};
    for (int i = 0; i < 9; ++i) {
        const float a = static_cast<float>(i) * 2.17f + static_cast<float>(variant) * 0.6f;
        const Vector2 p = c.P(std::cos(a) * R * 0.45f * (0.5f + 0.5f * std::fabs(std::sin(a))), std::sin(a) * R * 0.42f);
        DrawCircleV(p, c.S(3.4f), Mix(spore, WHITE, 0.15f));
        DrawCircleV(p, c.S(1.6f), WHITE);
    }
}

void PaintAncientTrunk(const BakeCanvas& c) {
    const float R = 30.0f;
    const Vector2 center = c.P(0.0f, 0.0f);
    const Color bark{70, 54, 62, 255};
    const Color ink{24, 16, 22, 255};
    const auto roots = MakeStar(center, 6, c.S(R * 1.25f), c.S(R * 0.66f), 0.2f, 1.9f, 180);
    InkFill(roots, c.S(4.0f), bark, ink);
    FillFan(center, ScaleAbout(roots, c.P(-R * 0.15f, -R * 0.2f), 0.8f), Color{92, 72, 82, 255});
    FillCircleOutlined(center, c.S(R * 0.7f), c.S(3.0f), bark, ink);
    DrawCircleV(center, c.S(R * 0.46f), Color{102, 80, 90, 255});
    DrawCircleV(center, c.S(R * 0.2f), Color{56, 42, 50, 255});
}

void PaintGiantMushroom(const BakeCanvas& c, int variant) {
    const float R = 70.0f;
    const Color caps[3] = {{150, 84, 204, 255}, {196, 70, 84, 255}, {58, 164, 168, 255}};
    const Color cap = caps[variant];
    const Color ink{26, 16, 34, 255};
    const Vector2 center = c.P(0.0f, 0.0f);
    const auto body = MakeBlob(center, c.S(R * 0.92f), 0.06f, 0.4f + static_cast<float>(variant), 1.3f, 96);
    FillFan(center, Inflate(body, center, c.S(4.5f)), ink);
    FillFan(center, body, Shade(cap, 0.72f));
    FillFan(c.P(-R * 0.08f, -R * 0.10f), ScaleAbout(body, c.P(-R * 0.12f, -R * 0.14f), 0.84f), cap);
    FillFan(c.P(-R * 0.28f, -R * 0.30f), ScaleAbout(body, c.P(-R * 0.34f, -R * 0.36f), 0.36f), LightTone(cap, 0.55f));
    // Pale spots on the cap.
    const Vector2 spots[] = {{-0.40f, 0.10f}, {0.30f, -0.38f}, {0.42f, 0.28f}, {-0.05f, 0.48f}, {0.05f, -0.05f}, {-0.30f, -0.45f}};
    for (int i = 0; i < 6; ++i) {
        const float s = R * (0.08f + 0.04f * static_cast<float>(i % 3));
        const Vector2 p = c.P(spots[i].x * R, spots[i].y * R);
        DrawCircleV(p, c.S(s + 1.5f), Shade(cap, 0.6f));
        DrawCircleV(p, c.S(s), Color{246, 236, 222, 255});
    }
}

void PaintMushroomStem(const BakeCanvas& c) {
    FillCircleOutlined(c.P(0.0f, 0.0f), c.S(18.0f), c.S(3.0f), Color{226, 214, 196, 255}, Color{60, 44, 50, 255});
    DrawCircleV(c.P(-4.0f, -4.0f), c.S(9.0f), Color{246, 238, 226, 255});
}

void PaintGlowShroom(const BakeCanvas& c, int variant) {
    const float R = 20.0f;
    const Color caps[3] = {{110, 236, 222, 255}, {196, 140, 255, 255}, {150, 240, 120, 255}};
    const Color ink{18, 24, 34, 255};
    const Vector2 at[5] = {{-6.0f, 4.0f}, {7.0f, -3.0f}, {-1.0f, -9.0f}, {10.0f, 8.0f}, {-11.0f, -5.0f}};
    const float size[5] = {7.0f, 6.0f, 4.5f, 4.0f, 3.8f};
    for (int i = 0; i < 3 + variant; ++i) {
        const Vector2 p = c.P(at[i].x * R / 20.0f, at[i].y * R / 20.0f);
        DrawCircleV(p, c.S(size[i] + 2.0f), ink);
        DrawCircleV(p, c.S(size[i]), Shade(caps[variant], 0.8f));
        DrawCircleV(Add(p, {-c.S(1.2f), -c.S(1.2f)}), c.S(size[i] * 0.72f), caps[variant]);
        DrawCircleV(Add(p, {-c.S(2.0f), -c.S(2.0f)}), c.S(size[i] * 0.3f), WHITE);
    }
}

void PaintShadowCrystal(const BakeCanvas& c, int variant) {
    CrystalCluster(c, variant, {222, 186, 255, 255}, {164, 108, 240, 255}, {104, 62, 178, 255}, {34, 18, 64, 255});
}

void PaintDarkFern(const BakeCanvas& c, int variant) {
    const float R = 24.0f;
    const Vector2 center = c.P(0.0f, 0.0f);
    const Color ink{18, 36, 34, 255};
    const Color frond{52, 100, 86, 255};
    const Color light{82, 136, 110, 255};
    const int fronds = 5 + variant;
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < fronds; ++i) {
            const float a = static_cast<float>(i) * kTau / static_cast<float>(fronds) + 0.4f * static_cast<float>(variant);
            const auto leaf = MakeLeaf(center, a, c.S(R * 0.95f), c.S(R * 0.30f), 12);
            if (pass == 0) {
                FillFan(Centroid(leaf), Inflate(leaf, Centroid(leaf), c.S(1.8f)), ink);
            } else {
                FillFan(Centroid(leaf), leaf, i % 2 == 0 ? frond : light);
                // Leaflet notches along the frond.
                for (int k = 1; k < 4; ++k) {
                    const Vector2 m = Add(center, Scale(FromAngle(a), c.S(R * 0.24f * static_cast<float>(k))));
                    const Vector2 n = Scale(FromAngle(a + kPi * 0.5f), c.S(R * 0.10f));
                    DrawLineEx(Sub(m, n), Add(m, n), c.S(1.2f), ink);
                }
            }
        }
    }
}

// ---- Golden Dunes --------------------------------------------------------------------------

void PaintCactus(const BakeCanvas& c, int variant) {
    const float R = 45.0f;
    const Color ink{30, 52, 30, 255};
    const Color green{98, 156, 82, 255};
    const Color dark{70, 122, 64, 255};
    const Color light{148, 196, 112, 255};
    const Color spine{250, 244, 220, 255};
    auto ribbed = [&](Vector2 at, float r, int ribs) {
        const Vector2 p = c.P(at.x, at.y);
        FillCircleOutlined(p, c.S(r), c.S(3.2f), dark, ink);
        DrawCircleV(c.P(at.x - r * 0.12f, at.y - r * 0.14f), c.S(r * 0.82f), green);
        for (int i = 0; i < ribs; ++i) {
            const float a = kTau * static_cast<float>(i) / static_cast<float>(ribs);
            DrawLineEx(c.P(at.x + std::cos(a) * r * 0.25f, at.y + std::sin(a) * r * 0.25f),
                       c.P(at.x + std::cos(a) * r * 0.92f, at.y + std::sin(a) * r * 0.92f), c.S(1.6f), dark);
            DrawCircleV(c.P(at.x + std::cos(a + 0.3f) * r * 0.96f, at.y + std::sin(a + 0.3f) * r * 0.96f), c.S(1.3f), spine);
        }
        DrawCircleV(c.P(at.x - r * 0.35f, at.y - r * 0.38f), c.S(r * 0.22f), light);
    };
    if (variant == 0) {
        // Saguaro from above: the trunk and two arms.
        for (const Vector2& arm : {Vector2{-R * 0.62f, R * 0.12f}, Vector2{R * 0.55f, -R * 0.30f}}) {
            Capsule(c, {0.0f, 0.0f}, arm, R * 0.36f + 6.0f, ink);
            Capsule(c, {0.0f, 0.0f}, arm, R * 0.36f, dark);
            ribbed(arm, R * 0.24f, 7);
        }
        ribbed({0.0f, 0.0f}, R * 0.42f, 10);
    } else if (variant == 1) {
        // Barrel cactus with a flower crown.
        ribbed({0.0f, 0.0f}, R * 0.62f, 14);
        for (int i = 0; i < 6; ++i) {
            const float a = kTau * static_cast<float>(i) / 6.0f;
            const auto petal = MakeLeaf(c.P(0.0f, 0.0f), a, c.S(R * 0.24f), c.S(R * 0.12f), 8);
            FillFan(Centroid(petal), Inflate(petal, Centroid(petal), c.S(1.4f)), Color{120, 40, 70, 255});
            FillFan(Centroid(petal), petal, Color{250, 128, 170, 255});
        }
        DrawCircleV(c.P(0.0f, 0.0f), c.S(R * 0.08f), Color{255, 220, 90, 255});
    } else {
        // Prickly pear: overlapping flat pads.
        const Vector2 pads[] = {{-R * 0.30f, R * 0.18f}, {R * 0.30f, R * 0.22f}, {0.0f, -R * 0.20f}, {R * 0.38f, -R * 0.42f}};
        for (int i = 0; i < 4; ++i) {
            const auto pad = MakeEllipse(c.P(pads[i].x, pads[i].y), c.S(R * 0.36f), c.S(R * 0.26f), 0.5f * static_cast<float>(i) - 0.6f, 40);
            InkPoly(pad, c.S(3.0f), i % 2 == 0 ? green : Mix(green, light, 0.3f), ink);
            for (int k = 0; k < 5; ++k) {
                const float a = static_cast<float>(k) * 1.3f + static_cast<float>(i);
                DrawCircleV(c.P(pads[i].x + std::cos(a) * R * 0.18f, pads[i].y + std::sin(a) * R * 0.12f), c.S(1.4f), spine);
            }
        }
        DrawCircleV(c.P(R * 0.40f, -R * 0.62f), c.S(5.5f), Color{120, 60, 30, 255});
        DrawCircleV(c.P(R * 0.40f, -R * 0.62f), c.S(4.0f), Color{255, 206, 70, 255});
    }
}

void PaintPalm(const BakeCanvas& c, int variant) {
    const float R = 100.0f;
    const Vector2 center = c.P(0.0f, 0.0f);
    const Color ink{26, 50, 26, 255};
    const Color frond = variant == 0 ? Color{84, 156, 66, 255} : Color{122, 170, 68, 255};
    const Color dark = Shade(frond, 0.74f);
    const Color light = LightTone(frond, 0.5f);
    const int fronds = 8;
    // Back fronds first, then the lit ones on top.
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = pass; i < fronds; i += 2) {
            const float a = static_cast<float>(i) * kTau / static_cast<float>(fronds) + 0.25f * static_cast<float>(variant);
            const float len = c.S(R * (0.92f + 0.08f * std::sin(static_cast<float>(i) * 2.1f)));
            const auto leaf = MakeLeaf(center, a, len, c.S(R * 0.30f), 16);
            FillFan(Centroid(leaf), Inflate(leaf, Centroid(leaf), c.S(3.0f)), ink);
            FillFan(Centroid(leaf), leaf, pass == 0 ? dark : frond);
            // Mid rib and leaflet cuts.
            DrawLineEx(center, Add(center, Scale(FromAngle(a), len * 0.92f)), c.S(2.0f), pass == 0 ? frond : light);
            for (int k = 2; k < 8; ++k) {
                const Vector2 m = Add(center, Scale(FromAngle(a), len * static_cast<float>(k) / 8.5f));
                const Vector2 n = Scale(FromAngle(a + kPi * 0.5f), c.S(R * 0.10f) * (1.0f - static_cast<float>(k) / 9.0f));
                DrawLineEx(Sub(m, n), Add(m, n), c.S(1.5f), ink);
            }
        }
    }
    // Coconuts in the crown.
    const Vector2 nuts[] = {{-7.0f, -4.0f}, {6.0f, -6.0f}, {0.0f, 7.0f}};
    for (const Vector2& n : nuts) {
        FillCircleOutlined(c.P(n.x, n.y), c.S(7.5f), c.S(2.2f), Color{122, 82, 46, 255}, Color{48, 30, 18, 255});
        DrawCircleV(c.P(n.x - 2.0f, n.y - 2.0f), c.S(2.6f), Color{168, 120, 76, 255});
    }
}

void PaintPalmTrunk(const BakeCanvas& c) {
    const Vector2 center = c.P(0.0f, 0.0f);
    FillCircleOutlined(center, c.S(16.0f), c.S(3.0f), Color{168, 126, 80, 255}, palette::kTrunkOutline);
    DrawRing(center, c.S(8.0f), c.S(10.0f), 0.0f, 360.0f, 40, Color{136, 98, 60, 255});
    DrawCircleV(c.P(-3.0f, -3.0f), c.S(5.0f), Color{196, 154, 104, 255});
}

void PaintSandstone(const BakeCanvas& c, int variant) {
    const float R = 50.0f;
    RockTone t;
    t.ink = {70, 38, 24, 255};
    t.side = {176, 110, 68, 255};
    t.top = {220, 158, 98, 255};
    t.light = {246, 200, 140, 255};
    t.crack = {182, 116, 72, 255};
    const float sizes[3] = {0.80f, 0.72f, 0.66f};
    const float seeds[3] = {0.9f, 2.4f, 3.7f};
    BoulderT(c, {-4.0f, -2.0f}, R * sizes[variant], 7, seeds[variant], 4.2f, t);
    if (variant != 1) BoulderT(c, {R * 0.52f, R * 0.40f}, R * 0.30f, 5, seeds[variant] + 1.0f, 4.0f, t);
    // Wind-cut strata across the stone.
    for (int i = 0; i < 3; ++i) {
        const float y = -R * 0.30f + static_cast<float>(i) * R * 0.22f;
        DrawLineEx(c.P(-R * 0.46f, y), c.P(R * 0.40f, y + R * 0.06f), c.S(2.2f), Color{196, 128, 80, 255});
    }
}

void PaintDryBush(const BakeCanvas& c, int variant) {
    const float R = 26.0f;
    const Color twig{128, 92, 58, 255};
    const Color ink{62, 40, 24, 255};
    const Vector2 center = c.P(0.0f, 0.0f);
    DrawCircleV(center, c.S(R * 0.78f), Color{150, 116, 72, 120});
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < 16; ++i) {
            const float a = static_cast<float>(i) * 2.4f + static_cast<float>(variant);
            const float r1 = R * (0.15f + 0.3f * std::fabs(std::sin(a * 1.7f)));
            const float r2 = R * (0.65f + 0.25f * std::fabs(std::cos(a * 1.3f)));
            const Vector2 a0 = c.P(std::cos(a) * r1, std::sin(a) * r1);
            const Vector2 a1 = c.P(std::cos(a + 0.5f) * r2, std::sin(a + 0.5f) * r2);
            DrawLineEx(a0, a1, c.S(pass == 0 ? 3.6f : 1.8f), pass == 0 ? ink : twig);
        }
    }
    for (int i = 0; i < 4; ++i) {
        const float a = static_cast<float>(i) * 1.6f + 0.4f;
        DrawCircleV(c.P(std::cos(a) * R * 0.45f, std::sin(a) * R * 0.45f), c.S(2.6f), Color{140, 150, 96, 255});
    }
}

// ---- Azure Coast ---------------------------------------------------------------------------

void PaintCoastalRock(const BakeCanvas& c, int variant) {
    const float R = 50.0f;
    RockTone t;
    t.ink = {30, 40, 50, 255};
    t.side = {96, 110, 124, 255};
    t.top = {150, 166, 176, 255};
    t.light = {196, 210, 214, 255};
    t.crack = {104, 118, 130, 255};
    BoulderT(c, {-4.0f, -2.0f}, R * 0.78f, 6, 1.1f + static_cast<float>(variant), 4.2f, t);
    BoulderT(c, {R * 0.55f, R * 0.40f}, R * 0.30f, 5, 2.6f + static_cast<float>(variant), 4.0f, t);
    // Wet algae line and barnacles.
    for (int i = 0; i < 5; ++i) {
        const float a = 0.3f + static_cast<float>(i) * 0.35f;
        DrawCircleV(c.P(std::cos(a) * R * 0.55f, std::sin(a) * R * 0.52f), c.S(4.0f), Color{86, 140, 96, 255});
    }
    for (int i = 0; i < 7; ++i) {
        const float a = -2.2f + static_cast<float>(i) * 0.4f;
        const Vector2 p = c.P(std::cos(a) * R * 0.42f, std::sin(a) * R * 0.30f);
        DrawCircleV(p, c.S(2.6f), Color{90, 100, 110, 255});
        DrawCircleV(p, c.S(1.6f), Color{236, 236, 226, 255});
    }
}

void PaintCoral(const BakeCanvas& c, int variant) {
    const Color colors[3] = {{246, 122, 152, 255}, {255, 150, 82, 255}, {172, 112, 232, 255}};
    const Color fill = colors[variant];
    const Color ink = Shade(fill, 0.42f);
    // Branches from the base, two levels deep, round tips.
    struct Branch {
        Vector2 a, b;
        float w;
    };
    std::vector<Branch> branches;
    for (int i = 0; i < 5; ++i) {
        const float a = -kPi * 0.5f + (static_cast<float>(i) - 2.0f) * 0.62f + 0.2f * static_cast<float>(variant);
        const Vector2 mid{std::cos(a) * 16.0f, std::sin(a) * 16.0f + 6.0f};
        branches.push_back({{0.0f, 8.0f}, mid, 6.0f});
        for (float s : {-0.45f, 0.45f}) {
            branches.push_back({mid, Add(mid, Scale(FromAngle(a + s), 11.0f)), 4.2f});
        }
    }
    for (const Branch& br : branches) Capsule(c, br.a, br.b, br.w + 3.2f, ink);
    for (const Branch& br : branches) Capsule(c, br.a, br.b, br.w, fill);
    for (const Branch& br : branches) DrawCircleV(c.P(br.b.x - 0.8f, br.b.y - 0.8f), c.S(br.w * 0.32f), LightTone(fill, 0.6f));
}

void PaintShell(const BakeCanvas& c, int variant) {
    const Vector2 center = c.P(0.0f, 0.0f);
    if (variant == 0) {
        // Scallop: a ribbed fan.
        std::vector<Vector2> fan{c.P(0.0f, 7.0f)};
        for (int i = 0; i <= 20; ++i) {
            const float a = -kPi + 0.35f + (kPi - 0.7f) * static_cast<float>(i) / 20.0f;
            fan.push_back(c.P(std::cos(a) * 9.0f, std::sin(a) * 9.0f + 2.0f));
        }
        InkPoly(fan, c.S(1.6f), Color{248, 212, 190, 255}, Color{120, 72, 60, 255});
        for (int i = 1; i < 6; ++i) {
            const float a = -kPi + 0.35f + (kPi - 0.7f) * static_cast<float>(i) / 6.0f;
            DrawLineEx(c.P(0.0f, 6.0f), c.P(std::cos(a) * 8.0f, std::sin(a) * 8.0f + 2.0f), c.S(0.9f), Color{214, 160, 142, 255});
        }
    } else if (variant == 1) {
        const auto star = MakeStar(center, 5, c.S(9.5f), c.S(4.2f), -kPi * 0.5f, 1.4f, 100);
        InkPoly(star, c.S(1.6f), Color{248, 140, 70, 255}, Color{120, 54, 24, 255});
        DrawCircleV(center, c.S(2.0f), Color{255, 196, 140, 255});
    } else {
        const auto cone = MakeEllipse(center, c.S(8.5f), c.S(5.5f), 0.6f, 32);
        InkPoly(cone, c.S(1.6f), Color{236, 220, 196, 255}, Color{110, 86, 66, 255});
        for (int i = 0; i < 3; ++i) DrawRing(c.P(-2.5f + static_cast<float>(i) * 2.0f, -1.0f + static_cast<float>(i)), c.S(1.5f + static_cast<float>(i)), c.S(2.2f + static_cast<float>(i)), 0.0f, 300.0f, 20, Color{176, 140, 112, 255});
    }
}

void PaintDriftwood(const BakeCanvas& c, int variant) {
    const float R = 30.0f;
    const float half = R * 0.70f;
    const float w = R * 0.46f;
    const Color wood{196, 180, 156, 255};
    const Color dark{150, 134, 114, 255};
    const Color ink{78, 66, 54, 255};
    Capsule(c, {-half, 0.0f}, {half, variant == 0 ? -4.0f : 5.0f}, w + 7.0f, ink);
    Capsule(c, {-half, 0.0f}, {half, variant == 0 ? -4.0f : 5.0f}, w, wood);
    Capsule(c, {-half * 0.2f, -w * 0.3f}, {-half * 0.6f, -w * 1.2f}, 9.0f, ink);
    Capsule(c, {-half * 0.2f, -w * 0.3f}, {-half * 0.6f, -w * 1.2f}, 4.5f, wood);
    DrawLineEx(c.P(-half * 0.8f, -w * 0.12f), c.P(half * 0.7f, -w * 0.2f), c.S(2.0f), dark);
    DrawLineEx(c.P(-half * 0.5f, w * 0.18f), c.P(half * 0.5f, w * 0.12f), c.S(1.6f), dark);
    DrawLineEx(c.P(-half * 0.7f, -w * 0.30f), c.P(half * 0.1f, -w * 0.34f), c.S(1.6f), Color{226, 214, 196, 255});
}

void PaintBeachGrass(const BakeCanvas& c, int variant) {
    const float R = 20.0f;
    const Vector2 center = c.P(0.0f, 0.0f);
    const Color blades[3] = {{176, 186, 104, 255}, {150, 170, 92, 255}, {204, 196, 124, 255}};
    for (int i = 0; i < 7 + variant; ++i) {
        const float a = -kPi * 0.5f + (static_cast<float>(i) - 3.0f) * 0.38f + 0.15f * static_cast<float>(variant);
        const auto blade = MakeLeaf(center, a, c.S(R * (0.8f + 0.2f * std::sin(static_cast<float>(i) * 2.3f))), c.S(R * 0.14f), 10);
        FillFan(Centroid(blade), Inflate(blade, Centroid(blade), c.S(1.2f)), Color{96, 98, 54, 255});
        FillFan(Centroid(blade), blade, blades[(i + variant) % 3]);
    }
}

// ---- Inferno Highlands ---------------------------------------------------------------------

void PaintBasalt(const BakeCanvas& c, int variant) {
    const float R = 50.0f;
    RockTone t;
    t.ink = {18, 14, 16, 255};
    t.side = {54, 48, 52, 255};
    t.top = {82, 74, 78, 255};
    t.light = {118, 106, 106, 255};
    t.crack = {255, 132, 58, 255};
    const float seeds[3] = {0.6f, 1.8f, 3.1f};
    BoulderT(c, {-4.0f, -2.0f}, R * 0.78f, 6, seeds[variant], 4.4f, t);
    BoulderT(c, {R * 0.52f, R * 0.44f}, R * 0.32f, 5, seeds[variant] + 1.4f, 4.0f, t);
    // Glowing fissures (light core on a dark-red rim).
    const Vector2 path[] = {{-0.38f, -0.10f}, {-0.12f, 0.02f}, {0.06f, -0.18f}, {0.30f, -0.06f}};
    for (int i = 0; i < 3; ++i) {
        const Vector2 a = c.P(path[i].x * R, path[i].y * R + static_cast<float>(variant) * 3.0f);
        const Vector2 b = c.P(path[i + 1].x * R, path[i + 1].y * R + static_cast<float>(variant) * 3.0f);
        DrawLineEx(a, b, c.S(4.2f), Color{150, 40, 20, 255});
        DrawLineEx(a, b, c.S(2.0f), Color{255, 168, 70, 255});
    }
}

void PaintObsidian(const BakeCanvas& c, int variant) {
    const Color ink{10, 8, 16, 255};
    const Color glass{34, 30, 46, 255};
    const Color sheen{110, 96, 160, 255};
    const int shards = 5 + variant;
    for (int i = 0; i < shards; ++i) {
        const float a = -kPi * 0.5f + (static_cast<float>(i) - static_cast<float>(shards - 1) * 0.5f) * 0.8f;
        const float len = 22.0f + 14.0f * std::fabs(std::sin(static_cast<float>(i) * 1.7f + 0.3f));
        const Vector2 dir = FromAngle(a);
        const Vector2 side{-dir.y, dir.x};
        const Vector2 base{0.0f, 4.0f};
        const std::vector<Vector2> shard{c.P(base.x + side.x * 7.0f, base.y + side.y * 7.0f), c.P(base.x + dir.x * len, base.y + dir.y * len),
                                         c.P(base.x - side.x * 7.0f, base.y - side.y * 7.0f)};
        InkPoly(shard, c.S(2.4f), glass, ink);
        DrawLineEx(c.P(base.x + side.x * 2.0f, base.y + side.y * 2.0f), c.P(base.x + dir.x * len * 0.8f, base.y + dir.y * len * 0.8f), c.S(1.8f), sheen);
    }
}

void PaintFireCrystal(const BakeCanvas& c, int variant) {
    CrystalCluster(c, variant, {255, 226, 132, 255}, {255, 132, 60, 255}, {200, 64, 34, 255}, {80, 18, 10, 255});
}

void PaintCharredTree(const BakeCanvas& c, int variant) {
    const Color ink{14, 10, 10, 255};
    const Color bark{50, 40, 38, 255};
    const Color ember{255, 140, 60, 255};
    // A fallen, burnt crown: a few crooked limbs of uneven length, one of them broken off.
    const int branches = 4 + variant;
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < branches; ++i) {
            const float a = static_cast<float>(i) * kTau / static_cast<float>(branches) + 0.3f * static_cast<float>(variant) +
                            0.45f * std::sin(static_cast<float>(i) * 3.1f + static_cast<float>(variant));
            const float len = (i == 1 ? 26.0f : 42.0f) + 20.0f * std::fabs(std::sin(static_cast<float>(i) * 2.7f + 0.5f));
            const Vector2 bend{std::cos(a + 0.35f) * len * 0.5f, std::sin(a + 0.35f) * len * 0.5f};
            const Vector2 tip = Add(bend, Scale(FromAngle(a - 0.25f), len * 0.5f));
            const Vector2 twig = Add(bend, Scale(FromAngle(a + 0.9f), len * 0.32f));
            Capsule(c, {0.0f, 0.0f}, bend, pass == 0 ? 15.0f : 9.0f, pass == 0 ? ink : bark);
            Capsule(c, bend, tip, pass == 0 ? 10.0f : 5.0f, pass == 0 ? ink : bark);
            Capsule(c, bend, twig, pass == 0 ? 7.0f : 3.0f, pass == 0 ? ink : bark);
            if (pass == 1) {
                DrawCircleV(c.P(tip.x, tip.y), c.S(2.6f), ember);
                DrawCircleV(c.P(twig.x, twig.y), c.S(1.8f), Color{255, 190, 100, 255});
            }
        }
    }
    FillCircleOutlined(c.P(0.0f, 0.0f), c.S(19.0f), c.S(3.0f), bark, ink);
    DrawCircleV(c.P(-4.0f, -4.0f), c.S(9.0f), Color{78, 64, 60, 255});
    DrawRing(c.P(0.0f, 0.0f), c.S(9.0f), c.S(11.5f), 20.0f, 300.0f, 30, Color{255, 120, 50, 255});
}

void PaintLavaVent(const BakeCanvas& c, int) {
    const Vector2 center = c.P(0.0f, 0.0f);
    const Color ink{16, 10, 10, 255};
    const auto rim = MakeBlob(center, c.S(30.0f), 0.12f, 0.7f, 2.1f, 64);
    FillFan(center, Inflate(rim, center, c.S(4.0f)), ink);
    FillFan(center, rim, Color{66, 54, 54, 255});
    FillFan(c.P(-3.0f, -3.0f), ScaleAbout(rim, c.P(-5.0f, -5.0f), 0.85f), Color{92, 80, 78, 255});
    const auto pool = MakeBlob(center, c.S(16.0f), 0.15f, 1.3f, 0.5f, 48);
    FillFan(center, Inflate(pool, center, c.S(2.5f)), Color{120, 30, 14, 255});
    FillFan(center, pool, Color{255, 118, 40, 255});
    DrawCircleV(c.P(-3.0f, -3.0f), c.S(8.0f), Color{255, 196, 90, 255});
    DrawCircleV(c.P(-5.0f, -5.0f), c.S(3.0f), Color{255, 244, 190, 255});
}

void PaintCinders(const BakeCanvas& c, int variant) {
    const Vector2 center = c.P(0.0f, 0.0f);
    const auto ash = MakeBlob(center, c.S(18.0f), 0.3f, 0.4f + static_cast<float>(variant), 1.6f, 48);
    FillFan(center, ash, Color{88, 80, 78, 150});
    for (int i = 0; i < 9; ++i) {
        const float a = static_cast<float>(i) * 2.3f + static_cast<float>(variant);
        const float r = 14.0f * std::fabs(std::sin(a * 1.4f));
        const Vector2 p = c.P(std::cos(a) * r, std::sin(a) * r);
        if (i % 3 == 0) {
            DrawCircleV(p, c.S(2.6f), Color{160, 40, 20, 255});
            DrawCircleV(p, c.S(1.5f), Color{255, 170, 80, 255});
        } else {
            DrawCircleV(p, c.S(2.8f), Color{30, 24, 24, 255});
            DrawCircleV(Add(p, {-c.S(0.8f), -c.S(0.8f)}), c.S(1.2f), Color{96, 88, 86, 255});
        }
    }
}

// ---- ambient life sprites ------------------------------------------------------------------

void PaintSnowflake(const BakeCanvas& c, int) {
    const Vector2 center = c.P(0.0f, 0.0f);
    for (int i = 0; i < 6; ++i) {
        const Vector2 tip = Add(center, Scale(FromAngle(kTau * static_cast<float>(i) / 6.0f), c.S(6.0f)));
        DrawLineEx(center, tip, c.S(2.6f), Color{150, 190, 226, 255});
    }
    for (int i = 0; i < 6; ++i) {
        const Vector2 tip = Add(center, Scale(FromAngle(kTau * static_cast<float>(i) / 6.0f), c.S(5.5f)));
        DrawLineEx(center, tip, c.S(1.3f), WHITE);
    }
    DrawCircleV(center, c.S(1.8f), WHITE);
}

void PaintSeagull(const BakeCanvas& c, int) {
    // Gliding gull seen from above (faces +X).
    const Color ink{40, 44, 52, 255};
    for (float side : {-1.0f, 1.0f}) {
        const auto wing = MakeLeaf(c.P(2.0f, side * 2.0f), side * 1.75f, c.S(17.0f), c.S(6.0f), 12);
        FillFan(Centroid(wing), Inflate(wing, Centroid(wing), c.S(1.4f)), ink);
        FillFan(Centroid(wing), wing, Color{244, 246, 248, 255});
        DrawCircleV(c.P(-1.0f, side * 16.0f), c.S(2.6f), Color{70, 76, 88, 255});
    }
    const auto body = MakeEllipse(c.P(0.0f, 0.0f), c.S(8.0f), c.S(3.4f), 0.0f, 24);
    InkPoly(body, c.S(1.4f), Color{236, 238, 242, 255}, ink);
    DrawCircleV(c.P(8.5f, 0.0f), c.S(1.6f), Color{246, 170, 60, 255});
}

void RegisterBiomeArt(AssetManager& assets) {
    auto reg = [&](const char* base, int variants, float radius, float margin, float ss, void (*paint)(const BakeCanvas&, int)) {
        for (int v = 0; v < variants; ++v) {
            assets.Register(Painted(std::string(base) + "_" + std::to_string(v), radius, margin, ss,
                                    [paint, v](const BakeCanvas& c) { paint(c, v); }));
        }
    };
    reg("scenery/snow_pine", 3, 100.0f, 12.0f, 2.0f, PaintSnowPine);
    reg("scenery/snow_rock", 3, 50.0f, 12.0f, 3.0f, PaintSnowRock);
    reg("scenery/ice_crystal", 2, 34.0f, 8.0f, 3.0f, PaintIceCrystal);
    reg("scenery/frost_shrub", 2, 40.0f, 8.0f, 3.0f, PaintFrostShrub);
    reg("scenery/snow_tuft", 2, 20.0f, 4.0f, 3.0f, PaintSnowTuft);
    reg("scenery/ancient_tree", 3, 100.0f, 12.0f, 2.0f, PaintAncientTree);
    reg("scenery/giant_mushroom", 3, 70.0f, 10.0f, 2.5f, PaintGiantMushroom);
    reg("scenery/glow_shroom", 3, 20.0f, 4.0f, 4.0f, PaintGlowShroom);
    reg("scenery/shadow_crystal", 2, 34.0f, 8.0f, 3.0f, PaintShadowCrystal);
    reg("scenery/dark_fern", 2, 24.0f, 4.0f, 3.0f, PaintDarkFern);
    reg("scenery/cactus", 3, 45.0f, 8.0f, 3.0f, PaintCactus);
    reg("scenery/palm", 2, 100.0f, 12.0f, 2.0f, PaintPalm);
    reg("scenery/sandstone", 3, 50.0f, 12.0f, 3.0f, PaintSandstone);
    reg("scenery/dry_bush", 2, 26.0f, 6.0f, 3.0f, PaintDryBush);
    reg("scenery/coastal_rock", 2, 50.0f, 12.0f, 3.0f, PaintCoastalRock);
    reg("scenery/coral", 3, 30.0f, 6.0f, 3.0f, PaintCoral);
    reg("scenery/shell", 3, 10.0f, 3.0f, 5.0f, PaintShell);
    reg("scenery/driftwood", 2, 30.0f, 10.0f, 3.0f, PaintDriftwood);
    reg("scenery/beach_grass", 2, 20.0f, 4.0f, 3.0f, PaintBeachGrass);
    reg("scenery/basalt", 3, 50.0f, 12.0f, 3.0f, PaintBasalt);
    reg("scenery/obsidian", 2, 40.0f, 8.0f, 3.0f, PaintObsidian);
    reg("scenery/fire_crystal", 2, 34.0f, 8.0f, 3.0f, PaintFireCrystal);
    reg("scenery/charred_tree", 2, 70.0f, 10.0f, 2.5f, PaintCharredTree);
    reg("scenery/lava_vent", 1, 34.0f, 6.0f, 3.0f, PaintLavaVent);
    reg("scenery/cinders", 2, 20.0f, 4.0f, 3.0f, PaintCinders);
    reg("effects/snowflake", 1, 6.0f, 2.0f, 5.0f, PaintSnowflake);
    reg("effects/seagull", 1, 18.0f, 4.0f, 4.0f, PaintSeagull);
    assets.Register(Painted("scenery/pine_trunk", 30.0f, 10.0f, 3.0f, PaintPineTrunk));
    assets.Register(Painted("scenery/ancient_trunk", 30.0f, 12.0f, 3.0f, PaintAncientTrunk));
    assets.Register(Painted("scenery/mushroom_stem", 20.0f, 6.0f, 3.0f, PaintMushroomStem));
    assets.Register(Painted("scenery/palm_trunk", 20.0f, 6.0f, 3.0f, PaintPalmTrunk));
}
