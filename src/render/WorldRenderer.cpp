#include "render/WorldRenderer.h"

#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "core/Paths.h"
#include "entities/Player.h"
#include "gfx/Palette.h"
#include "gfx/ProceduralArt.h"
#include "gfx/Shapes.h"
#include "render/SpriteDraw.h"
#include "systems/EffectsSystem.h"
#include "systems/ResourceSystem.h"
#include "ui/UI.h"
#include "world/CameraController.h"

namespace elymon {

using namespace elymon::math;

namespace {

const char* BaseSpriteId(PropKind kind) {
    switch (kind) {
        case PropKind::LeafDecal: return sprites::kLeaf;
        case PropKind::GrassTuft: return sprites::kGrass;
        case PropKind::Flower: return sprites::kFlower;
        case PropKind::Pebble: return sprites::kPebble;
        case PropKind::Log: return sprites::kLog;
        case PropKind::Bush: return sprites::kBush;
        case PropKind::Rock: return sprites::kRock;
        case PropKind::Tree: return sprites::kTree;
        default: return nullptr;
    }
}

constexpr Color kDebugCollider{255, 64, 64, 255};

float Segment(float p, float a, float b) { return Clamp((p - a) / (b - a), 0.0f, 1.0f); }
float EaseOut(float t) { return 1.0f - (1.0f - t) * (1.0f - t); }
float EaseIn(float t) { return t * t; }
float EaseInOut(float t) { return t < 0.5f ? 2.0f * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) * 0.5f; }
float EaseOutBack(float t) {
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    return 1.0f + c3 * std::pow(t - 1.0f, 3.0f) + c1 * std::pow(t - 1.0f, 2.0f);
}

// Rotation of the held tool relative to the resting pose (radians, + = outward/clockwise).
// Each tool has its own rhythm: sword = wide horizontal slash, axe = heavy chop,
// pickaxe = big overhead strike with a hold.
float SwingOffset(ToolKind tool, float p) {
    switch (tool) {
        case ToolKind::Sword:
            if (p < 0.3f) return Lerp(0.0f, 1.2f, EaseOut(Segment(p, 0.0f, 0.3f)));
            if (p < 0.55f) return Lerp(1.2f, -1.45f, EaseInOut(Segment(p, 0.3f, 0.55f)));
            return Lerp(-1.45f, 0.0f, EaseInOut(Segment(p, 0.55f, 1.0f)));
        case ToolKind::Axe:
            if (p < 0.35f) return Lerp(0.0f, 1.5f, EaseOut(Segment(p, 0.0f, 0.35f)));
            if (p < 0.55f) return Lerp(1.5f, -0.45f, EaseIn(Segment(p, 0.35f, 0.55f)));
            if (p < 0.72f) return -0.45f;
            return Lerp(-0.45f, 0.0f, EaseInOut(Segment(p, 0.72f, 1.0f)));
        case ToolKind::Pickaxe:
            if (p < 0.4f) return Lerp(0.0f, 1.95f, EaseOut(Segment(p, 0.0f, 0.4f)));
            if (p < 0.6f) return Lerp(1.95f, -0.25f, EaseIn(Segment(p, 0.4f, 0.6f)));
            if (p < 0.75f) return -0.25f;
            return Lerp(-0.25f, 0.0f, EaseInOut(Segment(p, 0.75f, 1.0f)));
        default: return 0.0f;
    }
}

constexpr float kToolRestAngle = 0.12f;
constexpr float kHandAngle = 0.94f;  // where the right hand sits around the body (radians)

}  // namespace

void WorldRenderer::Init(const AssetManager& assets, const GreenForestConfig& forest) {
    assets_ = &assets;
    forest_ = forest;
    vfxAtlas_.Build(Paths::Assets());
    shadow_ = assets.Find(sprites::kShadow);
    softGlow_ = assets.Find(sprites::kSoftGlow);
    trunk_ = assets.Find(sprites::kTreeTrunk);
    playerBody_ = assets.Find(sprites::kPlayerBody);
    playerHandLeft_ = assets.Find(sprites::kPlayerHandLeft);
    playerHandRight_ = assets.Find(sprites::kPlayerHandRight);

    for (int k = 0; k < static_cast<int>(PropKind::Count); ++k) {
        const PropKind kind = static_cast<PropKind>(k);
        auto& slots = propSprites_[static_cast<std::size_t>(k)];
        slots.fill(kInvalidSprite);
        if (kind == PropKind::GroundPatch) {
            slots.fill(softGlow_);
            continue;
        }
        const char* base = BaseSpriteId(kind);
        if (base == nullptr) continue;
        for (int v = 0; v < VariantCount(kind) && v < 3; ++v) {
            slots[static_cast<std::size_t>(v)] = assets.Find(sprites::Variant(base, v));
        }
    }
    for (int t = 0; t < 3; ++t) {
        for (int tier = 0; tier < kTierCount; ++tier) {
            toolSprites_[static_cast<std::size_t>(t)][static_cast<std::size_t>(tier)] =
                assets.Find(sprites::ToolSpriteId(static_cast<ToolKind>(t), tier));
        }
    }
    InitCombatArt(assets);
}

