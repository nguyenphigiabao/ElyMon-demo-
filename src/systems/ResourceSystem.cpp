#include "systems/ResourceSystem.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "core/MathUtils.h"
#include "systems/EquipmentSystem.h"

namespace elymon {

using namespace elymon::math;

namespace {
PropKind ConfigKindOf(const WorldProp& prop) {
    if (prop.kind != PropKind::Scenery) return prop.kind;
    switch (Scenery(prop.style).resource) {
        case SceneryResource::Rock: return PropKind::Rock;
        case SceneryResource::Log: return PropKind::Log;
        default: return PropKind::Tree;
    }
}
}  // namespace

ResourceNode ResourceSystem::MakeNode(const World& world, int propId) const {
    const WorldProp& prop = world.Props()[static_cast<std::size_t>(propId)];
    ResourceNode node;
    node.propId = propId;
    node.kind = prop.kind;
    node.configKind = ConfigKindOf(prop);
    node.type = node.configKind == PropKind::Rock ? ResourceType::Stone : ResourceType::Wood;
    node.shakeAngle = prop.phase;
    node.maxDurability = ConfigFor(node.configKind).maxDurability;
    node.durability = node.maxDurability;
    return node;
}

void ResourceSystem::Rebuild(World& world, const std::vector<int>& remap) {
    std::vector<ResourceNode> kept;
    std::vector<int> map(world.Props().size(), -1);
    for (const ResourceNode& node : nodes_) {
        const int id = remap.empty() ? node.propId : (node.propId < static_cast<int>(remap.size()) ? remap[static_cast<std::size_t>(node.propId)] : -1);
        if (id < 0 || id >= static_cast<int>(map.size())) continue;
        ResourceNode moved = node;
        moved.propId = id;
        map[static_cast<std::size_t>(id)] = static_cast<int>(kept.size());
        kept.push_back(moved);
    }
    for (std::size_t i = 0; i < world.Props().size(); ++i) {
        if (map[i] >= 0 || !IsResourceProp(world.Props()[i])) continue;
        map[i] = static_cast<int>(kept.size());
        kept.push_back(MakeNode(world, static_cast<int>(i)));  // fresh; its prop decides when it is solid
    }
    nodes_ = std::move(kept);
    propToNode_ = std::move(map);
}

bool ResourceSystem::Busy(int propId) const {
    const ResourceNode* node = NodeForProp(propId);
    return node != nullptr && !node->depleted && (node->durability < node->maxDurability || node->shake > 0.0f);
}

const ResourceNodeConfig& ResourceSystem::ConfigFor(PropKind kind) const {
    if (kind == PropKind::Rock) return config_.rock;
    if (kind == PropKind::Log) return config_.log;
    return config_.tree;
}

void ResourceSystem::Init(World& world, const ResourcesConfig& config) {
    config_ = config;
    nodes_.clear();
    propToNode_.assign(world.Props().size(), -1);
    for (std::size_t i = 0; i < world.Props().size(); ++i) {
        if (!IsResourceProp(world.Props()[i])) continue;
        propToNode_[i] = static_cast<int>(nodes_.size());
        nodes_.push_back(MakeNode(world, static_cast<int>(i)));
    }
    Reset(world);
}

void ResourceSystem::Reset(World& world) {
    for (ResourceNode& node : nodes_) {
        node.maxDurability = ConfigFor(node.configKind).maxDurability;
        node.durability = node.maxDurability;
        node.respawnTimer = 0.0f;
        node.shake = 0.0f;
        node.regrow = 1.0f;
        node.depleted = false;
        world.SetPropActive(node.propId, true);
    }
}

void ResourceSystem::Update(float dt, World& world, Vector2 playerPosition, float playerRadius) {
    for (ResourceNode& node : nodes_) {
        node.shake = std::max(0.0f, node.shake - dt * 4.0f);
        node.regrow = std::min(1.0f, node.regrow + dt * 2.5f);
        if (!node.depleted) continue;

        node.respawnTimer -= dt;
        if (node.respawnTimer > 0.0f) continue;

        // Never respawn on top of the player: wait until the spot is clear.
        const WorldProp& prop = world.Props()[static_cast<std::size_t>(node.propId)];
        const float clearance = prop.colliderRadius + playerRadius + config_.respawnClearance;
        if (DistanceSq(prop.position, playerPosition) < clearance * clearance) {
            node.respawnTimer = 0.5f;
            continue;
        }
        node.depleted = false;
        node.durability = node.maxDurability;
        node.regrow = 0.0f;
        world.SetPropActive(node.propId, true);
    }
}

int ResourceSystem::FindTarget(const World& world, Vector2 hitCenter, float hitRadius) const {
    world.QueryColliders(hitCenter, hitRadius, scratch_);
    int best = -1;
    float bestGap = std::numeric_limits<float>::max();
    for (int propId : scratch_) {
        if (propId < 0 || propId >= static_cast<int>(propToNode_.size())) continue;
        const int nodeIndex = propToNode_[static_cast<std::size_t>(propId)];
        if (nodeIndex < 0 || nodes_[static_cast<std::size_t>(nodeIndex)].depleted) continue;
        const WorldProp& prop = world.Props()[static_cast<std::size_t>(propId)];
        if (!prop.active) continue;  // a prop still growing in (biome shift) or fading out
        const float gap = Distance(prop.position, hitCenter) - prop.colliderRadius;
        if (gap < hitRadius && gap < bestGap) {
            bestGap = gap;
            best = nodeIndex;
        }
    }
    return best;
}

GatherResult ResourceSystem::Gather(World& world, int nodeIndex, const ToolStats& tool, Vector2 hitCenter) {
    GatherResult result;
    if (nodeIndex < 0 || nodeIndex >= static_cast<int>(nodes_.size())) return result;
    ResourceNode& node = nodes_[static_cast<std::size_t>(nodeIndex)];
    if (node.depleted) return result;

    const WorldProp& prop = world.Props()[static_cast<std::size_t>(node.propId)];
    const ResourceNodeConfig& cfg = ConfigFor(node.configKind);
    result.hitNode = true;
    result.nodeIndex = nodeIndex;
    result.kind = node.kind;
    result.type = node.type;
    result.nodePosition = prop.position;
    result.contactPoint = Add(prop.position, Scale(Normalize(Sub(hitCenter, prop.position)), prop.colliderRadius));

    const int amount = static_cast<int>(std::lround(tool.Gathering(node.type) * cfg.rewardMultiplier));
    if (amount <= 0) {
        result.needsBetterTool = true;
        node.shake = 0.4f;
        return result;
    }

    node.shake = 1.0f;
    node.shakeAngle = std::atan2(prop.position.y - hitCenter.y, prop.position.x - hitCenter.x);
    node.durability -= 1;
    result.amount = amount;
    result.experience = static_cast<int>(std::lround(static_cast<float>(amount) * cfg.expPerUnit));

    if (node.durability <= 0) {
        node.durability = 0;
        node.depleted = true;
        node.respawnTimer = cfg.respawnSeconds;
        world.SetPropActive(node.propId, false);
        result.depleted = true;
        result.gold = cfg.goldOnDeplete;
    }
    return result;
}

const ResourceNode* ResourceSystem::NodeForProp(int propId) const {
    if (propId < 0 || propId >= static_cast<int>(propToNode_.size())) return nullptr;
    const int index = propToNode_[static_cast<std::size_t>(propId)];
    return index < 0 ? nullptr : &nodes_[static_cast<std::size_t>(index)];
}

int ResourceSystem::DepletedCount() const {
    int count = 0;
    for (const ResourceNode& node : nodes_) count += node.depleted ? 1 : 0;
    return count;
}

}  // namespace elymon
