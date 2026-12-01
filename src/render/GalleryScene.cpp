#include "render/GalleryScene.h"

#include "data/WildlifeDatabase.h"
#include "gfx/ItemArt.h"
#include "ui/ItemIcon.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "core/InputManager.h"
#include "core/MathUtils.h"
#include "data/PetDatabase.h"
#include "gfx/PetArt.h"
#include "gfx/ProceduralArt.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"
#include "render/WorldRenderer.h"
#include "gfx/SkillIcons.h"
#include "systems/CombatSystem.h"
#include "ui/SkillSlot.h"

namespace elymon {

using namespace elymon::math;

namespace {

const char* kPageNames[GalleryScene::kPageCount] = {"Characters & Pets", "Environment", "Items & Icons",
                                                    "Pet Close-ups", "Red Fox Design Variants", "Skill Icons",
                                                    "Biomes (Phase 4A)", "Wildlife (Phase 4B)"};
const char* kExpressionNames[] = {"Auto", "Open", "Blink", "Happy", "Focus"};

constexpr float kZoomSteps[] = {1.0f, 2.0f, 3.0f};

// Throw-away player poses, kept outside the class so the header stays light.
struct PlayerPose {
    Player player;
    HeldItem item = HeldItem::Hands;
    int tier = 0;
    Vector2 position{0.0f, 0.0f};
    bool walking = false;
    bool swinging = false;
    float swingTimer = 0.0f;
};
std::vector<PlayerPose> gPoses;

}  // namespace

void GalleryScene::Init(const AssetManager& assets, const PetDatabase& pets, const GameConfig& config,
                        const EquipmentConfig& equipment) {
    assets_ = &assets;
    db_ = &pets;
    config_ = config;
    equipment_ = equipment;
    font_ = &assets.GetFont(FontRole::UI);

    pets_.clear();
    for (const PetData* data : pets.Starters()) {
        Pet pet;
        pet.Init(data, config.pets, 1);
        pets_.push_back(pet);
    }

    skillIcons_.clear();
    for (const PetData& pet : pets.Pets()) {
        std::vector<std::string> ids{pet.basicAttack, pet.passive};
        for (const std::string& s : pet.skills) ids.push_back(s);
        for (const std::string& id : ids) {
            if (id.empty() || !assets.Has(sprites::SkillIcon(id))) continue;
            if (std::find(skillIcons_.begin(), skillIcons_.end(), id) == skillIcons_.end()) skillIcons_.push_back(id);
        }
    }

    gPoses.clear();
    const HeldItem items[] = {HeldItem::Hands, HeldItem::Sword, HeldItem::Axe,
                              HeldItem::Pickaxe, HeldItem::Apple, HeldItem::Feeder};
    for (int i = 0; i < 6; ++i) {
        PlayerPose pose;
        pose.player.Reset(config.player, config.progression, {0.0f, 0.0f});
        pose.item = items[i];
        pose.tier = i % kTierCount;
        pose.position = {-425.0f + static_cast<float>(i) * 170.0f, -260.0f};
        gPoses.push_back(pose);
    }
    {
        PlayerPose walk;
        walk.player.Reset(config.player, config.progression, {0.0f, 0.0f});
        walk.walking = true;
        walk.position = {-425.0f, 300.0f};
        gPoses.push_back(walk);
        PlayerPose swing;
        swing.player.Reset(config.player, config.progression, {0.0f, 0.0f});
        swing.item = HeldItem::Axe;
        swing.tier = 2;
        swing.swinging = true;
        swing.position = {-255.0f, 300.0f};
        gPoses.push_back(swing);
        PlayerPose punch;
        punch.player.Reset(config.player, config.progression, {0.0f, 0.0f});
        punch.swinging = true;
        punch.position = {-85.0f, 300.0f};
        gPoses.push_back(punch);
    }

    const UnitKind kinds[3] = {UnitKind::TrainingDummy, UnitKind::SparringDummy, UnitKind::MovingTarget};
    for (int i = 0; i < 3; ++i) {
        units_[i] = Unit{};
        units_[i].kind = kinds[i];
        units_[i].radius = 30.0f;
        units_[i].position = {85.0f + static_cast<float>(i) * 170.0f, 300.0f};
    }
}

void GalleryScene::SetView(int page, float zoom, Vector2 pan) {
    page_ = std::clamp(page, 0, kPageCount - 1);
    pan_ = pan;
    zoom_ = std::clamp(zoom, 0.5f, 4.0f);
    zoomShown_ = zoom_;
}

GalleryScene::Action GalleryScene::Update(float dt, const InputManager& input) {
    if (input.IsPressed(elymon::Action::MenuBack)) return Action::Exit;
    if (input.IsPressed(elymon::Action::MenuRight)) page_ = (page_ + 1) % kPageCount;
    if (input.IsPressed(elymon::Action::MenuLeft)) page_ = (page_ + kPageCount - 1) % kPageCount;
    if (IsKeyPressed(KEY_Z)) {
        int idx = 0;
        for (int i = 0; i < 3; ++i) {
            if (std::fabs(zoom_ - kZoomSteps[i]) < 0.01f) idx = i;
        }
        zoom_ = kZoomSteps[(idx + 1) % 3];
    }
    if (IsKeyPressed(KEY_X)) forcedExpression_ = (forcedExpression_ + 2) % 5 - 1;
    if (IsKeyPressed(KEY_G)) iconsGray_ = !iconsGray_;
    for (int k = 0; k < 6; ++k) {
        if (IsKeyPressed(KEY_ONE + k)) iconPet_ = k;
    }
    if (IsKeyPressed(KEY_R)) {
        zoom_ = 1.0f;
        pan_ = {0.0f, 0.0f};
    }
    const float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) zoom_ = std::clamp(zoom_ * (wheel > 0.0f ? 1.15f : 1.0f / 1.15f), 0.5f, 4.0f);
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT) || IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
        const Vector2 d = GetMouseDelta();
        pan_ = Sub(pan_, Scale(d, 1.0f / std::max(0.1f, zoomShown_)));
    }
    zoomShown_ = Lerp(zoomShown_, zoom_, ExpSmoothing(12.0f, dt));
    simTime_ += dt;

    // Animate the throw-away characters exactly like the game would.
    for (PlayerPose& pose : gPoses) {
        pose.player.SetPosition({0.0f, 0.0f});
        const Vector2 move = pose.walking ? Vector2{1.0f, 0.0f} : Vector2{0.0f, 0.0f};
        pose.player.Update(dt, move, {200.0f, pose.swinging ? 0.0f : 30.0f});
        if (pose.swinging) {
            pose.swingTimer -= dt;
            if (pose.swingTimer <= 0.0f && !pose.player.IsSwinging()) {
                pose.player.StartSwing(pose.item == HeldItem::Hands ? 0.35f : 0.6f, 0.3f);
                pose.swingTimer = 0.9f;
            }
        }
    }
    for (std::size_t i = 0; i < pets_.size(); ++i) {
        Pet& pet = pets_[i];
        pet.animTime += dt;
        pet.attackAnim = std::max(0.0f, pet.attackAnim - dt * 3.0f);
        pet.castAnim = std::max(0.0f, pet.castAnim - dt * 3.0f);
        pet.levelUpGlow = std::max(0.0f, pet.levelUpGlow - dt);
    }
    for (Unit& u : units_) {
        u.wobble = std::max(0.0f, u.wobble - dt * 2.0f);
        u.attackAnim = std::max(0.0f, u.attackAnim - dt * 2.0f);
        u.hitFlash = std::max(0.0f, u.hitFlash - dt * 4.0f);
    }
    // Periodic attack / cast / level-up so those animations can be reviewed too.
    const int beat = static_cast<int>(simTime_ / 1.6f);
    static int lastBeat = -1;
    if (beat != lastBeat) {
        lastBeat = beat;
        for (std::size_t i = 0; i < pets_.size(); ++i) {
            if ((beat + static_cast<int>(i)) % 3 == 0) pets_[i].attackAnim = 1.0f;
        }
        units_[0].wobble = 1.0f;
        units_[0].hitFlash = 1.0f;
        units_[1].attackAnim = 1.0f;
    }
    return Action::None;
}

