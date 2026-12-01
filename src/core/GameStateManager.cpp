#include "core/GameStateManager.h"

#include <algorithm>

namespace elymon {

const char* GameStateName(GameState state) {
    switch (state) {
        case GameState::MainMenu: return "MainMenu";
        case GameState::StarterSelect: return "StarterSelect";
        case GameState::Playing: return "Playing";
        case GameState::Paused: return "Paused";
        case GameState::Settings: return "Settings";
        case GameState::Crafting: return "Crafting";
        case GameState::WorldMap: return "WorldMap";
        case GameState::Dead: return "Dead";
    }
    return "Unknown";
}

bool GameStateManager::Contains(GameState state) const {
    return std::find(stack_.begin(), stack_.end(), state) != stack_.end();
}

void GameStateManager::Reset(GameState state) {
    stack_.clear();
    stack_.push_back(state);
}

void GameStateManager::Push(GameState state) {
    if (stack_.back() != state) stack_.push_back(state);
}

void GameStateManager::Pop() {
    if (stack_.size() > 1) stack_.pop_back();
}

}  // namespace elymon