SpriteHandle WorldRenderer::PropSprite(const WorldProp& prop) const {
    const auto& slots = propSprites_[static_cast<std::size_t>(prop.kind)];
    return slots[std::min<std::size_t>(prop.variant, slots.size() - 1)];
}

void WorldRenderer::DrawShadow(Vector2 position, float radius, float alpha) {
    DrawSprite(assets_->Get(shadow_), position, radius, 0.0f, gfx::WithAlpha(palette::kShadowTint, std::min(1.0f, alpha * 1.15f)));
}

void WorldRenderer::DrawGroundProp(const WorldProp& prop, float time) {
    const Sprite& sprite = assets_->Get(PropSprite(prop));
    switch (prop.kind) {
        case PropKind::GroundPatch: {
            const Color base = prop.variant == 0 ? forest_.lightPatchColor : forest_.darkPatchColor;
            DrawSprite(sprite, prop.position, prop.radius, 0.0f, gfx::WithAlpha(base, forest_.patchAlpha));
            break;
        }
        case PropKind::LeafDecal:
            DrawSprite(sprite, prop.position, prop.radius, prop.rotation, gfx::WithAlpha(WHITE, forest_.leafDecalAlpha));
            break;
        case PropKind::GrassTuft: {
            const float sway = std::sin(time * 1.6f + prop.phase) * 4.0f;
            DrawSprite(sprite, prop.position, prop.radius, prop.rotation + sway, WHITE);
            break;
        }
        default:
            DrawSprite(sprite, prop.position, prop.radius, prop.rotation, WHITE);
            break;
    }
}

