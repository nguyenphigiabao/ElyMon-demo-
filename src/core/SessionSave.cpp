// Demo Save System (Phase 4C-3 Save Foundation): GameSession <-> JSON.
// File handling (versioning, checksum, atomic write, backup) lives in core/SaveManager.
// See docs/SAVE_SYSTEM.md for the format and the rules.
#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

#include "core/GameSession.h"
#include "world/World.h"

namespace elymon {

using json = nlohmann::json;

namespace {

// Any problem while reading a save throws this; RestoreSave turns it into an error message.
struct BadSave : std::runtime_error {
    using std::runtime_error::runtime_error;
};

void Require(bool ok, const std::string& what) {
    if (!ok) throw BadSave(what);
}

const json& Field(const json& j, const char* key) {
    const auto it = j.find(key);
    Require(it != j.end(), std::string("missing '") + key + "'");
    return *it;
}

int Int(const json& j, const char* key) {
    const json& v = Field(j, key);
    Require(v.is_number_integer(), std::string("'") + key + "' is not a whole number");
    return v.get<int>();
}

float Num(const json& j, const char* key) {
    const json& v = Field(j, key);
    Require(v.is_number(), std::string("'") + key + "' is not a number");
    const double d = v.get<double>();
    Require(std::isfinite(d), std::string("'") + key + "' is not finite");
    return static_cast<float>(d);
}

bool Bool(const json& j, const char* key) {
    const json& v = Field(j, key);
    Require(v.is_boolean(), std::string("'") + key + "' is not true/false");
    return v.get<bool>();
}

std::string Str(const json& j, const char* key) {
    const json& v = Field(j, key);
    Require(v.is_string(), std::string("'") + key + "' is not text");
    return v.get<std::string>();
}

// [slot, "item", count] entries; only non-empty stacks are written.
json SlotsToJson(const ItemStack* slots, int count) {
    json out = json::array();
    for (int i = 0; i < count; ++i) {
        if (slots[i].Empty()) continue;
        out.push_back(json::array({i, GetItemInfo(slots[i].id).key, slots[i].count}));
    }
    return out;
}

ItemStack ReadStack(const json& key, const json& count) {
    Require(key.is_string() && count.is_number_integer(), "item entry has the wrong shape");
    const ItemId id = ItemFromKey(key.get<std::string>());
    Require(id != ItemId::None, "unknown item '" + key.get<std::string>() + "'");
    const int n = count.get<int>();
    Require(n >= 1 && n <= GetItemInfo(id).stack, "item stack out of range: " + key.get<std::string>());
    return {id, n};
}

void SlotsFromJson(const json& j, ItemStack* slots, int count, const char* what) {
    Require(j.is_array(), std::string(what) + " is not a list");
    std::set<int> used;
    for (const json& e : j) {
        Require(e.is_array() && e.size() == 3 && e[0].is_number_integer(), std::string(what) + " entry has the wrong shape");
        const int slot = e[0].get<int>();
        Require(slot >= 0 && slot < count, std::string(what) + " slot out of range");
        Require(used.insert(slot).second, std::string(what) + " slot used twice");  // never two stacks in one slot
        slots[slot] = ReadStack(e[1], e[2]);
    }
}

const char* PhaseName(GameSession::ShiftPhase phase) {
    switch (phase) {
        case GameSession::ShiftPhase::Calm: return "calm";
        case GameSession::ShiftPhase::Warning: return "warning";
        case GameSession::ShiftPhase::Shifting: return "shifting";
    }
    return "calm";
}

bool InBounds(const World& world, Vector2 p) {
    const Rectangle b = world.Bounds();
    return std::isfinite(p.x) && std::isfinite(p.y) && p.x >= b.x && p.y >= b.y && p.x <= b.x + b.width && p.y <= b.y + b.height;
}

}  // namespace

std::uint32_t GameSession::SavedWorldSeed(const json& data) {
    const auto w = data.find("world");
    if (w == data.end() || !w->is_object()) return 0;
    const auto s = w->find("seed");
    return (s != w->end() && s->is_number_unsigned()) ? s->get<std::uint32_t>() : 0u;
}

json GameSession::CaptureSave(const World& world) const {
    json d;
    d["game"] = "ELYMON";

    // World: seed, rotation and exploration. A save made mid-shift stores the target layout (the
    // index is already advanced) and resumes calm on it.
    json& w = d["world"];
    w["seed"] = world.Config().seed;
    w["rotationIndex"] = rotationIndex_;
    w["phase"] = PhaseName(shiftPhase_);
    w["secondsToShift"] = shiftTimer_;
    w["discovered"] = discovered_;
    // Fog of the World Map as run lengths of 0/1 cells, starting with unexplored.
    json runs = json::array();
    std::uint8_t current = 0;
    int run = 0;
    for (std::uint8_t v : explored_) {
        const std::uint8_t bit = v != 0 ? 1 : 0;
        if (bit != current) {
            runs.push_back(run);
            run = 0;
            current = bit;
        }
        ++run;
    }
    runs.push_back(run);
    w["explored"] = {{"cols", exploreCols_}, {"rows", exploreRows_}, {"runs", std::move(runs)}};

    json& p = d["player"];
    p["name"] = player_.Name();
    p["level"] = player_.Level();
    p["experience"] = player_.Experience();
    p["hp"] = player_.Hp();
    p["x"] = player_.Position().x;
    p["y"] = player_.Position().y;
    p["gold"] = player_.Items().gold;
    p["selectedSlot"] = selectedSlot_;
    p["deaths"] = deaths_;
    p["dead"] = dead_;
    // Hotbar (0-8) and backpack (9-32) are one container; tools there are the equipment.
    d["inventory"] = SlotsToJson(&player_.Items().Slot(0), Inventory::kSlots);

    if (pet_.Valid()) {
        json& q = d["pet"];
        q["id"] = pet_.Data()->id;
        q["level"] = pet_.Level();
        q["experience"] = pet_.Experience();
        q["hp"] = pet_.Hp();
        q["ranks"] = json::array();
        for (int i = 0; i < kSkillSlotCount; ++i) q["ranks"].push_back(pet_.SkillRank(static_cast<SkillSlot>(i)));
        q["knockedOutFor"] = pet_.IsKnockedOut() ? std::max(0.05f, pet_.respawnTimer) : 0.0f;
    } else {
        d["pet"] = nullptr;
    }

    json buildings = json::array();
    for (const Building& b : world.Buildings()) {
        json e{{"id", b.id}, {"kind", world.BuildingSpecOf(b.kind).id}, {"x", b.position.x}, {"y", b.position.y}, {"hp", b.hp}};
        if (b.kind == BuildingKind::Windmill) e["millSeconds"] = b.millSeconds;  // production progress (game time only)
        if (b.kind == BuildingKind::Chest) e["contents"] = SlotsToJson(b.contents.data(), kMaxChestSlots);
        buildings.push_back(std::move(e));
    }
    d["buildings"] = std::move(buildings);

    // Loot bags on the ground hold real items (a full inventory, a broken chest): they are kept.
    json bags = json::array();
    for (const LootBag& bag : bags_) {
        json items = json::array();
        for (const ItemStack& s : bag.items) {
            if (!s.Empty()) items.push_back(json::array({GetItemInfo(s.id).key, s.count}));
        }
        if (items.empty()) continue;
        bags.push_back({{"x", bag.position.x}, {"y", bag.position.y}, {"life", bag.life}, {"items", std::move(items)}});
    }
    d["bags"] = std::move(bags);

    if (dead_) {
        // Saved after the penalty: the player already has Level 1 and the starter items.
        json& r = d["death"];
        r["level"] = death_.level;
        r["experience"] = death_.experience;
        r["killer"] = death_.killer;
        r["petName"] = death_.petName;
        r["petLevel"] = death_.petLevel;
        r["petKnockedOut"] = death_.petKnockedOut;
        r["discoveredBiomes"] = death_.discoveredBiomes;
        r["tools"] = death_.tools;
        r["gold"] = death_.items.gold;
        r["items"] = SlotsToJson(&death_.items.Slot(0), Inventory::kSlots);
    }
    return d;
}

bool GameSession::RestoreSave(const json& data, World& world, std::string* error) {
    // 1) Read and check everything into local values. Nothing in the session changes until the
    //    whole save has passed, so a damaged save never leaves a half-loaded run.
    std::string name;
    int level = 1, experience = 0, gold = 0, selected = 3, deaths = 0;
    float hp = 1.0f;
    Vector2 position{0.0f, 0.0f};
    bool dead = false;
    Inventory items;
    std::string petId;
    int petLevel = 1, petExp = 0;
    float petHp = 1.0f, petKo = 0.0f;
    std::array<int, kSkillSlotCount> ranks{};
    std::vector<Building> buildings;
    std::vector<LootBag> bags;
    int rotation = 0;
    float toShift = config_.world.rotation.intervalSeconds;
    std::string phase;
    std::uint32_t discovered = 1u;
    std::vector<std::uint8_t> explored;
    DeathReport report;
    try {
        Require(data.is_object(), "the save has no data");
        const json& w = Field(data, "world");
        Require(SavedWorldSeed(data) == world.Config().seed, "the save belongs to another world seed");
        rotation = Int(w, "rotationIndex");
        Require(rotation >= 0 && rotation < 1000000, "rotation index out of range");
        phase = Str(w, "phase");
        Require(phase == "calm" || phase == "warning" || phase == "shifting", "unknown rotation phase");
        toShift = Num(w, "secondsToShift");
        const json& disc = Field(w, "discovered");
        Require(disc.is_number_unsigned(), "'discovered' is not a mask");
        discovered = disc.get<std::uint32_t>() & ((1u << static_cast<int>(Biome::Count)) - 1u);
        if (const auto ex = w.find("explored"); ex != w.end()) {
            const int cols = Int(*ex, "cols"), rows = Int(*ex, "rows");
            const json& runs = Field(*ex, "runs");
            Require(runs.is_array(), "exploration runs are not a list");
            // A different map size (balance.json changed) just starts the fog over.
            if (cols == exploreCols_ && rows == exploreRows_ && cols > 0 && rows > 0) {
                const std::size_t total = static_cast<std::size_t>(cols) * static_cast<std::size_t>(rows);
                std::uint8_t bit = 0;
                for (const json& r : runs) {
                    Require(r.is_number_integer() && r.get<long long>() >= 0, "bad exploration run");
                    const std::size_t n = static_cast<std::size_t>(r.get<long long>());
                    Require(explored.size() + n <= total, "exploration runs too long");
                    explored.insert(explored.end(), n, bit);
                    bit ^= 1u;
                }
                Require(explored.size() == total, "exploration runs too short");
            }
        }

        const json& p = Field(data, "player");
        name = Str(p, "name");
        Require(!name.empty() && name.size() <= 64, "bad player name");
        level = Int(p, "level");
        Require(level >= 1 && level <= config_.progression.maxLevel, "player level out of range");
        experience = Int(p, "experience");
        Require(experience >= 0, "negative EXP");
        hp = Num(p, "hp");
        position = {Num(p, "x"), Num(p, "y")};
        gold = Int(p, "gold");
        Require(gold >= 0, "negative Gold");
        selected = Int(p, "selectedSlot");
        Require(selected >= 0 && selected < kHotbarSlotCount, "selected slot out of range");
        deaths = std::max(0, Int(p, "deaths"));
        dead = Bool(p, "dead");
        SlotsFromJson(Field(data, "inventory"), &items.Slot(0), Inventory::kSlots, "inventory");
        items.gold = gold;

        const json& q = Field(data, "pet");
        if (!q.is_null()) {
            petId = Str(q, "id");
            Require(petDb_ != nullptr && petDb_->Pet(petId) != nullptr, "unknown pet '" + petId + "'");
            petLevel = Int(q, "level");
            Require(petLevel >= 1 && petLevel <= config_.pets.maxLevel, "pet level out of range");
            petExp = Int(q, "experience");
            petHp = Num(q, "hp");
            petKo = std::max(0.0f, Num(q, "knockedOutFor"));
            const json& r = Field(q, "ranks");
            Require(r.is_array() && r.size() == static_cast<std::size_t>(kSkillSlotCount), "pet ranks have the wrong shape");
            for (int i = 0; i < kSkillSlotCount; ++i) {
                Require(r[static_cast<std::size_t>(i)].is_number_integer(), "pet rank is not a number");
                ranks[static_cast<std::size_t>(i)] = std::clamp(r[static_cast<std::size_t>(i)].get<int>(), 0, 10);
            }
        }

        const json& bs = Field(data, "buildings");
        Require(bs.is_array(), "buildings are not a list");
        std::set<int> ids;
        std::array<int, kBuildingKindCount> perKind{};
        for (const json& e : bs) {
            Building b;
            b.id = Int(e, "id");
            Require(b.id > 0 && ids.insert(b.id).second, "building id repeated");  // never two copies of one building
            const std::string kind = Str(e, "kind");
            int k = -1;
            for (int i = 0; i < kBuildingKindCount; ++i) {
                if (world.BuildingSpecOf(static_cast<BuildingKind>(i)).id == kind) k = i;
            }
            Require(k >= 0, "unknown building '" + kind + "'");
            b.kind = static_cast<BuildingKind>(k);
            const BuildingSpec& spec = world.BuildingSpecOf(b.kind);
            Require(++perKind[static_cast<std::size_t>(k)] <= spec.limit, "more " + spec.name + "s than the limit");
            b.position = {Num(e, "x"), Num(e, "y")};
            Require(InBounds(world, b.position), "building outside the world");
            b.hp = Num(e, "hp");
            Require(b.hp > 0.0f, "destroyed building in the save");
            b.hp = std::min(b.hp, static_cast<float>(spec.hp));
            if (b.kind == BuildingKind::Windmill) {
                // Only game time counts: the saved progress resumes as it was (no income while closed).
                b.millSeconds = std::clamp(Num(e, "millSeconds"), 0.0f, std::max(0.0f, spec.productionInterval - 0.001f));
            }
            if (b.kind == BuildingKind::Chest) {
                SlotsFromJson(Field(e, "contents"), b.contents.data(), std::min(kMaxChestSlots, spec.storageSlots), "chest");
            } else {
                Require(e.find("contents") == e.end(), "a " + spec.name + " cannot hold items");
            }
            buildings.push_back(b);
        }

        const json& gs = Field(data, "bags");
        Require(gs.is_array(), "loot bags are not a list");
        for (const json& e : gs) {
            LootBag bag;
            bag.position = {Num(e, "x"), Num(e, "y")};
            Require(InBounds(world, bag.position), "loot bag outside the world");
            bag.life = std::clamp(Num(e, "life"), 1.0f, std::max(1.0f, config_.items.bagLifetime));
            const json& list = Field(e, "items");
            Require(list.is_array() && !list.empty(), "empty loot bag");
            for (const json& s : list) {
                Require(s.is_array() && s.size() == 2, "loot bag entry has the wrong shape");
                bag.items.push_back(ReadStack(s[0], s[1]));
            }
            bags.push_back(std::move(bag));
        }

        if (dead) {
            const json& r = Field(data, "death");
            report.level = Int(r, "level");
            report.experience = Int(r, "experience");
            report.killer = Str(r, "killer");
            report.petName = Str(r, "petName");
            report.petLevel = Int(r, "petLevel");
            report.petKnockedOut = Bool(r, "petKnockedOut");
            report.discoveredBiomes = Int(r, "discoveredBiomes");
            const json& tools = Field(r, "tools");
            Require(tools.is_array(), "lost tools are not a list");
            for (const json& t : tools) {
                Require(t.is_string(), "lost tool is not text");
                report.tools.push_back(t.get<std::string>());
            }
            // The report only describes what was lost: it never gives anything back.
            SlotsFromJson(Field(r, "items"), &report.items.Slot(0), Inventory::kSlots, "lost items");
            report.items.gold = std::max(0, Int(r, "gold"));
        }
    } catch (const BadSave& e) {
        if (error != nullptr) *error = e.what();
        return false;
    } catch (const json::exception& e) {
        if (error != nullptr) *error = e.what();
        return false;
    }

    // 2) Apply. A clean run first (units, wildlife, effects, timers), then the saved state on top.
    StartNewRun(world, petId, name);
    player_.Items() = items;
    selectedSlot_ = selected;
    RefreshHeld();  // tools in the inventory are the equipment
    player_.RestoreProgress(level, experience, hp, dead);
    if (!InBounds(world, position)) position = world.SpawnPoint();
    collision_.ResolveCircle(world, position, player_.Radius(), 8);
    player_.SetPosition(position);

    world.Buildings() = std::move(buildings);
    nextBuildingId_ = 1;
    for (const Building& b : world.Buildings()) nextBuildingId_ = std::max(nextBuildingId_, b.id + 1);
    bags_ = std::move(bags);

    // Biome layout: rebuilt for the saved index with the buildings already in place, so no prop
    // grows on top of them. The timer resumes exactly (it never ran while the game was closed).
    if (rotation != 0 || !world.Buildings().empty()) DevJumpRotation(world, rotation);
    rotationIndex_ = rotation;
    const BiomeRotationConfig& rc = config_.world.rotation;
    shiftTimer_ = phase == "shifting" ? rc.intervalSeconds : std::clamp(toShift, 0.0f, rc.intervalSeconds);
    shiftPhase_ = ShiftPhase::Calm;  // a warning starts again on the next update (layout prepared anew)
    shiftProgress_ = 0.0f;

    if (!explored.empty()) explored_ = std::move(explored);
    discovered_ = discovered | (1u << static_cast<int>(Biome::VerdantForest));
    lastExploreCell_ = -1;
    ++exploreRevision_;
    UpdateExploration(world);

    if (pet_.Valid()) {
        pet_.SetLevel(petLevel);
        const int dropped = pet_.RestoreProgress(petExp, ranks, petHp, petKo);
        (void)dropped;  // ranks above what the level allows are not given back as points either
        petController_.PlaceNear(pet_, player_, world);
    }

    deaths_ = deaths;
    dead_ = dead;
    death_ = dead ? report : DeathReport{};
    notifications_.Clear();
    return true;
}

}  // namespace elymon
