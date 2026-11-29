// Phase 3.5H-B: rigged SVG pets. Parts (body, head, ears, tail, crest, paws, eyes) are
// separate baked sprites driven by procedural animation and damped springs.
// Member functions of WorldRenderer; visual only, gameplay state is read, never written.

#include <algorithm>
#include <cmath>

#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Palette.h"
#include "gfx/PetRig.h"
#include "gfx/Shapes.h"
#include "render/PetPortrait.h"
#include "render/SpriteDraw.h"
#include "render/WorldRenderer.h"
#include "rlgl.h"

namespace elymon {

using namespace elymon::math;

namespace {

float WrapAngle(float a) {
    while (a > kPi) a -= kTau;
    while (a < -kPi) a += kTau;
    return a;
}

Vector2 Rot(Vector2 v, float a) {
    const float c = std::cos(a), s = std::sin(a);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}

float Hash01(unsigned& seed) {
    seed = seed * 1664525u + 1013904223u;
    return static_cast<float>((seed >> 8) & 0xFFFFu) / 65535.0f;
}

// Draws a sprite that extends behind its pivot (a tail) bent along a chain of segment
// angles: the texture is laid on a strip of quads that follows the curve.
void DrawSpriteBent(const Sprite& sprite, Vector2 pivotWorld, float radius, float baseAngle, const float* segAngles,
                    int segCount, Color tint) {
    if (sprite.texture.id == 0 || sprite.baseRadius <= 0.0f || segCount <= 0) return;
    const float k = radius / sprite.baseRadius;
    const float w = sprite.worldWidth * k;
    const float h = sprite.worldHeight * k;
    const float front = w * (1.0f - sprite.pivot.x);  // length in front of the pivot
    const float back = w * sprite.pivot.x;            // tail length behind the pivot
    const float top = -h * sprite.pivot.y;
    const float bottom = h * (1.0f - sprite.pivot.y);
    const int columns = 28;

    // Cumulative bend angle at a distance s behind the pivot (smoothly interpolated).
    auto angleAt = [&](float s) {
        if (s <= 0.0f) return baseAngle;
        const float segLen = back / static_cast<float>(segCount);
        float angle = baseAngle;
        float remaining = s;
        for (int i = 0; i < segCount && remaining > 0.0f; ++i) {
            const float part = std::min(remaining, segLen) / segLen;
            angle += segAngles[i] * part;
            remaining -= segLen;
        }
        return angle;
    };

    std::vector<Vector2> centers(columns + 1);
    std::vector<Vector2> normals(columns + 1);
    std::vector<float> us(columns + 1);
    // Column 0 = right edge of the texture (front), last column = tip (left edge).
    Vector2 p = Add(pivotWorld, Scale(FromAngle(baseAngle), front));
    float s = -front;
    const float step = w / static_cast<float>(columns);
    for (int i = 0; i <= columns; ++i) {
        const float a = angleAt(s);
        const Vector2 dir = FromAngle(a);
        centers[static_cast<std::size_t>(i)] = p;
        normals[static_cast<std::size_t>(i)] = {-dir.y, dir.x};
        us[static_cast<std::size_t>(i)] = 1.0f - static_cast<float>(i) / static_cast<float>(columns);
        if (i < columns) {
            const Vector2 nextDir = FromAngle(angleAt(s + step * 0.5f));
            p = Sub(p, Scale(nextDir, step));
            s += step;
        }
    }

    rlSetTexture(sprite.texture.id);
    rlBegin(RL_QUADS);
    rlColor4ub(tint.r, tint.g, tint.b, tint.a);
    for (int i = columns; i > 0; --i) {
        // Quad from column i (closer to the tip, smaller u) to column i-1.
        const std::size_t a = static_cast<std::size_t>(i);
        const std::size_t b = static_cast<std::size_t>(i - 1);
        const Vector2 ta = Add(centers[a], Scale(normals[a], top));
        const Vector2 ba = Add(centers[a], Scale(normals[a], bottom));
        const Vector2 tb = Add(centers[b], Scale(normals[b], top));
        const Vector2 bb = Add(centers[b], Scale(normals[b], bottom));
        rlTexCoord2f(us[a], 0.0f);
        rlVertex2f(ta.x, ta.y);
        rlTexCoord2f(us[a], 1.0f);
        rlVertex2f(ba.x, ba.y);
        rlTexCoord2f(us[b], 1.0f);
        rlVertex2f(bb.x, bb.y);
        rlTexCoord2f(us[b], 0.0f);
        rlVertex2f(tb.x, tb.y);
    }
    rlEnd();
    rlSetTexture(0);
}

void FillCircleAlpha(Vector2 c, float r, Color color, float alpha) { DrawCircleV(c, r, gfx::WithAlpha(color, alpha)); }

void RingAlpha(Vector2 c, float r, float width, Color color, float alpha) {
    DrawRing(c, std::max(0.0f, r - width), r, 0.0f, 360.0f, 64, gfx::WithAlpha(color, alpha));
}

}  // namespace

const PetRig* ApprovedPetRig(const std::string& petId) {
    const std::string variant = DefaultPetVariant(petId);
    return variant.empty() ? nullptr : FindPetRig(petId, variant);
}

void DrawPetRigStill(const AssetManager& assets, const PetRig& rig, Vector2 center, float radius, float angle,
                     float time, float run, bool headOnly) {
    const float R = radius;
    const float k = R / 30.0f;
    const float gait = time * (9.0f + 5.0f * run);
    const float breath = std::sin(time * 2.4f) * (1.0f - run);
    const float sy = 1.0f + breath * rig.motion.breathe;
    const float hop = std::fabs(std::sin(gait)) * rig.motion.hop * R * run;
    const Vector2 bodyPos{center.x, center.y - hop};
    auto B = [&](Vector2 art) { return Add(bodyPos, Rot({art.x * k, art.y * k * sy}, angle)); };
    auto get = [&](const RigPart& p) -> const Sprite& { return assets.Get(assets.Find(p.sprite)); };
    const float deg = angle * kRadToDeg;

    if (rig.paw.Valid() && !headOnly) {
        const float stride = rig.stride * run;
        const Vector2 slots[4] = {{rig.frontPaw.x, -rig.frontPaw.y}, {rig.frontPaw.x, rig.frontPaw.y},
                                  {rig.backPaw.x, -rig.backPaw.y}, {rig.backPaw.x, rig.backPaw.y}};
        const float phases[4] = {0.0f, kPi, kPi, 0.0f};
        for (int i = 0; i < 4; ++i) {
            const float step = std::sin(gait + phases[i]) * stride;
            DrawSprite(get(rig.paw), Add(center, Rot({(slots[i].x + step) * R, slots[i].y * R}, angle)), R, deg, WHITE);
        }
    }
    if (rig.tail.Valid() && !headOnly) {
        float segs[6] = {};
        const int n = std::clamp(rig.tailSegments, 1, 6);
        const float amp = Lerp(rig.motion.tailSwayDeg, rig.motion.tailRunDeg, run) * kDegToRad;
        for (int i = 0; i < n; ++i) segs[i] = std::sin(time * (2.6f + 7.0f * run) - static_cast<float>(i) * 0.7f) * amp;
        DrawSpriteBent(get(rig.tail), B(rig.tail.pivot), R, angle, segs, n, WHITE);
    }
    if (!headOnly) DrawSpriteEx(get(rig.body), B(rig.body.pivot), R, deg, WHITE, 1.0f, sy);
    if (rig.wing.Valid() && !headOnly) {
        const float open = rig.motion.wingRestDeg * kDegToRad + 0.04f * std::sin(time * 2.4f) +
                           run * rig.motion.wingFlapDeg * kDegToRad * (0.5f + 0.5f * std::sin(time * 14.0f));
        DrawSpriteEx(get(rig.wing), B(rig.wing.pivot), R, (angle + open) * kRadToDeg, WHITE, 1.0f, 1.0f, false);
        DrawSpriteEx(get(rig.wing), B({rig.wing.pivot.x, -rig.wing.pivot.y}), R, (angle - open) * kRadToDeg, WHITE, 1.0f,
                     1.0f, true);
    }
    Vector2 neck = B(rig.head.pivot);
    if (headOnly) {
        // Put the centre of the head sprite on `center`.
        const Sprite& head = get(rig.head);
        const float off = (0.5f - head.pivot.x) * head.worldWidth * (R / head.baseRadius);
        neck = Sub(center, Rot({off, 0.0f}, angle));
    }
    auto H = [&](Vector2 art) { return Add(neck, Rot({(art.x - rig.head.pivot.x) * k, (art.y - rig.head.pivot.y) * k}, angle)); };
    if (rig.ear.Valid()) {
        const float fold = rig.motion.earFlattenDeg * run * kDegToRad;
        DrawSpriteEx(get(rig.ear), H(rig.ear.pivot), R, (angle - fold) * kRadToDeg, WHITE, 1.0f, 1.0f, false);
        DrawSpriteEx(get(rig.ear), H({rig.ear.pivot.x, -rig.ear.pivot.y}), R, (angle + fold) * kRadToDeg, WHITE, 1.0f,
                     1.0f, true);
    }
    DrawSprite(get(rig.head), neck, R, deg, WHITE);
    if (rig.crest.Valid() && rig.motion.crestMode == 0) {
        const float flicker = 1.0f + 0.07f * std::sin(time * 13.0f);
        DrawSpriteEx(get(rig.crest), H(rig.crest.pivot), R, deg, WHITE, flicker, 1.0f);
    }
    if (rig.eyeOpen.Valid()) {
        const bool blink = std::fmod(time + 0.7f, 3.8f) < 0.13f && rig.eyeClosed.Valid();
        const Sprite& eye = get(blink ? rig.eyeClosed : rig.eyeOpen);
        DrawSpriteEx(eye, H(rig.eyeOpen.pivot), R, deg, WHITE, 1.0f, 1.0f, false);
        DrawSpriteEx(eye, H({rig.eyeOpen.pivot.x, -rig.eyeOpen.pivot.y}), R, deg, WHITE, 1.0f, 1.0f, true);
    }
}

void WorldRenderer::SetPetVariant(const std::string& petId, const std::string& variant) { petVariants_[petId] = variant; }

std::string WorldRenderer::PetVariant(const std::string& petId) const {
    const auto it = petVariants_.find(petId);
    if (it != petVariants_.end()) return it->second;
    const std::string approved = DefaultPetVariant(petId);
    return approved.empty() ? "classic" : approved;
}

void WorldRenderer::DrawPetAura(const Pet& pet, Vector2 ground, float R, float time) {
    if (pet.Data()->element == Element::Neutral) return;  // wild animals (Phase 4B) have no elemental aura
    const Color aura = CombatSystem::ElementAccent(pet.Data()->element);
    for (int i = 0; i < 3; ++i) {
        const float t = std::fmod(time * 0.8f + static_cast<float>(i) / 3.0f, 1.0f);
        const float a = static_cast<float>(i) * 2.1f + time * 0.6f;
        const Vector2 p = Add(ground, {std::cos(a) * R * 0.9f, std::sin(a) * R * 0.9f - t * 26.0f});
        FillCircleAlpha(p, 2.5f + (1.0f - t) * 1.5f, aura, (1.0f - t) * 0.7f);
    }
    if (pet.levelUpGlow > 0.0f) {
        const float g = Clamp(pet.levelUpGlow, 0.0f, 1.0f);
        const float grow = 1.0f - g;
        FillCircleAlpha(ground, R * 1.4f, CombatSystem::ElementColor(pet.Data()->element), 0.22f * g);
        RingAlpha(ground, R * (0.9f + 1.4f * grow), 5.0f * g + 1.0f, Color{255, 222, 110, 255}, g);
        for (int i = 0; i < 6; ++i) {
            const float a = kTau * static_cast<float>(i) / 6.0f + grow * 1.5f;
            const Vector2 p = Add(ground, {std::cos(a) * R * (0.6f + grow), std::sin(a) * R * 0.5f - grow * R * 1.6f});
            const auto star = gfx::MakeStar(p, 4, 7.0f * g + 2.0f, 2.0f * g + 0.6f, a, 1.6f, 24);
            gfx::FillFan(p, star, gfx::WithAlpha(Color{255, 246, 190, 255}, g));
        }
    }
}

void WorldRenderer::DrawRiggedPet(const Pet& pet, const PetRig& rig, float time, PetAnimState& st, float scaleMul) {
    const RigMotion& mo = rig.motion;
    const float R = pet.Radius() * palette::kPetVisualScale * scaleMul;
    const float k = R / 30.0f;  // world units per art unit

    // --- time step from the pet's own animation clock (frame-rate independent)
    float dt = pet.animTime - st.lastAnimTime;
    // A new pet, a restarted clock or a long gap (respawn) starts from a clean pose.
    const std::string petKey = rig.petId + "/" + rig.variant;
    if (st.init && (st.petKey != petKey || dt < 0.0f || dt > 0.25f)) {
        const PetExpression force = st.forceExpression;
        st = PetAnimState{};
        st.forceExpression = force;
    }
    if (!st.init) dt = 0.0f;
    dt = std::min(dt, 1.0f / 30.0f);
    if (!st.init) {
        st.petKey = petKey;
        st.init = true;
        st.bodyAngle = pet.facing;
        st.prevFacing = pet.facing;
        st.seed = 2166136261u ^ static_cast<unsigned>(rig.petId.size() * 977u + rig.variant[0]);
    }
    st.lastAnimTime = pet.animTime;

    const float speed = Length(pet.velocity);
    const float moving = Clamp(speed / 150.0f, 0.0f, 1.0f);
    const float gait = pet.animTime * (9.0f + 5.0f * moving);

    // --- turning: the head leads, the body follows a beat later
    if (dt > 0.0f) {
        const float raw = WrapAngle(pet.facing - st.prevFacing) / dt;
        st.turnRate = Lerp(st.turnRate, Clamp(raw, -12.0f, 12.0f), 1.0f - std::exp(-10.0f * dt));
    }
    st.prevFacing = pet.facing;
    st.bodyAngle += WrapAngle(pet.facing - st.bodyAngle) * (1.0f - std::exp(-11.0f * dt));
    const float headLead = Clamp(WrapAngle(pet.facing - st.bodyAngle), -mo.headLeadMax, mo.headLeadMax);

    // --- idle personality: look around, ear twitches
    st.idleTime = moving < 0.1f && pet.attackAnim <= 0.0f ? st.idleTime + dt : 0.0f;
    float lookGoal = 0.0f;
    if (st.idleTime > 2.2f) {
        st.lookTimer -= dt;
        if (st.lookTimer <= 0.0f) {
            const float r = Hash01(st.seed);
            st.lookTarget = (r < 0.35f ? -1.0f : r < 0.7f ? 1.0f : 0.0f) * mo.lookDeg * kDegToRad * (0.6f + 0.4f * Hash01(st.seed));
            st.lookTimer = 1.4f + 2.2f * Hash01(st.seed);
        }
        lookGoal = st.lookTarget;
    }
    st.headTurn.Step(lookGoal, 30.0f, 9.0f, dt);
    st.twitchTimer -= dt;
    if (st.twitchTimer <= 0.0f) {
        st.twitchSide = Hash01(st.seed) < 0.5f ? 0 : 1;
        st.twitch = 1.0f;
        st.twitchTimer = 2.0f + 4.0f * Hash01(st.seed);
    }
    st.twitch = std::max(0.0f, st.twitch - dt * 7.0f);

    // --- attack / cast / hop / breath
    const float strike = std::sin(kPi * pet.attackAnim);
    const float cast = std::sin(kPi * pet.castAnim);
    // Ultimate charge: every pet draws back while charging and eases out of the pose after the
    // release or a cancel. The cast lunge is held back until the skill actually fires.
    const float chargeGoal = pet.Charging() ? 1.0f - pet.chargeRemaining / std::max(.01f, pet.chargeTotal) : 0.0f;
    st.windup += (chargeGoal - st.windup) * (1.0f - std::exp(-22.0f * dt));
    const bool earthSlam = rig.petId == "pangolin";
    const float castPush = pet.Charging() ? 0.0f : cast;
    const float windup = earthSlam ? st.windup : 0.0f;
    const float slam = earthSlam ? castPush : 0.0f;
    const float lunge = strike * R * 0.18f + castPush * R * 0.10f + slam * R * .15f - st.windup * R * .1f;
    const float hop = std::fabs(std::sin(gait)) * mo.hop * R * moving;
    const float breath = std::sin(pet.animTime * 2.4f) * (1.0f - moving);
    const float sx = 1.0f + 0.05f * moving * std::cos(2.0f * gait) + 0.06f * strike - breath * mo.breathe * 0.4f;
    const float sy = 1.0f - 0.035f * moving * std::cos(2.0f * gait) - 0.03f * strike + breath * mo.breathe - slam * .14f + windup * .08f;

    // Snakes: the whole body sways; the head counter-rotates so it stays on target.
    float wiggle = 0.0f;
    float lateral = 0.0f;
    if (mo.slither) {
        const float w = pet.animTime * (2.2f + 6.5f * moving);
        wiggle = std::sin(w) * (0.05f + 0.10f * moving);
        lateral = std::sin(w - 1.1f) * R * (0.02f + 0.05f * moving);
    }
    const float body = st.bodyAngle + wiggle;
    const Vector2 fwd = FromAngle(body);
    const Vector2 ground = Add(Add(pet.position, Scale(fwd, lunge)), Scale({-fwd.y, fwd.x}, lateral));
    const Vector2 bodyPos{ground.x, ground.y - hop - windup * R * .2f + slam * R * .08f};
    auto B = [&](Vector2 art) { return Add(bodyPos, Rot({art.x * k * sx, art.y * k * sy}, body)); };

    DrawPetAura(pet, pet.position, R, time);

    // --- paws: planted on the ground, stepping in diagonal pairs
    if (rig.paw.Valid()) {
        const Sprite& paw = assets_->Get(assets_->Find(rig.paw.sprite));
        const float stride = rig.stride * moving;
        struct Slot {
            Vector2 at;
            float phase;
        };
        const Slot slots[4] = {{{rig.frontPaw.x, -rig.frontPaw.y}, 0.0f},
                               {{rig.frontPaw.x, rig.frontPaw.y}, kPi},
                               {{rig.backPaw.x, -rig.backPaw.y}, kPi},
                               {{rig.backPaw.x, rig.backPaw.y}, 0.0f}};
        const Vector2 feet = Add(pet.position, Scale(fwd, lunge * 0.5f));
        for (const Slot& s : slots) {
            const float step = std::sin(gait + s.phase) * stride;
            const Vector2 at = Add(feet, Rot({(s.at.x + step) * R, s.at.y * R}, body));
            const float lift = 1.0f + 0.14f * std::max(0.0f, std::cos(gait + s.phase)) * moving;
            DrawSprite(paw, at, R * lift, body * kRadToDeg, rigTint_);
        }
    }

    // --- tail: spring chain with follow-through, bent along the curve
    if (rig.tail.Valid()) {
        const int n = std::clamp(rig.tailSegments, 1, 6);
        const float swayAmp = Lerp(mo.tailSwayDeg, mo.tailRunDeg, moving) * kDegToRad;
        const float swayRate = 2.6f + 7.0f * moving;
        float prev = 0.0f;
        float segs[6] = {};
        for (int i = 0; i < n; ++i) {
            const float phase = pet.animTime * swayRate - static_cast<float>(i) * 0.7f;
            float target = std::sin(phase) * swayAmp;
            if (i == 0) target += -st.turnRate * mo.tailLag + strike * 0.25f;
            target += prev * 0.35f;
            st.tail[i].Step(target, mo.tailSpring, 9.0f, dt);
            segs[i] = st.tail[i].x;
            prev = st.tail[i].x;
        }
        DrawSpriteBent(assets_->Get(assets_->Find(rig.tail.sprite)), B(rig.tail.pivot), R, body, segs, n, rigTint_);
    }

    // --- body
    DrawSpriteEx(assets_->Get(assets_->Find(rig.body.sprite)), B(rig.body.pivot), R, body * kRadToDeg, rigTint_, sx, sy);

    // --- wings: folded and breathing at rest, flapping while moving, spread when casting
    if (rig.wing.Valid()) {
        const Sprite& wing = assets_->Get(assets_->Find(rig.wing.sprite));
        float open = mo.wingRestDeg * kDegToRad + 0.03f * std::sin(pet.animTime * 2.4f);
        if (pet.Data()->id == "snowy_owl") open += st.windup;  // wings spread through the charge
        open += moving * mo.wingFlapDeg * kDegToRad * (0.45f + 0.55f * std::sin(pet.animTime * (12.0f + 5.0f * moving)));
        open += (0.9f * cast + 0.4f * strike);
        DrawSpriteEx(wing, B(rig.wing.pivot), R, (body + open) * kRadToDeg, rigTint_, 1.0f, 1.0f, false);
        DrawSpriteEx(wing, B({rig.wing.pivot.x, -rig.wing.pivot.y}), R, (body - open) * kRadToDeg, rigTint_, 1.0f, 1.0f, true);
    }

    // --- head: leads the turn, looks around, bobs a beat after the hop, reaches on attacks
    const float headAngle = body - wiggle * 1.3f + headLead + st.headTurn.x;
    const float bob = std::sin(gait - 0.9f) * mo.headBob * R * moving + breath * R * 0.01f;
    // Snakes charging an Ultimate rear back with a flared hood, then strike forward (cast lunge).
    const float rear = mo.slither ? std::sin(std::min(1.0f, st.windup * 1.4f) * kPi * 0.5f) : 0.0f;
    const float hood = 1.0f + 0.12f * rear;
    Vector2 neck = B(rig.head.pivot);
    neck = Add(neck, Scale(FromAngle(headAngle), strike * mo.lungeHead * R + castPush * 0.08f * R - rear * 0.14f * R));
    neck.y -= bob;
    auto H = [&](Vector2 art) {
        return Add(neck, Rot({(art.x - rig.head.pivot.x) * k * hood, (art.y - rig.head.pivot.y) * k * hood}, headAngle));
    };

    // Ears: rest pose + fold back while running + lag behind head turns + random twitch.
    if (rig.ear.Valid()) {
        const Sprite& ear = assets_->Get(assets_->Find(rig.ear.sprite));
        const float fold = (mo.earFlattenDeg * moving - mo.earRestDeg) * kDegToRad;
        const float turnLag = -(st.turnRate + st.headTurn.v) * 0.035f;
        const float perk = (strike + cast) * -0.18f;  // ears snap forward on attacks
        const float twitchL = st.twitchSide == 0 ? st.twitch * 0.35f * std::sin(st.twitch * 18.0f) : 0.0f;
        const float twitchR = st.twitchSide == 1 ? st.twitch * 0.35f * std::sin(st.twitch * 18.0f) : 0.0f;
        st.earL.Step(fold + perk + turnLag + twitchL, mo.earSpring, 10.0f, dt);
        st.earR.Step(fold + perk - turnLag + twitchR, mo.earSpring, 10.0f, dt);
        // Left ear (art side -Y) points back-out: a negative rotation folds it back along the
        // skull, a positive one perks it forward. The right ear is the mirror image.
        DrawSpriteEx(ear, H(rig.ear.pivot), R, (headAngle - st.earL.x) * kRadToDeg, rigTint_, 1.0f, 1.0f, false);
        DrawSpriteEx(ear, H({rig.ear.pivot.x, -rig.ear.pivot.y}), R, (headAngle + st.earR.x) * kRadToDeg, rigTint_, 1.0f,
                     1.0f, true);
    }

    DrawSprite(assets_->Get(assets_->Find(rig.head.sprite)), neck, R * hood, headAngle * kRadToDeg, rigTint_);

    if (rig.crest.Valid() && mo.crestMode == 0) {
        const float flicker = 1.0f + 0.07f * std::sin(time * 13.0f) + 0.04f * std::sin(time * 23.0f + 1.3f);
        const float lean = (std::sin(time * 3.1f) * 6.0f - st.turnRate * 4.0f - moving * 10.0f) * kDegToRad;
        DrawSpriteEx(assets_->Get(assets_->Find(rig.crest.sprite)), H(rig.crest.pivot), R,
                     (headAngle + lean) * kRadToDeg, rigTint_, flicker, 1.0f / std::sqrt(flicker));
    } else if (rig.crest.Valid() && mo.crestMode == 2) {
        // Static crest (antlers): turns with the head, no flicker.
        DrawSpriteEx(assets_->Get(assets_->Find(rig.crest.sprite)), H(rig.crest.pivot), R * hood, headAngle * kRadToDeg, rigTint_,
                     1.0f, 1.0f);
    } else if (rig.crest.Valid() && mo.crestMode == 1) {
        // Tongue flick: shoots out and back every couple of seconds, faster when attacking.
        const float period = rear > 0.0f ? 0.32f : (pet.attackAnim > 0.0f ? 0.6f : 2.3f);
        const float t = std::fmod(pet.animTime + 0.4f, period);
        const float ext = t < 0.28f ? std::sin(kPi * std::min(1.0f, t / std::min(0.28f, period * 0.9f))) : 0.0f;
        if (ext > 0.05f) {
            const float flick = std::sin(time * 40.0f) * 8.0f * kDegToRad;
            DrawSpriteEx(assets_->Get(assets_->Find(rig.crest.sprite)), H(rig.crest.pivot), R * hood,
                         (headAngle + flick) * kRadToDeg, rigTint_, ext, 1.0f);
        }
    }

    // Eyes: expression from gameplay state (read only) or forced by the Graphics Preview.
    if (rig.eyeOpen.Valid()) {
        PetExpression expr = PetExpression::Open;
        const float cycle = 3.6f + 1.2f * std::sin(static_cast<float>(rig.petId.size() + rig.variant[0]));
        const float blinkT = std::fmod(pet.animTime + 0.7f, std::max(2.5f, cycle));
        if (pet.levelUpGlow > 0.0f) expr = PetExpression::Happy;
        else if (pet.attackAnim > 0.05f || pet.castAnim > 0.05f || pet.Charging()) expr = PetExpression::Focus;
        else if (blinkT < 0.13f || (blinkT > 0.32f && blinkT < 0.42f && static_cast<int>(pet.animTime / cycle) % 3 == 0)) {
            expr = PetExpression::Closed;  // occasional double blink
        }
        if (st.forceExpression != PetExpression::Auto) expr = st.forceExpression;
        const RigPart* eye = &rig.eyeOpen;
        if (expr == PetExpression::Closed && rig.eyeClosed.Valid()) eye = &rig.eyeClosed;
        if (expr == PetExpression::Happy && rig.eyeHappy.Valid()) eye = &rig.eyeHappy;
        if (expr == PetExpression::Focus && rig.eyeFocus.Valid()) eye = &rig.eyeFocus;
        const Sprite& eyeSprite = assets_->Get(assets_->Find(eye->sprite));
        DrawSpriteEx(eyeSprite, H(rig.eyeOpen.pivot), R * hood, headAngle * kRadToDeg, rigTint_, 1.0f, 1.0f, false);
        DrawSpriteEx(eyeSprite, H({rig.eyeOpen.pivot.x, -rig.eyeOpen.pivot.y}), R * hood, headAngle * kRadToDeg, rigTint_, 1.0f,
                     1.0f, true);
    }

    if (pet.dashing) {
        for (int i = 1; i <= 3; ++i) {
            const Vector2 back = Sub(bodyPos, Scale(fwd, R * 0.8f * static_cast<float>(i)));
            FillCircleAlpha(back, R * (0.7f - 0.15f * static_cast<float>(i)), CombatSystem::ElementColor(pet.Data()->element), 0.25f);
        }
    }
    DrawStatusVisuals(pet.status, pet.position, R, time, false, pet.Data()->element);
}

}  // namespace elymon