void WorldRenderer::Render(const World& world, const CameraController& camera, const RenderScene& scene, float time,
                           float dt, bool debug) {
    stats_ = WorldRenderStats{};
    if (assets_ == nullptr) return;
    const Player* player = scene.player;

    const auto& props = world.Props();
    if (canopyAlpha_.size() != props.size()) canopyAlpha_.assign(props.size(), 1.0f);

    const Rectangle view = camera.VisibleWorldRect(48.0f);
    world.QueryVisible(view, visible_);
    stats_.candidates = static_cast<int>(visible_.size());

    // Only keep props whose visual bounds really touch the screen.
    std::size_t kept = 0;
    for (int id : visible_) {
        const WorldProp& p = props[static_cast<std::size_t>(id)];
        const float r = p.radius * 1.2f;
        if (RectsOverlap(view, {p.position.x - r, p.position.y - r, r * 2.0f, r * 2.0f})) visible_[kept++] = id;
    }
    visible_.resize(kept);
    stats_.drawn = static_cast<int>(kept);

    // Per-node visual state: hit shake and the pop-in after respawning.
    auto nodeOf = [&](int id) -> const ResourceNode* {
        return scene.resources != nullptr ? scene.resources->NodeForProp(id) : nullptr;
    };
    auto shakeOffset = [&](const ResourceNode* node) -> Vector2 {
        if (node == nullptr || node->shake <= 0.0f) return {0.0f, 0.0f};
        const float amount = node->shake * 5.0f * std::sin(time * 60.0f);
        return Scale(FromAngle(node->shakeAngle), amount);
    };
    auto growScale = [](const ResourceNode* node) {
        return node == nullptr ? 1.0f : std::max(0.05f, EaseOutBack(Clamp(node->regrow, 0.0f, 1.0f)));
    };

    BeginMode2D(camera.RenderCamera());  // shaken view for drawing only

    // 1. Ground
    const Rectangle bounds = world.Bounds();
    DrawRectangleRec(bounds, forest_.groundColor);
    for (const PropKind pass : {PropKind::GroundPatch, PropKind::LeafDecal, PropKind::Pebble, PropKind::GrassTuft,
                                PropKind::Flower}) {
        for (int id : visible_) {
            const WorldProp& p = props[static_cast<std::size_t>(id)];
            if (p.kind == pass) DrawGroundProp(p, time);
        }
    }
    DrawRectangleLinesEx(Expand(bounds, 9.0f), 18.0f, forest_.borderColor);
    if (world.HasTrainingGround()) DrawTrainingGround(world, scene.font);
    if (scene.effects != nullptr) DrawVfx(*scene.effects, VfxLayer::Ground);  // scorch marks, frost, puddles
    if (scene.session != nullptr) {
        DrawZones(*scene.session, time);
        DrawMarkers(*scene.session, time);
        DrawIndicators(*scene.session, time);
    }

    // 2. Soft shadows (light comes from the top-left)
    for (int id : visible_) {
        const WorldProp& p = props[static_cast<std::size_t>(id)];
        DrawPropShadow(p, growScale(nodeOf(id)));
    }
    if (player != nullptr) {
        DrawShadow({player->Position().x + 5.0f, player->Position().y + 8.0f}, player->Radius() * 1.3f, 0.30f);
    }
    if (scene.session != nullptr && scene.session->HasPet() && !scene.session->ActivePet().IsKnockedOut()) {
        const Pet& pet = scene.session->ActivePet();
        DrawShadow({pet.position.x + 4.0f, pet.position.y + 7.0f}, pet.Radius() * palette::kPetVisualScale * 1.25f, 0.30f);
    }

    // 3. Objects at ground level: bushes, logs, rocks, tree trunks / stumps
    for (int id : visible_) {
        const WorldProp& p = props[static_cast<std::size_t>(id)];
        const ResourceNode* node = nodeOf(id);
        DrawObjectProp(p, Add(p.position, shakeOffset(node)), growScale(node), time);
    }

    // 4. Training targets, pet, player, projectiles, particles and pulses
    if (scene.effects != nullptr) DrawVfx(*scene.effects, VfxLayer::Under);
    if (scene.session != nullptr) {
        DrawUnits(*scene.session, time);
        if (scene.session->HasPet() && !scene.session->ActivePet().IsKnockedOut()) {
            DrawPet(scene.session->ActivePet(), time);
        }
    }
    if (player != nullptr) {
        DrawPlayer(*player, scene.item, scene.toolTier, scene.session);
        DrawStatusVisuals(player->Status(), player->Position(), player->Radius(), time, false,
                          scene.session && scene.session->HasPet() ? scene.session->ActivePet().Data()->element : Element::Neutral);
    }
    if (scene.session != nullptr) DrawProjectiles(*scene.session, time);
    if (scene.effects != nullptr) {
        DrawEffectsBelowCanopy(*scene.effects);
        DrawCombatEffects(*scene.effects);
        DrawVfx(*scene.effects, VfxLayer::Over);
    }

    // 5. Tree canopies above everything; they fade when the player walks underneath.
    const float fadeStep = dt * 4.0f;
    for (int id : visible_) {
        const WorldProp& p = props[static_cast<std::size_t>(id)];
        if (p.kind != PropKind::Tree || !p.active) continue;
        const ResourceNode* node = nodeOf(id);
        float target = 1.0f;
        if (player != nullptr) {
            const float reach = p.radius * 0.9f + player->Radius() * 0.5f;
            if (DistanceSq(player->Position(), p.position) < reach * reach) target = forest_.canopyFadeAlpha;
        }
        float& alpha = canopyAlpha_[static_cast<std::size_t>(id)];
        alpha = Approach(alpha, target, fadeStep);
        const float shake = node != nullptr ? node->shake : 0.0f;
        DrawCanopy(p, Add(p.position, Scale(shakeOffset(node), 0.6f)), growScale(node), alpha, time, shake);
    }

    // 6. Big flashes above the canopy, then health bars and floating "+3 Wood" texts.
    if (scene.session != nullptr) DrawIgnitedProps(*scene.session, world);
    if (scene.effects != nullptr) DrawVfx(*scene.effects, VfxLayer::Top);
    if (scene.session != nullptr) DrawOverheadBars(*scene.session, scene.font, time);
    if (scene.effects != nullptr && scene.font != nullptr) DrawFloatingTexts(*scene.effects, *scene.font);

    // 7. Debug: collision circles (F3)
    if (debug) {
        for (int id : visible_) {
            const WorldProp& p = props[static_cast<std::size_t>(id)];
            if (p.colliderRadius > 0.0f && p.active) {
                DrawCircleLines(static_cast<int>(p.position.x), static_cast<int>(p.position.y), p.colliderRadius,
                                kDebugCollider);
            }
        }
        if (player != nullptr) {
            DrawCircleLines(static_cast<int>(player->Position().x), static_cast<int>(player->Position().y),
                            player->Radius(), YELLOW);
        }
    }

    EndMode2D();
}

