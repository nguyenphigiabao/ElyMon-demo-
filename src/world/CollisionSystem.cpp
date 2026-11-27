#include "world/CollisionSystem.h"

#include <cmath>

#include "core/MathUtils.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

CollisionResult CollisionSystem::ResolveCircle(const World& world, Vector2& position, float radius, int iterations) {
    CollisionResult result;
    for (int iteration = 0; iteration < iterations; ++iteration) {
        world.QueryColliders(position, radius, scratch_);
        bool moved = false;
        for (int id : scratch_) {
            const WorldProp& prop = world.Props()[static_cast<std::size_t>(id)];
            if (!prop.active) continue;
            const float minDistance = radius + prop.colliderRadius;
            const Vector2 delta = Sub(position, prop.position);
            const float distSq = LengthSq(delta);
            ++result.tested;
            if (distSq >= minDistance * minDistance) continue;

            const float dist = std::sqrt(distSq);
            const Vector2 normal = dist > 1e-4f ? Scale(delta, 1.0f / dist) : Vector2{1.0f, 0.0f};
            position = Add(prop.position, Scale(normal, minDistance));
            ++result.contacts;
            moved = true;
        }
        ClampToBounds(world, position, radius);
        if (!moved) break;
    }
    return result;
}

bool CollisionSystem::Overlaps(const World& world, Vector2 position, float radius, float tolerance) {
    world.QueryColliders(position, radius, scratch_);
    for (int id : scratch_) {
        const WorldProp& prop = world.Props()[static_cast<std::size_t>(id)];
        if (!prop.active) continue;
        const float minDistance = radius + prop.colliderRadius - tolerance;
        if (DistanceSq(position, prop.position) < minDistance * minDistance) return true;
    }
    return false;
}

void CollisionSystem::ClampToBounds(const World& world, Vector2& position, float radius) {
    const Rectangle b = world.Bounds();
    position.x = Clamp(position.x, b.x + radius, b.x + b.width - radius);
    position.y = Clamp(position.y, b.y + radius, b.y + b.height - radius);
}

}  // namespace elymon