void GalleryScene::SetWildlife(const WildlifeDatabase* db) {
    wild_.clear();
    wildInfo_.clear();
    if (db == nullptr) return;
    for (const WildSpecies& s : db->Species()) {
        if (s.art.empty()) continue;
        Pet p;
        p.Init(&s.visual, PetRulesConfig{}, 1);
        wild_.push_back(p);
        const char* behavior = s.behavior == WildBehavior::Aggressive ? "Aggressive" : s.behavior == WildBehavior::Neutral ? "Neutral" : "Passive";
        wildInfo_.push_back(std::string(behavior) + "  HP " + std::to_string(static_cast<int>(s.hp)) + "  EXP " +
                            std::to_string(s.exp) + "  Gold " + std::to_string(s.gold) + (s.tame.empty() ? "" : "  (tameable)"));
    }
}

void GalleryScene::DrawWildlife(WorldRenderer& renderer, float time) {
    if (wild_.empty()) {
        Label("No wildlife art loaded", {0.0f, 0.0f}, 22.0f);
        return;
    }
    // Every species with art in a grid (data order = biome by biome), turned 3/4 so heads, backs and
    // tails all read. Odd cells walk in place so the gait and tail motion can be reviewed.
    const int cols = 9;
    const float cellW = 196.0f, cellH = 226.0f;
    const int rows = (static_cast<int>(wild_.size()) + cols - 1) / cols;
    const float x0 = -cellW * 0.5f * static_cast<float>(cols - 1);
    const float y0 = -cellH * 0.5f * static_cast<float>(rows - 1) - 20.0f;
    if (wildAnim_.size() < wild_.size()) wildAnim_.resize(wild_.size());
    for (std::size_t i = 0; i < wild_.size(); ++i) {
        Pet& p = wild_[i];
        const float x = x0 + cellW * static_cast<float>(i % cols);
        const float y = y0 + cellH * static_cast<float>(i / cols);
        const bool walking = (i % 2) == 1;
        p.animTime = time;
        p.position = {x, y};
        p.facing = -0.55f;
        p.velocity = walking ? Vector2{std::cos(-0.55f) * 120.0f, std::sin(-0.55f) * 120.0f} : Vector2{0.0f, 0.0f};
        const float scale = p.Radius() > 32.0f ? 1.0f : 1.35f;
        renderer.PreviewShadow({x + 6.0f, y + 8.0f}, p.Radius() * 1.3f * scale, 0.3f);
        renderer.PreviewPet(p, time, &wildAnim_[i], scale);
        Label(p.Data()->name, {x, y + 78.0f}, 17.0f);
        Label(wildInfo_[i], {x, y + 98.0f}, 11.0f);
    }
    Label("Wild animals use the pet rig system with their own SVG parts; no elemental aura, basic attacks only.",
          {0.0f, y0 + cellH * static_cast<float>(rows) - 40.0f}, 15.0f);
}

