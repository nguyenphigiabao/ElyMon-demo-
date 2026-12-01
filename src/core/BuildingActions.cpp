#include "core/GameSession.h"

#include <algorithm>
#include <cmath>
#include "core/MathUtils.h"
#include "world/World.h"

namespace elymon {
using namespace math;

const char* GameSession::PlacementIssue(const World& world, BuildingKind kind, Vector2 p) const {
    if (kind == BuildingKind::Count) return "Unknown building";
    const BuildingSpec& s = world.BuildingSpecOf(kind);
    const auto& inv = player_.Items();
    if (dead_) return "Respawn first";
    if (!inv.Has(ItemId::Wood, s.wood) || !inv.Has(ItemId::Stone, s.stone) || inv.gold < s.gold) return "More materials needed";
    if (std::count_if(world.Buildings().begin(), world.Buildings().end(),
                      [kind](const Building& b) { return b.kind == kind; }) >= s.limit) return "Building limit reached";
    if (Distance(p, player_.Position()) > world.BuildingRules().placement.maxRange) return "Move closer";
    if (Distance(p, world.SpawnPoint()) < s.radius + player_.Radius() + world.BuildingRules().placement.spawnClearPadding) return "Keep the respawn point clear";
    if (world.GetTerrain().Water(p) > -s.radius || world.GetTerrain().Free(p) < s.radius) return "Requires dry land";
    if (world.HasTrainingGround() && Distance(p, world.TrainingCenter()) < s.radius + world.Config().training.radius)
        return "Training Ground";
    for (int i = 1; i < kRegionCount; ++i)
        if (Distance(p, world.GetTerrain().RegionLandmark(i)) < s.radius + world.BuildingRules().placement.landmarkClearance) return "Reserved landmark";
    if (Distance(p, player_.Position()) < s.radius + player_.Radius() ||
        (HasPet() && Distance(p, pet_.position) < s.radius + pet_.Radius())) return "Space occupied";
    for (const auto& b : world.Buildings())
        if (Distance(p, b.position) < s.radius + world.BuildingSpecOf(b.kind).radius) return "Space occupied";
    std::vector<int> near;
    world.QueryColliders(p, s.radius, near);
    for (int i : near) {
        const auto& prop = world.Props()[i];
        if (Distance(p, prop.position) < s.radius + prop.colliderRadius) return "Space occupied";
    }
    for (const auto& u : units_.Units())
        if (u.alive && Distance(p, u.position) < s.radius + u.radius) return "Space occupied";
    return nullptr;
}

bool GameSession::PlaceBuilding(World& world, BuildingKind kind, Vector2 position) {
    if (const char* reason = PlacementIssue(world, kind, position)) {
        Deny(reason);
        return false;
    }
    const auto& s = world.BuildingSpecOf(kind);
    world.Buildings().push_back({nextBuildingId_++, kind, position, static_cast<float>(s.hp)});
    auto& inv = player_.Items();
    inv.Remove(ItemId::Wood, s.wood);
    inv.Remove(ItemId::Stone, s.stone);
    inv.gold -= s.gold;
    RefreshHeld();
    Play(SoundId::Craft);
    return true;
}

void GameSession::DropBuilding(World& world, int id, bool refund) {
    auto& buildings = world.Buildings();
    auto it = std::find_if(buildings.begin(), buildings.end(), [id](const Building& b) { return b.id == id; });
    if (it == buildings.end()) return;
    const auto& s = world.BuildingSpecOf(it->kind);
    LootBag bag;
    bag.position = it->position;
    bag.life = config_.items.bagLifetime;
    for (const auto& stack : it->contents) if (!stack.Empty()) bag.items.push_back(stack);
    if (!bag.items.empty()) bags_.push_back(std::move(bag));
    if (refund) {
        GiveItem(ItemId::Wood, static_cast<int>(s.wood * world.BuildingRules().placement.refundRatio), it->position);
        GiveItem(ItemId::Stone, static_cast<int>(s.stone * world.BuildingRules().placement.refundRatio), it->position);
        player_.Items().gold += static_cast<int>(s.gold * world.BuildingRules().placement.refundRatio);
    }
    buildings.erase(it);
}

bool GameSession::RemoveBuilding(World& world, int id) {
    const Building* b = world.FindBuilding(id);
    if (dead_ || !b || Distance(player_.Position(), b->position) > world.BuildingRules().placement.maxRange) return false;
    DropBuilding(world, id, true);
    return true;
}

int GameSession::NearbyChest(const World& world) const {
    float nearest = world.BuildingRules().placement.chestInteractRange;
    int id = -1;
    for (const auto& b : world.Buildings()) {
        const float d = Distance(player_.Position(), b.position);
        if (b.kind == BuildingKind::Chest && d < nearest) {
            nearest = d;
            id = b.id;
        }
    }
    return id;
}

void GameSession::TransferChest(World& world, int id, bool deposit, int slot) {
    if (dead_ || slot < 0 || NearbyChest(world) != id) return;
    for (auto& b : world.Buildings()) {
        if (b.id != id || b.kind != BuildingKind::Chest) continue;
        auto& inv = player_.Items();
        if (deposit && slot < Inventory::kSlots) {
            items::QuickTransferTo(&inv.Slot(0), Inventory::kSlots, slot, b.contents.data(), 0, world.BuildingSpecOf(b.kind).storageSlots);
        } else if (!deposit && slot < world.BuildingSpecOf(b.kind).storageSlots) {
            auto& source = b.contents[slot];
            if (source.Empty()) return;
            source.count = inv.Add(source.id, source.count);
            if (!source.count) source = {};
        }
        RefreshHeld();
        return;
    }
}

void GameSession::UpdateBuildings(float dt, World& world) {
    if (dt <= 0 || world.Buildings().empty()) return;
    for (auto& b : world.Buildings()) {
        const auto& spec = world.BuildingSpecOf(b.kind);
        if (b.kind == BuildingKind::Windmill && b.hp > 0) {
            b.millSeconds += dt;
            if (b.millSeconds >= spec.productionInterval) {
                const int cycles = static_cast<int>(b.millSeconds / spec.productionInterval);
                player_.Items().gold += spec.goldPerCycle * cycles;
                b.millSeconds -= spec.productionInterval * cycles;
                effects_.Text(b.position, "+" + std::to_string(spec.goldPerCycle * cycles) + " Gold", GOLD);
            }
        }
        if (b.kind != BuildingKind::Spike || b.hp <= 0) continue;
        for (Unit& u : units_.MutableUnits()) {
            if (u.kind != UnitKind::Wild || !u.alive || u.dormant || u.wildState == WildState::Leaving) continue;
            const float r = spec.radius + u.radius + spec.triggerPadding;
            if (DistanceSq(b.position, u.position) > r * r) continue;
            if (units_.Clock() < u.nextSpikeHit) continue;
            u.nextSpikeHit = units_.Clock() + spec.hitCooldown;
            units_.Damage(u.id, spec.damage, ORANGE, effects_, false, DamageSource::Player);
            if (u.alive) units_.Knockback(u.id, Normalize(Sub(u.position, b.position)), spec.knockback);
        }
    }
    for (size_t i = world.Buildings().size(); i > 0; --i) {
        const Building& b = world.Buildings()[i - 1];
        if (b.hp <= 0) DropBuilding(world, b.id, false);
    }
}
}  // namespace elymon