void WorldRenderer::DrawPropShadow(const WorldProp& p, float g) {
    if (!p.active && p.kind != PropKind::Tree) return;
    switch (p.kind) {
        case PropKind::Tree:
            if (p.active) {
                DrawShadow({p.position.x + p.radius * 0.10f, p.position.y + p.radius * 0.14f}, p.radius * 1.05f * g, 0.26f);
            }
            break;
        case PropKind::Rock:
            DrawShadow({p.position.x + p.radius * 0.14f, p.position.y + p.radius * 0.18f}, p.radius * 1.15f * g, 0.32f);
            break;
        case PropKind::Bush:
        case PropKind::Log:
            DrawShadow({p.position.x + p.radius * 0.10f, p.position.y + p.radius * 0.14f}, p.radius * 1.1f * g, 0.22f);
            break;
        default: break;
    }
}

void WorldRenderer::DrawObjectProp(const WorldProp& p, Vector2 pos, float g, float time) {
    if (p.kind == PropKind::Bush) {
        const float breathe = 1.0f + 0.02f * std::sin(time * 1.3f + p.phase);
        DrawSprite(assets_->Get(PropSprite(p)), pos, p.radius * breathe, 0.0f, WHITE);
    } else if (p.kind == PropKind::Rock && p.active) {
        DrawSprite(assets_->Get(PropSprite(p)), pos, p.radius * g, 0.0f, WHITE);
    } else if (p.kind == PropKind::Log && p.active) {
        DrawSprite(assets_->Get(PropSprite(p)), pos, p.radius * g, p.rotation, WHITE);
    } else if (p.kind == PropKind::Tree) {
        // A chopped tree leaves its stump until it grows back.
        const Color tint = p.active ? WHITE : Color{190, 175, 160, 255};
        DrawSprite(assets_->Get(trunk_), pos, p.colliderRadius * (p.active ? 1.1f : 0.9f), p.rotation, tint);
    }
}

void WorldRenderer::DrawCanopy(const WorldProp& p, Vector2 pos, float g, float alpha, float time, float shake) {
    // Wind: a slow drift plus a tiny rotation; the canopy is never rotated far, so its
    // baked top-left lighting stays consistent with the rest of the world.
    const float wind = std::sin(time * 0.7f + p.phase);
    float sway = wind * 1.0f + shake * 6.0f * std::sin(time * 45.0f);
    const Vector2 drift{wind * p.radius * 0.012f, std::sin(time * 0.9f + p.phase * 1.3f) * p.radius * 0.006f};
    const float breathe = 1.0f + 0.008f * std::sin(time * 1.1f + p.phase);
    DrawSprite(assets_->Get(PropSprite(p)), Add(pos, drift), p.radius * g * breathe, sway, gfx::WithAlpha(WHITE, alpha));
}

void WorldRenderer::PreviewProp(const WorldProp& p, float time, bool withShadow) {
    if (assets_ == nullptr) return;
    switch (p.kind) {
        case PropKind::GroundPatch:
        case PropKind::LeafDecal:
        case PropKind::GrassTuft:
        case PropKind::Flower:
        case PropKind::Pebble: DrawGroundProp(p, time); return;
        default: break;
    }
    if (withShadow) DrawPropShadow(p, 1.0f);
    DrawObjectProp(p, p.position, 1.0f, time);
    if (p.kind == PropKind::Tree && p.active) DrawCanopy(p, p.position, 1.0f, 1.0f, time, 0.0f);
}

void WorldRenderer::PreviewPlayer(const Player& player, HeldItem item, int tier, float time) {
    if (assets_ == nullptr) return;
    DrawShadow({player.Position().x + 5.0f, player.Position().y + 8.0f}, player.Radius() * 1.3f, 0.30f);
    DrawPlayer(player, item, tier, nullptr);
    DrawStatusVisuals(player.Status(), player.Position(), player.Radius(), time);
}