void GalleryScene::Label(const std::string& text, Vector2 worldPos, float size) {
    if (font_ == nullptr) return;
    ui::DrawTextCentered(*font_, text, worldPos, size * labelScale_, Color{255, 246, 226, 235},
                         gfx::WithAlpha(ui::theme::kOutline, 0.9f), 2.5f * labelScale_);
}

void GalleryScene::DrawGround(Rectangle view) {
    const Color ground = config_.world.greenForest.groundColor;
    DrawRectangleRec(view, ground);
    // Faint 200-unit grid: makes sizes comparable between pages.
    const Color line = gfx::WithAlpha(gfx::Shade(ground, 0.85f), 0.5f);
    const float x0 = std::floor(view.x / 200.0f) * 200.0f;
    const float y0 = std::floor(view.y / 200.0f) * 200.0f;
    for (float x = x0; x < view.x + view.width; x += 200.0f) DrawLineEx({x, view.y}, {x, view.y + view.height}, 2.0f, line);
    for (float y = y0; y < view.y + view.height; y += 200.0f) DrawLineEx({view.x, y}, {view.x + view.width, y}, 2.0f, line);
}

void GalleryScene::DrawBiomes(WorldRenderer& renderer, float time) {
    // Row 1: real ground from the generated world (same shader as the game), one card per biome.
    if (world_ != nullptr && renderer.Ground().Ready()) {
        const char* spots[] = {"lake", "tundra", "shadow", "dunes", "coast", "inferno", "transition", "island", "lava", "edge"};
        const char* names[] = {"Verdant lake",  "Frozen Tundra", "Shadow Woods", "Golden Dunes",  "Azure Coast",
                               "Inferno Highlands", "Forest -> Tundra", "Island + sandbar", "Lava pool", "World border"};
        for (int i = 0; i < 10; ++i) {
            Vector2 at = world_->SpawnPoint();
            for (const auto& [name, spot] : world_->GetTerrain().Showcase()) {
                if (name == spots[i]) at = spot;
            }
            const float col = static_cast<float>(i % 5);
            const float row = static_cast<float>(i / 5);
            const Rectangle dest{-760.0f + col * 305.0f, -470.0f + row * 230.0f, 280.0f, 180.0f};
            const Rectangle src{at.x - 420.0f, at.y - 270.0f, 840.0f, 540.0f};
            DrawRectangleRounded({dest.x - 5.0f, dest.y - 5.0f, dest.width + 10.0f, dest.height + 10.0f}, 0.08f, 8, ui::theme::kOutline);
            renderer.Ground().DrawRegion(src, dest, time);
            Label(names[i], {dest.x + dest.width * 0.5f, dest.y + dest.height + 18.0f}, 15.0f);
        }
        // Rotation preview: the camp under the first five layouts (same terrain, other biomes).
        for (int k = 0; k < 5; ++k) {
            const BiomeAssignment layout = world_->AssignmentFor(k);
            const Vector2 at = world_->SpawnPoint();
            const Rectangle dest{-760.0f + static_cast<float>(k) * 305.0f, 1000.0f, 280.0f, 180.0f};
            const Rectangle src{at.x - 900.0f, at.y - 580.0f, 1800.0f, 1160.0f};
            DrawRectangleRounded({dest.x - 5.0f, dest.y - 5.0f, dest.width + 10.0f, dest.height + 10.0f}, 0.08f, 8, ui::theme::kOutline);
            renderer.Ground().DrawRegion(src, dest, time, &layout);
            Label(std::string("Layout ") + std::to_string(k) + ": camp = " + BiomeDisplayName(layout[0]),
                  {dest.x + dest.width * 0.5f, dest.y + dest.height + 18.0f}, 15.0f);
        }
        Label("Biome rotation preview (camp area, ground only; scroll down / pan)", {-170.0f, 975.0f}, 16.0f);
    } else {
        Label("Terrain shader unavailable", {0.0f, -300.0f}, 22.0f);
    }
    // Rows 2-3: Verdant props (4A-1) and every outer-biome scenery piece (4A-2).
    auto preview = [&](PropKind kind, int style, int variant, Vector2 pos, float radius, float collider) {
        WorldProp p;
        p.kind = kind;
        p.style = static_cast<std::uint16_t>(style);
        p.variant = static_cast<std::uint8_t>(variant);
        p.position = pos;
        p.radius = radius;
        p.colliderRadius = collider;
        p.phase = static_cast<float>(variant) * 1.3f;
        renderer.PreviewProp(p, time);
    };
    struct Item {
        PropKind kind;
        int style;
        int variant;
        const char* name;
        float radius;
        float collider;
    };
    std::vector<Item> items{{PropKind::Tree, 0, 3, "Birch", 62.0f, 16.0f},
                            {PropKind::BerryBush, 0, 0, "Berry Bush", 30.0f, 0.0f},
                            {PropKind::Reed, 0, 1, "Reeds", 24.0f, 0.0f},
                            {PropKind::LilyPad, 0, 1, "Lily Pad", 22.0f, 0.0f}};
    const auto& table = SceneryTable();
    for (std::size_t s = 0; s < table.size(); ++s) {
        const SceneryDef& def = table[s];
        if (s > 0 && std::string(def.sprite) == table[s - 1].sprite) continue;  // the oasis palm is the coast palm
        const float r = def.layer == SceneryLayer::Canopy ? 52.0f : std::min(44.0f, def.maxRadius * 0.9f + 6.0f);
        items.push_back({PropKind::Scenery, static_cast<int>(s), 0, def.name, r, r * def.colliderRatio});
    }
    for (std::size_t i = 0; i < items.size(); ++i) {
        const Item& it = items[i];
        const Vector2 pos{-740.0f + static_cast<float>(i % 13) * 123.0f, 70.0f + static_cast<float>(i / 13) * 165.0f};
        preview(it.kind, it.style, it.variant, pos, it.radius, it.collider);
        Label(it.name, {pos.x, pos.y + 64.0f}, 14.0f);
    }
}

