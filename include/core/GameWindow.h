#pragma once

#include "core/Config.h"

namespace elymon {

// RAII owner of the raylib window and OpenGL context. Must outlive every
// object that holds GPU resources (textures, fonts, render textures).
class GameWindow {
public:
    explicit GameWindow(const WindowConfig& config);
    ~GameWindow();

    GameWindow(const GameWindow&) = delete;
    GameWindow& operator=(const GameWindow&) = delete;

    void ToggleFullscreen();
    bool IsFullscreen() const;

    int Width() const;
    int Height() const;

    // Scale of the 1920x1080 reference layout for the current window size.
    float LayoutScale() const;

private:
    void FitToMonitor(int width, int height, int monitor, bool forced);
    static int ResolveMonitor(const std::string& choice);
};

}  // namespace elymon
