#include "render/WorldRenderer.h"
#include "core/GameSession.h"
#include "core/MathUtils.h"
#include "gfx/Shapes.h"
#include "world/World.h"
#include <algorithm>
#include <cmath>

namespace elymon {
using namespace math;
void WorldRenderer::DrawIgnitedProps(const GameSession& session, const World& world) {
    // Use the renderer's existing visible set; no world-wide scan or asset loads.
    for (int id : visible_) {
        const WorldProp& p = world.Props()[static_cast<std::size_t>(id)];
        if (!p.active) continue;
        const GroundZone* fire = nullptr;
        for (const auto& z : session.Combat().Zones()) {
            if (z.visual != 4 || std::find(z.burningProps.begin(), z.burningProps.end(), id) == z.burningProps.end()) continue;
            if (fire == nullptr || z.remaining > fire->remaining) fire = &z;
        }
        if (fire == nullptr) continue;
        const float fade = std::min({1.0f, fire->age / 0.12f, fire->remaining / 0.6f});
        const float r = std::clamp(p.radius * 0.65f, 18.0f, 90.0f);
        // Warm surface glow and individual flames on the log/rock/canopy.
        DrawVfxSprite(VfxSprite::SoftGlow, p.position, r * 2.5f, 0.0f,
                      gfx::WithAlpha(Color{255, 117, 35, 255}, fade * 0.3f));
        const int count = p.kind == PropKind::Tree ? 7 : 4;
        for (int i = 0; i < count; ++i) {
            const float a = static_cast<float>(i) * 2.4f + p.phase;
            const Vector2 at = Add(p.position, {std::cos(a) * r * 0.7f, std::sin(a) * r * 0.55f});
            const int frame = (static_cast<int>(fire->age * 16.0f) + i) % 3;
            const float height = (28.0f + r * 0.3f) * (0.85f + 0.15f * std::sin(fire->age * 12.0f + i));
            DrawVfxSprite(static_cast<VfxSprite>(static_cast<int>(VfxSprite::Flame1) + frame), at, height, -90.0f,
                          gfx::WithAlpha(WHITE, fade), {0.1f, 0.5f});
        }
    }
}
}  // namespace elymon