void GalleryScene::DrawCharacters(WorldRenderer& renderer, float time) {
    const char* itemNames[] = {"Hands", "Sword", "Axe", "Pickaxe", "Apple", "Feeder"};
    for (std::size_t i = 0; i < gPoses.size(); ++i) {
        PlayerPose& pose = gPoses[i];
        pose.player.SetPosition(pose.position);
        renderer.PreviewPlayer(pose.player, pose.item, pose.tier, time);
        std::string label = i < 6 ? itemNames[i] : (pose.walking ? "Walk" : (pose.item == HeldItem::Hands ? "Punch" : "Chop"));
        Label(label, {pose.position.x, pose.position.y + 72.0f});
    }
    Label("Player", {-600.0f, -260.0f}, 22.0f);

    Label("Pets (idle)", {-600.0f, -40.0f}, 22.0f);
    Label("Pets (run)", {-600.0f, 130.0f}, 22.0f);
    for (std::size_t i = 0; i < pets_.size(); ++i) {
        Pet& pet = pets_[i];
        const float x = -425.0f + static_cast<float>(i) * 170.0f;
        pet.position = {x, -40.0f};
        pet.velocity = {0.0f, 0.0f};
        pet.facing = 0.0f;
        renderer.PreviewPet(pet, time, &listAnim_[0][i % 8]);
        Label(pet.Data()->name, {x, 20.0f});

        // Same pet running, sampled with a fake velocity.
        Pet runner = pet;
        runner.position = {x, 130.0f};
        runner.velocity = {runner.MoveSpeed(), 0.0f};
        runner.animTime = pet.animTime + 0.37f * static_cast<float>(i);
        runner.attackAnim = 0.0f;
        renderer.PreviewPet(runner, time, &listAnim_[1][i % 8]);
    }

    const char* unitNames[] = {"Training Dummy", "Sparring Dummy", "Moving Target"};
    for (int i = 0; i < 3; ++i) {
        renderer.PreviewUnit(units_[i], time);
        Label(unitNames[i], {units_[i].position.x, units_[i].position.y + 62.0f});
    }
}

void GalleryScene::DrawEnvironment(WorldRenderer& renderer, float time) {
    auto prop = [&](PropKind kind, int variant, Vector2 pos, float radius, float collider, bool active = true) {
        WorldProp p;
        p.kind = kind;
        p.variant = static_cast<std::uint8_t>(variant);
        p.position = pos;
        p.radius = radius;
        p.colliderRadius = collider;
        p.rotation = 0.0f;
        p.phase = static_cast<float>(variant) * 1.3f;
        p.active = active;
        renderer.PreviewProp(p, time);
    };
    const float tree = 135.0f;
    for (int v = 0; v < 3; ++v) {
        const Vector2 pos{-520.0f + static_cast<float>(v) * 330.0f, -230.0f};
        prop(PropKind::Tree, v, pos, tree, tree * config_.world.greenForest.treeTrunkColliderRatio);
        Label("Tree " + std::to_string(v), {pos.x, pos.y + tree + 22.0f});
    }
    {
        const Vector2 pos{470.0f, -230.0f};
        prop(PropKind::Tree, 0, pos, tree, tree * config_.world.greenForest.treeTrunkColliderRatio, false);
        Label("Stump", {pos.x, pos.y + 60.0f});
    }
    for (int v = 0; v < 3; ++v) {
        const Vector2 pos{-560.0f + static_cast<float>(v) * 150.0f, 110.0f};
        prop(PropKind::Rock, v, pos, 56.0f, 50.0f);
        Label("Rock " + std::to_string(v), {pos.x, pos.y + 80.0f});
    }
    for (int v = 0; v < 3; ++v) {
        const Vector2 pos{-80.0f + static_cast<float>(v) * 120.0f, 110.0f};
        prop(PropKind::Bush, v, pos, 40.0f, 0.0f);
        Label("Bush " + std::to_string(v), {pos.x, pos.y + 70.0f});
    }
    for (int v = 0; v < 2; ++v) {
        const Vector2 pos{330.0f + static_cast<float>(v) * 150.0f, 110.0f};
        prop(PropKind::Log, v, pos, 40.0f, 22.0f);
        Label("Log " + std::to_string(v), {pos.x, pos.y + 70.0f});
    }
    float x = -560.0f;
    for (int v = 0; v < 3; ++v, x += 70.0f) prop(PropKind::GrassTuft, v, {x, 300.0f}, 20.0f, 0.0f);
    Label("Grass", {-490.0f, 345.0f});
    x = -320.0f;
    for (int v = 0; v < 3; ++v, x += 50.0f) prop(PropKind::Flower, v, {x, 300.0f}, 11.0f, 0.0f);
    Label("Flowers", {-270.0f, 345.0f});
    x = -130.0f;
    for (int v = 0; v < 2; ++v, x += 45.0f) prop(PropKind::Pebble, v, {x, 300.0f}, 10.0f, 0.0f);
    Label("Pebbles", {-108.0f, 345.0f});
    x = 40.0f;
    for (int v = 0; v < 3; ++v, x += 130.0f) prop(PropKind::LeafDecal, v, {x, 300.0f}, 55.0f, 0.0f);
    Label("Ground leaves", {170.0f, 375.0f});
}

