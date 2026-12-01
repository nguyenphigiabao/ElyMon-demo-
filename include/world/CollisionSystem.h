#pragma once

#include <vector>

#include "raylib.h"

namespace elymon {

class World;

struct CollisionResult {
    int tested = 0;    // collider pairs checked
    int contacts = 0;  // pushes applied
};

// Circle-vs-circle collision against the static world colliders, plus the
// world boundary. Entities slide along obstacles instead of stopping dead.
class CollisionSystem {
public:
    CollisionResult ResolveCircle(const World& world, Vector2& position, float radius, int iterations = 4);
    bool Overlaps(const World& world, Vector2 position, float radius, float tolerance = 0.0f);
    static void ClampToBounds(const World& world, Vector2& position, float radius);
    // Deep water / forest edge (Phase 4A). Returns true if the circle was moved.
    static bool PushOutOfTerrain(const World& world, Vector2& position, float radius);

private:
    std::vector<int> scratch_;
};

}  // namespace elymon
