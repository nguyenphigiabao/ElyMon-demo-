#pragma once

#include <vector>

namespace elymon {

enum class GameState { MainMenu, StarterSelect, Playing, Paused, Settings, Crafting, WorldMap, Dead };

const char* GameStateName(GameState state);

// Small state stack: overlays (Paused, Settings) are pushed on top of the
// state they belong to, so "Back" always returns to the right screen.
class GameStateManager {
public:
    GameState Current() const { return stack_.back(); }
    bool Contains(GameState state) const;
    std::size_t Depth() const { return stack_.size(); }

    void Reset(GameState state);  // clear the stack and start at `state`
    void Push(GameState state);
    void Pop();                   // never pops the last state

private:
    std::vector<GameState> stack_{GameState::MainMenu};
};

}  // namespace elymon