void GalleryScene::DrawItems(float time) {
    (void)time;
    const Color panel{22, 26, 32, 235};
    DrawRectangleRounded({-640.0f, -380.0f, 1280.0f, 760.0f}, 0.04f, 12, panel);

    // Tools: one row per tool, one column per tier.
    const char* toolNames[] = {"Sword", "Axe", "Pickaxe"};
    const ToolKind kinds[] = {ToolKind::Sword, ToolKind::Axe, ToolKind::Pickaxe};
    for (int t = 0; t < 3; ++t) {
        for (int tier = 0; tier < kTierCount; ++tier) {
            const Sprite& s = assets_->Get(assets_->Find(sprites::ToolSpriteId(kinds[t], tier)));
            const Vector2 pos{-560.0f + static_cast<float>(tier) * 110.0f, -300.0f + static_cast<float>(t) * 100.0f};
            DrawSpriteCentered(s, pos, s.baseRadius * 0.95f, -35.0f, WHITE);
        }
        Label(toolNames[t], {-620.0f + 20.0f, -300.0f + static_cast<float>(t) * 100.0f + 40.0f}, 15.0f);
    }
    for (int tier = 0; tier < kTierCount; ++tier) {
        Label(equipment_.tiers[static_cast<std::size_t>(tier)].name, {-560.0f + static_cast<float>(tier) * 110.0f, -360.0f},
              15.0f);
    }

    // Items and resource icons (hotbar size and 2x).
    const char* itemIds[] = {sprites::kApple, sprites::kFeeder, sprites::kFist, sprites::kIconWood, sprites::kIconStone,
                             sprites::kIconGold, sprites::kIconShard, sprites::kIconCore};
    const char* itemNames[] = {"Apple", "Crossbow", "Hands", "Wood", "Stone", "Gold", "Shard", "Core"};
    for (int i = 0; i < 8; ++i) {
        const Sprite& s = assets_->Get(assets_->Find(itemIds[i]));
        const Vector2 small{50.0f + static_cast<float>(i) * 72.0f, -310.0f};
        const Vector2 big{50.0f + static_cast<float>(i) * 72.0f, -220.0f};
        DrawRectangleRounded({small.x - 28.0f, small.y - 28.0f, 56.0f, 56.0f}, 0.25f, 8, Color{40, 44, 52, 255});
        DrawSpriteCentered(s, small, 20.0f, 0.0f, WHITE);
        DrawSpriteCentered(s, big, 32.0f, 0.0f, WHITE);
        Label(itemNames[i], {big.x, big.y + 48.0f}, 13.0f);
    }


    // Phase 4C-1 items (inventory icons, 2x the hotbar size) and the loot bag.
    const ItemId newItems[] = {ItemId::Bow, ItemId::Arrow, ItemId::Meat, ItemId::Hide, ItemId::Fang, ItemId::Feather,
                               ItemId::Silk, ItemId::Chitin, ItemId::Shell, ItemId::Ember};
    for (int i = 0; i < 10; ++i) {
        const Vector2 pos{50.0f + static_cast<float>(i % 8) * 72.0f, -128.0f + static_cast<float>(i / 8) * 86.0f};
        DrawRectangleRounded({pos.x - 30.0f, pos.y - 30.0f, 60.0f, 60.0f}, 0.25f, 8, Color{40, 44, 52, 255});
        DrawItemIcon(*assets_, newItems[i], 0, pos, 84.0f, WHITE);
        Label(GetItemInfo(newItems[i]).name, {pos.x, pos.y + 40.0f}, 13.0f);
    }
    if (assets_->Has(sprites::kLootBag)) {
        DrawSpriteCentered(assets_->Get(assets_->Find(sprites::kLootBag)), {50.0f + 2.0f * 72.0f, -128.0f + 86.0f}, 26.0f, 0.0f, WHITE);
        Label("Loot bag", {50.0f + 2.0f * 72.0f, -128.0f + 86.0f + 40.0f}, 13.0f);
    }
    // Skill icons (hotbar size).
    for (std::size_t i = 0; i < skillIcons_.size(); ++i) {
        const Sprite& s = assets_->Get(assets_->Find(sprites::SkillIcon(skillIcons_[i])));
        const int col = static_cast<int>(i % 12);
        const int row = static_cast<int>(i / 12);
        const Vector2 pos{-560.0f + static_cast<float>(col) * 100.0f, 50.0f + static_cast<float>(row) * 110.0f};
        DrawSpriteCentered(s, pos, 34.0f, 0.0f, WHITE);
        std::string name = skillIcons_[i];
        if (name.size() > 13) name = name.substr(0, 12) + ".";
        Label(name, {pos.x, pos.y + 48.0f}, 12.0f);
    }
}

