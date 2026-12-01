#include "core/GameWindow.h"

#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include <string>

#include "raylib.h"

#if !defined(RAYLIB_VERSION_MAJOR) || (RAYLIB_VERSION_MAJOR < 5)
#error "ELYMON requires raylib 5.0 or newer."
#endif

namespace elymon {

GameWindow::GameWindow(const WindowConfig& config) {
    unsigned int flags = FLAG_WINDOW_RESIZABLE;
    if (config.vsync) flags |= FLAG_VSYNC_HINT;
    if (config.msaa) flags |= FLAG_MSAA_4X_HINT;
    SetConfigFlags(flags);

    InitWindow(config.width, config.height, config.title.c_str());
    if (!IsWindowReady()) {
        throw std::runtime_error("Failed to create the game window (OpenGL 3.3 is required).");
    }

    SetWindowMinSize(config.minWidth, config.minHeight);
    const int chosen = ResolveMonitor(config.monitor);
    FitToMonitor(config.width, config.height, chosen >= 0 ? chosen : GetCurrentMonitor(), chosen >= 0);
    SetExitKey(KEY_NULL);  // ESC opens the pause menu instead of closing the game
    SetTargetFPS(config.targetFps);

    if (config.startFullscreen) ToggleFullscreen();
}

GameWindow::~GameWindow() {
    if (IsWindowReady()) CloseWindow();
}

int GameWindow::ResolveMonitor(const std::string& choice) {
    // Dev option (--monitor): the owner works with an extended desktop and wants test windows on
    // the laptop screen. "laptop" picks the physically smallest screen (the built-in panel).
    const int count = GetMonitorCount();
    if (choice.empty() || count <= 0) return -1;
    if (choice == "primary") return 0;
    if (choice == "laptop") {
        int best = -1;
        int bestWidth = 0;
        for (int i = 0; i < count; ++i) {
            const int mm = GetMonitorPhysicalWidth(i);
            TraceLog(LOG_INFO, "WINDOW: monitor %d '%s' %dx%d, %d mm wide", i, GetMonitorName(i), GetMonitorWidth(i),
                     GetMonitorHeight(i), mm);
            if (mm > 0 && (best < 0 || mm < bestWidth)) {
                best = i;
                bestWidth = mm;
            }
        }
        return best;
    }
    const int index = std::atoi(choice.c_str());
    return index >= 0 && index < count ? index : -1;
}

void GameWindow::FitToMonitor(int width, int height, int monitor, bool forced) {
    // Default is 1920x1080, but a laptop screen of the same size cannot show the
    // window plus its title bar and taskbar. Shrink to a 16:9 window that fits.
    const int monitorWidth = GetMonitorWidth(monitor);
    const int monitorHeight = GetMonitorHeight(monitor);
    if (monitorWidth <= 0 || monitorHeight <= 0) return;

    const float maxWidth = static_cast<float>(monitorWidth) * 0.92f;
    const float maxHeight = static_cast<float>(monitorHeight) * 0.86f;
    const bool fits = static_cast<float>(width) <= maxWidth && static_cast<float>(height) <= maxHeight;
    if (fits && !forced) return;

    const float scale = fits ? 1.0f : std::min(maxWidth / static_cast<float>(width), maxHeight / static_cast<float>(height));
    const int newWidth = static_cast<int>(static_cast<float>(width) * scale);
    const int newHeight = static_cast<int>(static_cast<float>(height) * scale);
    SetWindowSize(newWidth, newHeight);

    const Vector2 monitorPos = GetMonitorPosition(monitor);
    SetWindowPosition(static_cast<int>(monitorPos.x) + (monitorWidth - newWidth) / 2,
                      static_cast<int>(monitorPos.y) + (monitorHeight - newHeight) / 2);
    TraceLog(LOG_INFO, "WINDOW: Resized to %dx%d to fit a %dx%d monitor", newWidth, newHeight, monitorWidth,
             monitorHeight);
}

void GameWindow::ToggleFullscreen() {
    // Borderless fullscreen keeps alt-tab fast and avoids display mode changes.
    ToggleBorderlessWindowed();
}

bool GameWindow::IsFullscreen() const { return IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE); }

int GameWindow::Width() const { return GetScreenWidth(); }

int GameWindow::Height() const { return GetScreenHeight(); }

float GameWindow::LayoutScale() const {
    const float sx = static_cast<float>(GetScreenWidth()) / 1920.0f;
    const float sy = static_cast<float>(GetScreenHeight()) / 1080.0f;
    return std::max(0.4f, std::min(sx, sy));
}

}  // namespace elymon
