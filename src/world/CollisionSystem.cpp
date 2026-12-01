#include "world/CollisionSystem.h"

#include <cmath>

#include "core/MathUtils.h"
#include "world/World.h"

namespace elymon {

using namespace elymon::math;

CollisionResult CollisionSystem::ResolveCircle(const World& world, Vector2& position, float radius, int iterations) {
    CollisionResult result;
    for (int iteration = 0; iteration < iterations; ++iteration) {
        // Terrain first, props last: a trunk standing near a shore wins the final push.
        bool moved = PushOutOfTerrain(world, position, radius);
        if (moved) ++result.contacts;
        world.QueryColliders(position, radius, scratch_);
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
        for (const Building& b : world.Buildings()) {
            const BuildingSpec& spec = world.BuildingSpecOf(b.kind);
            if (!spec.solid) continue;
            const float reach = radius + spec.radius;
            const Vector2 delta = Sub(position, b.position);
            if (LengthSq(delta) >= reach * reach) continue;
            const Vector2 normal = LengthSq(delta) > 0.0001f ? Normalize(delta) : Vector2{1, 0};
            position = Add(b.position, Scale(normal, reach));
            ++result.contacts;
            moved = true;
        }
        ClampToBounds(world, position, radius);
        if (!moved) break;
    }
    return result;
}

bool CollisionSystem::PushOutOfTerrain(const World& world, Vector2& position, float radius) {
    // Deep water and the edge of the playable forest (Phase 4A): the terrain stores the distance
    // to the nearest blocking ground, so the circle slides along shores like along a trunk.
    const Terrain& terrain = world.GetTerrain();
    if (!terrain.Valid()) return false;
    bool moved = false;
    for (int step = 0; step < 3; ++step) {
        const float free = terrain.Free(position);
        if (free >= radius) break;
        const Vector2 away = terrain.FreeGradient(position);
        if (LengthSq(away) < 1e-6f) break;
        position = Add(position, Scale(away, radius - free + 0.25f));
        moved = true;
    }
    return moved;
}

bool CollisionSystem::Overlaps(const World& world, Vector2 position, float radius, float tolerance) {
    for (const Building& b : world.Buildings()) {
        const BuildingSpec& spec = world.BuildingSpecOf(b.kind);
        if (spec.solid && Distance(position, b.position) < radius + spec.radius - tolerance) return true;
    }
    if (world.GetTerrain().Valid() && world.GetTerrain().Free(position) < radius - tolerance) return true;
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