void GalleryScene::DrawPetVariants(WorldRenderer& renderer, float time) {
    if (pets_.empty()) return;
    const Pet* fox = nullptr;
    for (const Pet& p : pets_) {
        if (p.Data()->id == "red_fox") fox = &p;
    }
    if (fox == nullptr) return;
    std::vector<std::string> variants{"classic"};
    std::vector<std::string> names{"Current (Phase 3.5)"};
    std::vector<std::string> notes{"Procedural primitives"};
    for (const PetRig* rig : PetRigsFor("red_fox")) {
        variants.push_back(rig->variant);
        names.push_back(rig->name);
        notes.push_back(rig->note);
    }
    const std::string saved = renderer.PetVariant("red_fox");
    const int columns = static_cast<int>(std::min<std::size_t>(variants.size(), 4));
    const float spacing = 470.0f;
    const float x0 = -spacing * static_cast<float>(columns - 1) * 0.5f;
    struct Row {
        const char* label;
        float y;
        float scale;
        int mode;  // 0 idle, 1 run, 2 turn
    };
    const Row rows[5] = {{"1x", -405.0f, 1.0f, 0}, {"2x", -280.0f, 2.0f, 0}, {"3x", -30.0f, 3.0f, 0},
                         {"run 1.5x", 255.0f, 1.5f, 1}, {"turn 1.5x", 420.0f, 1.5f, 2}};
    for (int c = 0; c < columns; ++c) {
        const float x = x0 + spacing * static_cast<float>(c);
        renderer.SetPetVariant("red_fox", variants[static_cast<std::size_t>(c)]);
        Label(names[static_cast<std::size_t>(c)], {x, -520.0f}, 20.0f);
        Label(notes[static_cast<std::size_t>(c)], {x, -494.0f}, 13.0f);
        for (int r = 0; r < 5; ++r) {
            Pet pet = *fox;
            pet.position = {x, rows[r].y};
            pet.facing = 0.0f;
            pet.velocity = {0.0f, 0.0f};
            pet.animTime = fox->animTime + 0.31f * static_cast<float>(c);
            pet.attackAnim = r == 2 ? fox->attackAnim : 0.0f;
            pet.levelUpGlow = 0.0f;
            if (rows[r].mode == 1) pet.velocity = {pet.MoveSpeed(), 0.0f};
            if (rows[r].mode == 2) pet.facing = std::sin(simTime_ * 0.9f) * 1.3f;
            PetAnimState& anim = variantAnim_[c][r];
            anim.forceExpression = r == 2 ? static_cast<PetExpression>(forcedExpression_) : PetExpression::Auto;
            renderer.PreviewPet(pet, time, &anim, rows[r].scale);
        }
    }
    renderer.SetPetVariant("red_fox", saved);
    for (const Row& row : rows) Label(row.label, {x0 - spacing * 0.5f + 20.0f, row.y}, 16.0f);
    Label(std::string("3x expression: ") + kExpressionNames[forcedExpression_ + 1] + "  (press X)", {0.0f, 150.0f}, 15.0f);
}

