#include <cmath>
#include "render/WorldRenderer.h"
#include "systems/CombatSystem.h"
#include "combat/StatusEffects.h"
#include "core/MathUtils.h"
#include "gfx/Shapes.h"

namespace elymon {
using namespace math;
void WorldRenderer::DrawElementProjectile(const Projectile& p, float time) {
    const float angle = std::atan2(p.velocity.y, p.velocity.x) * kRadToDeg;
    if (p.element == Element::Earth) {
        DrawVfxSprite(VfxSprite::EarthRock, p.position, p.radius * 2.5f, p.spin * 65.0f, WHITE);
    } else if (p.look == ProjectileLook::TidalWave) {
        // Crest scales with the full gameplay hit width; the body streams behind its leading edge.
        DrawVfxSprite(VfxSprite::WaterWave, p.position, p.radius * 1.65f,
                      angle + 90.0f, WHITE, {0.5f, 0.08f});
        for (int i = 0; i < 3; ++i) {
            const Vector2 back = Sub(p.position, Scale(Normalize(p.velocity), 30.0f + 24.0f * i));
            DrawVfxSprite(VfxSprite::WaterRipple, back, p.radius * (1.5f - i * 0.2f), angle,
                          Color{180, 255, 255, static_cast<unsigned char>(110 - 25 * i)});
        }
    } else {
        const bool basic = p.look == ProjectileLook::Bubble;
        DrawVfxSprite(basic ? VfxSprite::WaterOrb : VfxSprite::WaterJet, p.position,
                      p.radius * (basic ? 2.5f : 3.0f), basic ? time * 30.0f : angle, WHITE);
    }
}

void WorldRenderer::DrawStormZone(const GroundZone& z, float fade, float time) {
    DrawCircleV(z.position, z.radius, gfx::WithAlpha(Color{35, 66, 130, 255}, 0.13f * fade));
    for (int i = 0; i < 8; ++i) {
        const float angle = i * 45.0f + time * 8.0f;
        DrawRing(z.position, z.radius - 2.0f, z.radius, angle, angle + 29.0f, 12,
                 gfx::WithAlpha(Color{157, 211, 255, 255}, fade * 0.6f));
        const Vector2 at = Add(z.position, Scale(FromAngle(i * kTau / 8.0f + time * 0.15f), z.radius * 0.7f));
        DrawVfxSprite(VfxSprite::Mist, at, z.radius * 0.65f, angle,
                      gfx::WithAlpha(Color{91, 112, 175, 255}, fade * 0.23f));
        if ((static_cast<int>(time * 13.0f) + i) % 4 == 0)
            DrawVfxSprite(VfxSprite::ElectricArc, at, 40.0f, angle, gfx::WithAlpha(WHITE, fade * 0.8f));
    }
}

void WorldRenderer::DrawElementStatus(const StatusEffects& s, Vector2 p, float r, float time, Element e) {
    if (e == Element::Water) {
        if (s.Has(StatusType::Shield)) {
            DrawVfxSprite(VfxSprite::WaterShield, p, (r + 12.0f) * 2.0f, 0, Color{255,255,255,175});
            DrawVfxSprite(VfxSprite::WaterRipple, p, (r + 14.0f) * 2.0f, time * 35, Color{255,255,255,190});
        }
        if (s.Has(StatusType::Regeneration)) {
            const float t = std::fmod(time * 0.7f, 1.0f);
            DrawVfxSprite(VfxSprite::WaterRipple, p, r * (1.2f + t), 0, gfx::WithAlpha(WHITE, 1 - t));
            DrawVfxSprite(VfxSprite::WaterSplash, {p.x, p.y - r * t}, r * 0.5f, 0, gfx::WithAlpha(WHITE, 1 - t));
        }
    }
    if (e == Element::Earth && (s.Has(StatusType::Shield) || s.Has(StatusType::Fortify))) {
        for (int i = 0; i < 6; ++i) {
            const float a = time * 0.5f + i * kTau / 6;
            const Vector2 at = Add(p, {std::cos(a) * (r + 8), std::sin(a) * (r + 8)});
            DrawVfxSprite(VfxSprite::EarthRock, at, s.Has(StatusType::Shield) ? r * 0.8f : r * 0.45f, a * kRadToDeg, WHITE);
        }
    }
    if (e == Element::Lightning && (s.Has(StatusType::Haste) || s.Has(StatusType::Overcharge))) {
        const int n = s.Has(StatusType::Overcharge) ? 4 : 2;
        for (int i = 0; i < n; ++i) {
            const float a = std::floor(time * 12) * 0.7f + i * kTau / n;
            DrawVfxSprite(VfxSprite::ElectricArc, Add(p, Scale(FromAngle(a), r * 0.8f)), r * 1.2f, a * kRadToDeg, WHITE);
        }
    }
}
} // namespace elymon