void WorldRenderer::PreviewPet(const Pet& pet, float time, PetAnimState* anim, float scaleMul) {
    if (assets_ == nullptr || !pet.Valid()) return;
    DrawShadow({pet.position.x + 4.0f * scaleMul, pet.position.y + 7.0f * scaleMul},
               pet.Radius() * palette::kPetVisualScale * 1.25f * scaleMul, 0.30f);
    DrawPet(pet, time, anim, scaleMul);
}

void WorldRenderer::PreviewUnit(const Unit& unit, float time) {
    if (assets_ == nullptr) return;
    DrawUnit(unit, time);
}

void WorldRenderer::DrawEffectsBelowCanopy(const EffectsSystem& effects) {
    for (const Particle& p : effects.Particles()) {
        if (!p.alive || p.sprite != VfxSprite::None) continue;  // v2 particles: DrawVfx
        const float t = p.life / p.maxLife;
        const Color c = gfx::WithAlpha(p.color, std::min(1.0f, t * 1.6f));
        const float size = p.size * (0.6f + 0.4f * t);
        if (p.square) {
            DrawRectanglePro({p.position.x, p.position.y, size * 1.6f, size * 1.6f}, {size * 0.8f, size * 0.8f},
                             p.angle * kRadToDeg, c);
        } else {
            DrawCircleV(p.position, size, c);
        }
    }
    for (const RingPulse& r : effects.Rings()) {
        const float t = 1.0f - r.life / r.maxLife;  // 0 -> 1
        const float radius = r.maxRadius * EaseOut(t);
        const float width = 7.0f * (1.0f - t) + 1.5f;
        DrawRing(r.position, std::max(0.0f, radius - width), radius, 0.0f, 360.0f, 64,
                 gfx::WithAlpha(r.color, 0.85f * (1.0f - t)));
    }
}

void WorldRenderer::DrawFloatingTexts(const EffectsSystem& effects, const Font& font) {
    for (const FloatingText& t : effects.Texts()) {
        const float age = 1.0f - t.life / t.maxLife;  // 0 -> 1
        const float alpha = age < 0.6f ? 1.0f : 1.0f - (age - 0.6f) / 0.4f;
        const float pop = age < 0.15f ? 0.7f + 0.3f * EaseOutBack(age / 0.15f) : 1.0f;
        ui::DrawTextCentered(font, t.text, t.position, t.size * pop, gfx::WithAlpha(t.color, alpha),
                             gfx::WithAlpha(ui::theme::kOutline, alpha), 2.5f);
    }
}