void GalleryScene::DrawSkillIcons(ui::Context& ctx) {
    ClearBackground(Color{24, 27, 34, 255});
    if (db_ == nullptr) return;
    const float screenH = static_cast<float>(ctx.screenHeight);
    const float top = ctx.S(84.0f);
    const float rowH = (screenH - top - ctx.S(10.0f)) / 6.0f;
    const float big = std::min(rowH - ctx.S(26.0f), ctx.S(112.0f));
    const char* slotNames[5] = {"Basic", "Passive", "Q", "E", "F"};

    if (zoom_ > 1.5f && iconPet_ < static_cast<int>(pets_.size())) {
        // Focus: one pet, icons at 256 px (top row) and at 48 px (bottom row, the readability target).
        const PetData* pet = pets_[static_cast<std::size_t>(iconPet_)].Data();
        const std::string ids[5] = {pet->basicAttack, pet->passive, pet->skills[0], pet->skills[1], pet->skills[2]};
        const float size = std::min(ctx.S(300.0f), 256.0f);
        const float gap = ctx.S(24.0f);
        float x = (static_cast<float>(ctx.screenWidth) - 5.0f * size - 4.0f * gap) * 0.5f;
        ui::DrawTextOutlined(*ctx.font, std::string(pet->name) + "  -  " + ElementName(pet->element) + "   (keys 1-6: pet)",
                             {x, top}, ctx.S(26.0f), ui::theme::kText, ui::theme::kOutline, ctx.S(1.5f));
        for (int i = 0; i < 5; ++i, x += size + gap) {
            const SkillData* skill = db_->Skill(ids[i]);
            if (skill == nullptr) continue;
            const Sprite& s = assets_->Get(assets_->Find(sprites::SkillIcon(ids[i])));
            const float y = top + ctx.S(48.0f);
            ui::DrawSkillIconSprite(s, {x, y, size, size}, IsAuthoredSkillIcon(ids[i]), iconsGray_ ? 1.0f : 0.0f, 1.0f);
            ui::DrawTextCentered(*ctx.font, std::string(slotNames[i]) + ": " + skill->name, {x + size * 0.5f, y + size + ctx.S(18.0f)},
                                 ctx.S(18.0f), ui::theme::kTextMuted, ui::theme::kOutline, ctx.S(1.0f));
            ui::DrawSkillIconSprite(s, {x + size * 0.5f - 24.0f, y + size + ctx.S(48.0f), 48.0f, 48.0f},
                                    IsAuthoredSkillIcon(ids[i]), iconsGray_ ? 1.0f : 0.0f, 1.0f);
        }
        return;
    }

    for (std::size_t p = 0; p < pets_.size() && p < 6; ++p) {
        const PetData* pet = pets_[p].Data();
        const float y = top + rowH * static_cast<float>(p);
        if (p % 2 == 1) DrawRectangleRec({0.0f, y - ctx.S(4.0f), static_cast<float>(ctx.screenWidth), rowH}, Color{30, 34, 42, 255});
        const Color accent = CombatSystem::ElementAccent(pet->element);
        ui::DrawTextOutlined(*ctx.font, pet->name, {ctx.S(24.0f), y + big * 0.5f - ctx.S(22.0f)}, ctx.S(24.0f),
                             ui::theme::kText, ui::theme::kOutline, ctx.S(1.5f));
        ui::DrawTextOutlined(*ctx.font, ElementName(pet->element), {ctx.S(24.0f), y + big * 0.5f + ctx.S(6.0f)}, ctx.S(17.0f),
                             accent, ui::theme::kOutline, ctx.S(1.0f));

        // Large icons (review size); G toggles the grayscale test.
        const std::string ids[5] = {pet->basicAttack, pet->passive, pet->skills[0], pet->skills[1], pet->skills[2]};
        float x = ctx.S(190.0f);
        for (int i = 0; i < 5; ++i, x += big + ctx.S(20.0f)) {
            const SkillData* skill = db_->Skill(ids[i]);
            if (skill == nullptr) continue;
            const Sprite& s = assets_->Get(assets_->Find(sprites::SkillIcon(ids[i])));
            ui::DrawSkillIconSprite(s, {x, y, big, big}, IsAuthoredSkillIcon(ids[i]), iconsGray_ ? 1.0f : 0.0f, 1.0f);
            std::string label = std::string(slotNames[i]) + ": " + skill->name;
            const float fs = ctx.S(14.0f);
            while (label.size() > 4 && ui::MeasureText(*ctx.font, label, fs).x > big + ctx.S(18.0f)) label.pop_back();
            ui::DrawTextCentered(*ctx.font, label, {x + big * 0.5f, y + big + ctx.S(11.0f)}, fs, ui::theme::kTextMuted,
                                 ui::theme::kOutline, ctx.S(1.0f));
        }

        // The same icons in real HUD slots, at in-game size, each in a different state.
        x += ctx.S(24.0f);
        const float cy = y + big * 0.5f;
        for (int i = 1; i < 5; ++i) {
            const SkillData* skill = db_->Skill(ids[i]);
            if (skill == nullptr) continue;
            ui::SkillSlotView v;
            const float size = ctx.S(i == 1 ? 58.0f : 72.0f);
            v.rect = {x, cy - size * 0.5f - ctx.S(6.0f), size, size};
            v.round = i == 1;
            v.icon = &assets_->Get(assets_->Find(sprites::SkillIcon(ids[i])));
            v.iconFillsTexture = IsAuthoredSkillIcon(ids[i]);
            v.accent = CombatSystem::ElementAccent(skill->element);
            if (i > 1) {
                v.key = slotNames[i];
                v.maxRank = 5;
                v.rank = 2;
            }
            if (i == 3) {  // E: cooldown, about 60% left
                v.cooldown = 5.4f;
                v.cooldownTotal = 9.0f;
            } else if (i == 4) {  // F: not learned yet
                v.learned = false;
                v.rank = 0;
                v.unlockLevel = 10;
            }
            ui::DrawSkillSlot(ctx, v);
            x += size + ctx.S(18.0f);
        }
        ui::SkillSlotView r;
        r.rect = {x, cy - ctx.S(42.0f), ctx.S(72.0f), ctx.S(72.0f)};
        r.key = "R";
        r.maxRank = 3;
        const SkillData* ult = pet->skills[3].empty() ? nullptr : db_->Skill(pet->skills[3]);
        if (ult != nullptr) {  // Ultimate available (Phase 3.5H-D): shown ready at rank 1
            r.icon = &assets_->Get(assets_->Find(sprites::SkillIcon(ult->id)));
            r.iconFillsTexture = IsAuthoredSkillIcon(ult->id);
            r.accent = CombatSystem::ElementAccent(ult->element);
            r.rank = 1;
        } else {
            r.locked = true;
            r.learned = false;
        }
        ui::DrawSkillSlot(ctx, r);
    }
}

