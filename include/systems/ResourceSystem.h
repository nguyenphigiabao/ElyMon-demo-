#pragma once

#include <vector>

#include "core/Config.h"
#include "core/GameTypes.h"
#include "raylib.h"
#include "world/World.h"

namespace elymon {

struct ToolStats;

// A gatherable node (GAME_DESIGN.md section 18). Its position, sprite and collision
// radius come from the world prop it is attached to.
struct ResourceNode {
    int propId = -1;
    PropKind kind = PropKind::Tree;
    PropKind configKind = PropKind::Tree;  // which node numbers it uses (biome trees / rocks reuse tree / log / rock)
    ResourceType type = ResourceType::Wood;
    int durability = 1;
    int maxDurability = 1;
    float respawnTimer = 0.0f;  // > 0 while the node is used up
    float shake = 0.0f;         // visual hit feedback, 1 -> 0
    float shakeAngle = 0.0f;
    float regrow = 1.0f;        // 0 -> 1 pop-in after respawning
    bool depleted = false;
};

struct GatherResult {
    bool hitNode = false;
    bool needsBetterTool = false;  // e.g. punching a rock
    int nodeIndex = -1;
    PropKind kind = PropKind::Tree;
    ResourceType type = ResourceType::Wood;
    Vector2 nodePosition{0.0f, 0.0f};
    Vector2 contactPoint{0.0f, 0.0f};
    int amount = 0;
    int experience = 0;
    int gold = 0;
    bool depleted = false;
};

class ResourceSystem {
public:
    // Creates a node for every tree, log and rock of the world.
    void Init(World& world, const ResourcesConfig& config);
    void Reset(World& world);  // new run: every node full and active
    // Phase 4A rotation: props were added or removed. `remap` = old prop id -> new id (-1 removed,
    // empty = ids unchanged). Surviving nodes keep their state; new resource props get fresh nodes.
    void Rebuild(World& world, const std::vector<int>& remap);
    // A node being harvested right now (partly used up or just hit): it lingers through a biome shift.
    bool Busy(int propId) const;

    void Update(float dt, World& world, Vector2 playerPosition, float playerRadius);

    // Closest active node touching the hit circle, or -1.
    int FindTarget(const World& world, Vector2 hitCenter, float hitRadius) const;
    GatherResult Gather(World& world, int nodeIndex, const ToolStats& tool, Vector2 hitCenter);

    const ResourceNode* NodeForProp(int propId) const;
    const std::vector<ResourceNode>& Nodes() const { return nodes_; }
    int DepletedCount() const;

private:
    const ResourceNodeConfig& ConfigFor(PropKind kind) const;
    ResourceNode MakeNode(const World& world, int propId) const;

    ResourcesConfig config_;
    std::vector<ResourceNode> nodes_;
    std::vector<int> propToNode_;
    mutable std::vector<int> scratch_;
};

}  // namespace elymon
