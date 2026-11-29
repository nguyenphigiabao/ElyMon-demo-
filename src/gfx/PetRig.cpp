#include "gfx/PetRig.h"

#include <map>
#include <memory>

#include "core/AssetManager.h"
#include "gfx/PetArt.h"
#include "gfx/SvgLite.h"

namespace elymon {

namespace {

std::map<std::string, PetRig>& Registry() {
    static std::map<std::string, PetRig> rigs;
    return rigs;
}

std::string Key(const std::string& petId, const std::string& variant) { return petId + "/" + variant; }

// Design metadata for each authored variant: name, intent and motion personality.
struct VariantInfo {
    const char* petId;
    const char* variant;
    const char* name;
    const char* note;
    Vector2 frontPaw;
    Vector2 backPaw;
    float pawRadius;
    float stride;
    RigMotion motion;
    bool isDefault = false;
    int tailSegments = 4;
};

std::vector<VariantInfo> Variants() {
    std::vector<VariantInfo> list;
    {
        RigMotion m;
        m.earRestDeg = 0.0f;
        m.tailSwayDeg = 10.0f;
        m.hop = 0.08f;
        m.lookDeg = 26.0f;
        list.push_back({"red_fox", "a", "A - Ember Kit", "Round, playful pup: big head, huge brush tail",
                        {0.22f, 0.45f}, {-0.64f, 0.42f}, 0.15f, 0.18f, m});
    }
    {
        RigMotion m;
        m.earRestDeg = -4.0f;
        m.earSpring = 160.0f;
        m.tailSwayDeg = 7.0f;
        m.tailRunDeg = 3.0f;
        m.hop = 0.06f;
        m.lookDeg = 20.0f;
        m.lungeHead = 0.26f;
        list.push_back({"red_fox", "b", "B - Blaze Runner", "Lean, cocky sprinter: long snout, flame-tipped tail",
                        {0.26f, 0.40f}, {-0.76f, 0.37f}, 0.14f, 0.22f, m});
    }
    {
        RigMotion m;
        m.earRestDeg = 4.0f;
        m.earSpring = 90.0f;
        m.tailSwayDeg = 12.0f;
        m.tailLag = 0.14f;
        m.tailSpring = 40.0f;
        m.hop = 0.05f;
        m.breathe = 0.028f;
        m.lookDeg = 30.0f;
        list.push_back({"red_fox", "c", "C - Spirit Ember", "Mystic fire spirit: ember markings, twin-flame tail",
                        {0.22f, 0.46f}, {-0.66f, 0.43f}, 0.15f, 0.17f, m, true});
    }
    // Spirit series (owner approved Red Fox C as the standard, 2026-11-27): each species
    // has its own body plan, a pale face mask, element markings and contrasting eyes.
    {
        RigMotion m;  // Snowy Owl: no legs, wings, owl head swivel, gentle bob
        m.earRestDeg = 0.0f;
        m.earFlattenDeg = 14.0f;
        m.earSpring = 70.0f;
        m.tailSwayDeg = 4.0f;
        m.tailRunDeg = 2.0f;
        m.hop = 0.06f;
        m.breathe = 0.03f;
        m.lookDeg = 55.0f;
        m.headLeadMax = 1.0f;
        m.wingFlapDeg = 38.0f;
        list.push_back({"snowy_owl", "a", "Snowy Owl - Frost Spirit", "Round snow owl, ice-crystal tufts, golden eyes",
                        {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 2});
    }
    {
        RigMotion m;  // Otter: bouncy, playful, thick rudder tail
        m.earSpring = 140.0f;
        m.tailSwayDeg = 9.0f;
        m.tailRunDeg = 6.0f;
        m.tailSpring = 50.0f;
        m.hop = 0.09f;
        m.lookDeg = 32.0f;
        list.push_back({"otter", "a", "Otter - Tide Spirit", "Sleek otter, pale face, wave markings",
                        {0.22f, 0.42f}, {-0.64f, 0.38f}, 0.14f, 0.16f, m, true});
    }
    {
        RigMotion m;  // Pangolin: heavy, slow, sturdy
        m.earSpring = 60.0f;
        m.earFlattenDeg = 8.0f;
        m.tailSwayDeg = 5.0f;
        m.tailRunDeg = 4.0f;
        m.tailSpring = 35.0f;
        m.hop = 0.03f;
        m.headBob = 0.035f;
        m.breathe = 0.03f;
        m.lookDeg = 18.0f;
        list.push_back({"pangolin", "a", "Pangolin - Grove Spirit", "Armoured shingles, moss sprouts, amber glow",
                        {0.18f, 0.50f}, {-0.52f, 0.50f}, 0.15f, 0.12f, m, true, 5});
    }
    {
        RigMotion m;  // Cheetah: fast, alert, long whippy tail
        m.earSpring = 170.0f;
        m.tailSwayDeg = 8.0f;
        m.tailRunDeg = 5.0f;
        m.tailLag = 0.16f;
        m.tailSpring = 70.0f;
        m.hop = 0.10f;
        m.lookDeg = 22.0f;
        m.lungeHead = 0.26f;
        list.push_back({"cheetah", "a", "Cheetah - Storm Spirit", "Lean sprinter, rosettes, lightning markings",
                        {0.24f, 0.36f}, {-0.70f, 0.33f}, 0.12f, 0.24f, m, true, 6});
    }
    {
        RigMotion m;  // Cobra: no legs, slithers, hood sways, tongue flicks
        m.tailSwayDeg = 14.0f;
        m.tailRunDeg = 18.0f;
        m.tailSpring = 45.0f;
        m.hop = 0.0f;
        m.headBob = 0.0f;
        m.lookDeg = 26.0f;
        m.headLeadMax = 0.8f;
        m.slither = true;
        m.crestMode = 1;
        list.push_back({"cobra", "a", "Cobra - Venom Spirit", "Coiled violet cobra, glowing hood eyespots",
                        {0, 0}, {0, 0}, 0.0f, 0.0f, m, true, 3});
    }
    // Phase 4B wildlife (natural animals, tools/gen_wildlife_svg.py). Same rig, own motion personality.
    {
        RigMotion m;  // Wild Fox: the Red Fox C silhouette, a little warier
        m.earRestDeg = 6.0f;
        m.earSpring = 120.0f;
        m.tailSwayDeg = 9.0f;
        m.tailLag = 0.12f;
        m.hop = 0.05f;
        m.lookDeg = 34.0f;
        list.push_back({"wild_fox", "a", "Wild Fox", "Red Fox C silhouette in a natural coat",
                        {0.22f, 0.46f}, {-0.66f, 0.43f}, 0.15f, 0.17f, m, true});
    }
    {
        RigMotion m;  // Rabbit: springy hops, twitchy ears
        m.earRestDeg = 0.0f;
        m.earSpring = 190.0f;
        m.earFlattenDeg = 10.0f;
        m.tailSwayDeg = 3.0f;
        m.hop = 0.16f;
        m.breathe = 0.04f;
        m.lookDeg = 28.0f;
        list.push_back({"wild_rabbit", "a", "Rabbit", "Round brown hare, long ears laid back",
                        {0.10f, 0.34f}, {-0.70f, 0.38f}, 0.12f, 0.20f, m, true, 1});
    }
    {
        RigMotion m;  // Deer: long, graceful strides, calm head
        m.earSpring = 120.0f;
        m.tailSwayDeg = 6.0f;
        m.hop = 0.05f;
        m.headBob = 0.03f;
        m.lookDeg = 24.0f;
        m.crestMode = 2;
        list.push_back({"wild_deer", "a", "Deer", "Tan deer, white rump, branching antlers",
                        {0.16f, 0.30f}, {-1.12f, 0.30f}, 0.10f, 0.24f, m, true, 1});
    }
    {
        RigMotion m;  // Wild Boar: stocky trot, heavy head
        m.earSpring = 90.0f;
        m.tailSwayDeg = 14.0f;
        m.tailSpring = 80.0f;
        m.hop = 0.04f;
        m.headBob = 0.04f;
        m.lookDeg = 14.0f;
        m.lungeHead = 0.22f;
        list.push_back({"wild_boar", "a", "Wild Boar", "Dark barrel body, bristle ridge, tusks",
                        {0.20f, 0.46f}, {-0.88f, 0.46f}, 0.12f, 0.14f, m, true, 2});
    }
    {
        RigMotion m;  // Wolf: loping run, low head when hunting
        m.earRestDeg = 2.0f;
        m.earSpring = 150.0f;
        m.tailSwayDeg = 7.0f;
        m.tailRunDeg = 4.0f;
        m.tailLag = 0.15f;
        m.hop = 0.07f;
        m.lookDeg = 22.0f;
        m.lungeHead = 0.28f;
        list.push_back({"wild_wolf", "a", "Wolf", "Lean grey wolf, scalloped ruff, dark tail tip",
                        {0.22f, 0.38f}, {-0.94f, 0.36f}, 0.13f, 0.22f, m, true, 5});
    }
    return list;
}

RigPart LoadPart(AssetManager& assets, const std::string& dir, const std::string& idBase, const char* file) {
    RigPart part;
    const std::string path = dir + file + ".svg";
    if (!FileExists(path.c_str())) return part;
    svg::Document doc = svg::Load(path);
    if (!doc.ok) {
        TraceLog(LOG_WARNING, "SVG: %s", doc.error.c_str());
        return part;
    }
    const float units = doc.unitsPerWorld > 0.0f ? doc.unitsPerWorld : 4.0f;
    SpriteDefinition def;
    def.id = idBase + file;
    def.worldWidth = doc.viewBox.width / units;
    def.worldHeight = doc.viewBox.height / units;
    def.baseRadius = sprites::kPetArtRadius;
    def.supersample = 6.0f;
    def.pivot = {(doc.pivot.x - doc.viewBox.x) / doc.viewBox.width, (doc.pivot.y - doc.viewBox.y) / doc.viewBox.height};
    auto shared = std::make_shared<svg::Document>(std::move(doc));
    def.painter = [shared, units](const BakeCanvas& c) {
        const float ppu = c.scale / units;
        const Vector2 origin{c.center.x - shared->viewBox.width * ppu * 0.5f, c.center.y - shared->viewBox.height * ppu * 0.5f};
        svg::Rasterize(*shared, origin, ppu);
    };
    part.sprite = def.id;
    part.pivot = {shared->pivot.x / units, shared->pivot.y / units};
    assets.Register(std::move(def));
    return part;
}

}  // namespace

void RegisterPetRigs(AssetManager& assets, const std::string& assetRoot) {
    std::string root = assetRoot;
    if (!root.empty() && root.back() != '/') root += '/';
    for (const VariantInfo& v : Variants()) {
        const std::string dir = root + "svg/pets/" + v.petId + "/" + v.variant + "/";
        const std::string idBase = std::string("pets/rig/") + v.petId + "/" + v.variant + "/";
        PetRig rig;
        rig.petId = v.petId;
        rig.variant = v.variant;
        rig.name = v.name;
        rig.note = v.note;
        rig.frontPaw = v.frontPaw;
        rig.backPaw = v.backPaw;
        rig.pawRadius = v.pawRadius;
        rig.stride = v.stride;
        rig.motion = v.motion;
        rig.isDefault = v.isDefault;
        rig.tailSegments = v.tailSegments;
        rig.body = LoadPart(assets, dir, idBase, "body");
        rig.head = LoadPart(assets, dir, idBase, "head");
        if (!rig.body.Valid() || !rig.head.Valid()) continue;  // variant not authored
        rig.ear = LoadPart(assets, dir, idBase, "ear");
        rig.tail = LoadPart(assets, dir, idBase, "tail");
        rig.crest = LoadPart(assets, dir, idBase, "crest");
        rig.paw = LoadPart(assets, dir, idBase, "paw");
        rig.wing = LoadPart(assets, dir, idBase, "wing");
        rig.eyeOpen = LoadPart(assets, dir, idBase, "eye_open");
        rig.eyeClosed = LoadPart(assets, dir, idBase, "eye_closed");
        rig.eyeHappy = LoadPart(assets, dir, idBase, "eye_happy");
        rig.eyeFocus = LoadPart(assets, dir, idBase, "eye_focus");
        Registry()[Key(rig.petId, rig.variant)] = rig;
        TraceLog(LOG_INFO, "PETS: SVG rig '%s' variant %s loaded", v.petId, v.variant);
    }
}

const PetRig* FindPetRig(const std::string& petId, const std::string& variant) {
    const auto it = Registry().find(Key(petId, variant));
    return it == Registry().end() ? nullptr : &it->second;
}

std::string DefaultPetVariant(const std::string& petId) {
    std::string any;
    for (const auto& [key, rig] : Registry()) {
        if (rig.petId != petId) continue;
        if (rig.isDefault) return rig.variant;
        if (any.empty()) any = rig.variant;
    }
    return any;
}

std::vector<const PetRig*> PetRigsFor(const std::string& petId) {
    std::vector<const PetRig*> out;
    for (const auto& [key, rig] : Registry()) {
        if (rig.petId == petId) out.push_back(&rig);
    }
    return out;
}

}  // namespace elymon