void GalleryScene::Draw(ui::Context& ctx, WorldRenderer& renderer, float time, float dt) {
    (void)dt;
    const float screenW = static_cast<float>(ctx.screenWidth);
    const float screenH = static_cast<float>(ctx.screenHeight);
    if (page_ == 5) {
        DrawSkillIcons(ctx);
        const Rectangle bar{0.0f, 0.0f, screenW, ctx.S(64.0f)};
        DrawRectangleRec(bar, Color{16, 20, 26, 225});
        const std::string title = std::string("ELYMON  Graphics Preview  -  ") + kPageNames[page_] + "  (" +
                                  std::to_string(page_ + 1) + "/" + std::to_string(kPageCount) + ")";
        ui::DrawTextOutlined(*ctx.font, title, {ctx.S(24.0f), ctx.S(10.0f)}, ctx.S(28.0f), ui::theme::kGold,
                             ui::theme::kOutline, ctx.S(2.0f));
        const std::string help = std::string("Large icons | real HUD size: Passive, Q ready, E cooldown, F not learned, R rank 1   ") +
                                 "G: grayscale test" + (iconsGray_ ? " (ON)" : "") + "   A/D: page   ESC: exit";
        ui::DrawTextOutlined(*ctx.font, help, {ctx.S(24.0f), ctx.S(40.0f)}, ctx.S(17.0f), ui::theme::kTextMuted,
                             ui::theme::kOutline, ctx.S(1.5f));
        return;
    }
    Camera2D cam{};
    cam.offset = {screenW * 0.5f, screenH * 0.5f + ctx.S(30.0f)};
    cam.target = pan_;
    const float closeUp = page_ == 3 ? 2.4f : 1.0f;
    cam.zoom = zoomShown_ * closeUp * screenH / 1080.0f * 0.95f;
    labelScale_ = (screenH / 1080.0f) / cam.zoom;

    ClearBackground(config_.world.greenForest.outsideColor);
    const Vector2 tl = GetScreenToWorld2D({0.0f, 0.0f}, cam);
    const Vector2 br = GetScreenToWorld2D({screenW, screenH}, cam);
    BeginMode2D(cam);
    DrawGround({tl.x, tl.y, br.x - tl.x, br.y - tl.y});
    switch (page_) {
        case 0: DrawCharacters(renderer, time); break;
        case 1: DrawEnvironment(renderer, time); break;
        case 2: DrawItems(time); break;
        case 4: DrawPetVariants(renderer, time); break;
        case 6: DrawBiomes(renderer, time); break;
        case 7: DrawWildlife(renderer, time); break;
        case 3: {
            for (std::size_t i = 0; i < pets_.size(); ++i) {
                Pet& pet = pets_[i];
                const float x = -190.0f + static_cast<float>(i % 3) * 190.0f;
                const float y = -80.0f + static_cast<float>(i / 3) * 170.0f;
                pet.position = {x, y};
                pet.velocity = {0.0f, 0.0f};
                pet.facing = (i % 2 == 0) ? 0.0f : kPi;  // both facings, to review rotation
                renderer.PreviewPet(pet, time, &listAnim_[2][i % 8]);
                Label(pet.Data()->name, {x, y + 62.0f}, 16.0f);
            }
            break;
        }
        default: break;
    }
    EndMode2D();

    // Header
    const Rectangle bar{0.0f, 0.0f, screenW, ctx.S(64.0f)};
    DrawRectangleRec(bar, Color{16, 20, 26, 225});
    const std::string title = std::string("ELYMON  Graphics Preview  -  ") + kPageNames[page_] + "  (" +
                              std::to_string(page_ + 1) + "/" + std::to_string(kPageCount) + ")";
    ui::DrawTextOutlined(*ctx.font, title, {ctx.S(24.0f), ctx.S(10.0f)}, ctx.S(28.0f), ui::theme::kGold,
                         ui::theme::kOutline, ctx.S(2.0f));
    char zoomText[64];
    std::snprintf(zoomText, sizeof(zoomText), "zoom %.1fx", zoomShown_ * closeUp);
    const std::string help = std::string(zoomText) +
                             "   A/D or arrows: page   Z: 1x/2x/3x   wheel: zoom   RMB drag: pan   R: reset   X: expression   ESC: exit";
    ui::DrawTextOutlined(*ctx.font, help, {ctx.S(24.0f), ctx.S(40.0f)}, ctx.S(17.0f), ui::theme::kTextMuted,
                         ui::theme::kOutline, ctx.S(1.5f));
    DrawText(TextFormat("%d FPS", GetFPS()), static_cast<int>(screenW - ctx.S(110.0f)), static_cast<int>(ctx.S(20.0f)),
             static_cast<int>(ctx.S(22.0f)), ui::theme::kGood);
}

}  // namespace elymon