void WorldRenderer::DrawPlayer(const Player& player, HeldItem item, int tier, const GameSession* session) {
    const ToolKind tool = ToolOf(item);
    const Vector2 pos = player.Position();
    const float R = player.Radius();
    const float facing = player.Facing();
    const float facingDeg = facing * kRadToDeg;
    const float t = player.AnimTime();
    const float p = player.IsSwinging() ? player.SwingProgress() : 0.0f;
    const float k = R / sprites::kPlayerBodyRadius;

    // Idle breathing and walking sway shared by both hands.
    const float walk = std::sin(player.WalkPhase()) * R * 0.18f * player.MoveBlend();
    const float idle = std::sin(t * 2.2f) * R * 0.03f * (1.0f - player.MoveBlend());
    Vector2 leftLocal{R * 0.62f + walk + idle, -R * 0.84f};
    Vector2 rightLocal{R * 0.62f - walk + idle, R * 0.84f};

    const bool holdingTool = IsTool(item) && tool != ToolKind::Hands;
    float toolAngle = kToolRestAngle;
    const float eat = session != nullptr ? session->EatAnim() : 0.0f;
    const float shoot = session != nullptr ? session->FeederAnim() : 0.0f;
    if (item == HeldItem::Apple) {
        // Apple in the right hand; eating brings it to the mouth.
        const float bite = std::sin(kPi * Clamp(eat, 0.0f, 1.0f));
        rightLocal = Lerp(rightLocal, Vector2{R * 0.95f, R * 0.12f}, bite);
    } else if (item == HeldItem::Feeder) {
        // Crossbow held forward with both hands; it kicks back when fired.
        const float kick = std::sin(kPi * Clamp(shoot, 0.0f, 1.0f)) * R * 0.18f;
        rightLocal = {R * 0.7f - kick + idle, R * 0.42f};
        leftLocal = {R * 1.15f - kick + idle, R * 0.05f};
    } else if (holdingTool) {
        const float offset = player.IsSwinging() ? SwingOffset(tool, p) : 0.0f;
        toolAngle = kToolRestAngle + offset;
        float handDist = R * 1.04f;
        if (tool == ToolKind::Pickaxe && player.IsSwinging()) handDist += R * 0.22f * std::sin(kPi * Segment(p, 0.4f, 0.8f));
        if (tool == ToolKind::Axe && player.IsSwinging()) handDist += R * 0.14f * std::sin(kPi * Segment(p, 0.35f, 0.75f));
        rightLocal = Scale(FromAngle(kHandAngle + offset * 0.55f), handDist);
        rightLocal.x += idle;
    } else if (player.IsSwinging()) {
        // Punch: hands alternate, the punching hand shoots forward.
        const float ext = std::sin(kPi * Clamp(p / 0.85f, 0.0f, 1.0f));
        Vector2& hand = (player.SwingCount() % 2 == 0) ? leftLocal : rightLocal;
        hand.x += R * 0.62f * ext;
        hand.y *= 1.0f - 0.45f * ext;
    }

    const Vector2 leftHand = Add(pos, Rotate(leftLocal, facing));
    const Vector2 rightHand = Add(pos, Rotate(rightLocal, facing));

    // Body first; tools and hands overlap its edge (they are in front of the explorer).
    const float breathe = 1.0f + 0.015f * std::sin(t * 2.4f);
    const float bodyBob = std::fabs(std::sin(player.WalkPhase())) * R * 0.04f * player.MoveBlend();
    DrawSprite(assets_->Get(playerBody_), {pos.x, pos.y - bodyBob}, R * breathe, facingDeg, WHITE);

    if (holdingTool) {
        const std::size_t ti = static_cast<std::size_t>(ToolIndex(tool));
        const Sprite& sprite = assets_->Get(toolSprites_[ti][static_cast<std::size_t>(std::clamp(tier, 0, kTierCount - 1))]);
        const float length = sprite.baseRadius * 2.0f * k;

        // Sword slash trail during the strike.
        if (tool == ToolKind::Sword && player.IsSwinging() && p > 0.3f && p < 0.7f) {
            const float a1 = facing + toolAngle;
            const float a0 = facing + kToolRestAngle + SwingOffset(tool, std::max(0.3f, p - 0.14f));
            const int steps = 10;
            for (int i = 0; i < steps; ++i) {
                const float u0 = static_cast<float>(i) / steps;
                const float u1 = static_cast<float>(i + 1) / steps;
                const float b0 = Lerp(a0, a1, u0);
                const float b1 = Lerp(a0, a1, u1);
                const Color c = gfx::WithAlpha(WHITE, 0.55f * u1 * (1.0f - Segment(p, 0.55f, 0.7f)));
                const Vector2 i0 = Add(rightHand, Scale(FromAngle(b0), length * 0.45f));
                const Vector2 o0 = Add(rightHand, Scale(FromAngle(b0), length * 0.98f));
                const Vector2 i1 = Add(rightHand, Scale(FromAngle(b1), length * 0.45f));
                const Vector2 o1 = Add(rightHand, Scale(FromAngle(b1), length * 0.98f));
                gfx::FillTriangle(i0, o0, o1, c);
                gfx::FillTriangle(i0, o1, i1, c);
            }
        }
        DrawSprite(sprite, rightHand, sprite.baseRadius * k, (facing + toolAngle) * kRadToDeg, WHITE);
    }

    if (item == HeldItem::Feeder) {
        const Sprite& bow = assets_->Get(feeder_);
        DrawSprite(bow, rightHand, bow.baseRadius * k * 1.15f, facingDeg, WHITE);
    }
    const float handRadius = R * (sprites::kHandRadius / sprites::kPlayerBodyRadius);
    DrawSprite(assets_->Get(playerHandLeft_), leftHand, handRadius, facingDeg, WHITE);
    DrawSprite(assets_->Get(playerHandRight_), rightHand, handRadius, facingDeg, WHITE);
    if (item == HeldItem::Apple && session != nullptr && session->GetPlayer().Items().apples > 0) {
        const float shrink = 1.0f - 0.5f * Clamp(eat, 0.0f, 1.0f);
        const Vector2 applePos = Add(rightHand, Rotate({R * 0.18f, 0.0f}, facing));
        DrawSprite(assets_->Get(apple_), applePos, R * 0.36f * shrink, 0.0f, WHITE);
    }

}

}  // namespace elymon
