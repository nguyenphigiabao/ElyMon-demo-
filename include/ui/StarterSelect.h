#pragma once

#include <array>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/AssetManager.h"
#include "ui/UI.h"

namespace elymon {

class InputManager;
class PetDatabase;
struct PetData;

// New Game -> choose one of the six starter pets and enter the explorer's name (Phase 3).
class StarterSelect {
public:
    enum class Action { None, Confirm, Back };

    void Init(const AssetManager& assets, const PetDatabase& pets);
    void Reset();
    Action Draw(ui::Context& ctx, const InputManager& input);

    std::string SelectedPetId() const;
    std::string PlayerName() const;  // trimmed, "Explorer" when left empty
    bool NameFocused() const { return nameFocused_; }

    static constexpr std::size_t kMaxNameLength = 16;

private:
    void DrawCard(ui::Context& ctx, int index, Rectangle r);
    void DrawDetails(ui::Context& ctx, Rectangle r);
    void DrawNameBox(ui::Context& ctx, Rectangle r);
    void DrawPet(const PetData& pet, Vector2 center, float radius, float time, float facingDeg, float run);
    void HandleTyping();
    SpriteHandle Lookup(const std::string& id);

    const AssetManager* assets_ = nullptr;
    const PetDatabase* db_ = nullptr;
    std::vector<const PetData*> starters_;
    std::unordered_map<std::string, SpriteHandle> cache_;
    int selected_ = 0;
    std::array<float, 6> cardAnim_{};
    std::array<ui::ButtonAnim, 2> buttons_{};
    std::string name_;
    bool nameFocused_ = false;
    float appear_ = 0.0f;
    float caret_ = 0.0f;
};

}  // namespace elymon
