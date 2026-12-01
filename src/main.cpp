// ELYMON - Explore. Survive. Evolve.
// Entry point: resolve paths, load balance data, run the game.

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <string>

#include "core/Config.h"
#include "core/Game.h"
#include "core/Paths.h"
#include "raylib.h"

namespace {

// Development launch options (never needed to play the game):
//   --gallery              open the Graphics Preview / Asset Gallery
//   --quickstart <pet id>  skip the menus and start a run with that starter pet
//   --starter-select       open the starter pet selection screen directly
//   --shot <file.png>      save a screenshot after --shot-frame frames, then quit
//   --shot-frame <n>       frame to capture (default 90)
//   --gallery-page <n>     first gallery page
//   --gallery-zoom <x>     gallery zoom
//   --gallery-pan <x> <y>  gallery camera target (world units)
//   --pet-variant <pet>=<v> pet art: classic, a, b or c (e.g. red_fox=b)
//   --gallery-expression <n> force the 3x pet expression: 0 open, 1 blink, 2 happy, 3 focus
//   --hud-demo <1|2>       with --quickstart: pet Lv 12, Q/E/F learned, Q and F cooling down (2: Q < 1 s)
//   --ui-mouse <x> <y>     fixed UI cursor position (hover / tooltip screenshots)
//   --shot-crop <x> <y> <w> <h> [scale]  save only that screen region, enlarged (default 2x)
//   --gallery-pet <n>      Skill Icons page at zoom 2x: which pet (0-5)
//   --vfx-lab [pet]        skill effects preview: pet Lv 40, all ranks, Training Ground, no cooldowns
//   --lab-cast <keys> <frame>  VFX Lab: B/Q/E/F/R on nearest dummy; X/Y petrify/freeze; O = R at obstacle
//   --lab-every <frames>       repeat the --lab-cast keys every N frames (stress test)
//   --lab-speed 0|1|2         simulation speed: 1x / 0.5x / 0.25x
//   --lab-quality 0..3        temporary VFX quality (does not change Settings)
//   --lab-clean               hide range guides
//   --lab-profile             print measured frame times and peak particles/voices on exit
//   --bench-frames <n>        quit after n frames and print the profile (works outside the Lab too)
//   --bench-seconds <s>       quit after s seconds of measuring (after the 120-frame warm-up)
//   --lab-period <s>          repeat the --lab-cast keys every s seconds (same load capped or not)
//   --save-dir <dir>          Demo Save System: use this save folder (dev runs only save with it)
//   --continue                start by loading the save (Main Menu > Continue)
//   --save-at-frame <n>       save the run at frame n;  --autosave-seconds <s> auto-save period
//   --window <w> <h>          start with that window size (UI checks; never below the minimum)
//   --monitor laptop|primary|N  open the window on that screen (extended desktops; laptop = built-in panel)
//   --bench-uncapped          no VSync / FPS cap while benchmarking
//   --bench-walk              the player walks a loop by itself (with --quickstart)
//   --lab-cycle <frames>      VFX Lab: next pet every n frames (long-session test)
//   --bench-out <file>        append the profile summary to that file (+ <file>.mem.csv timeline)
//   --bench-label <text>      scenario name written with the summary
elymon::LaunchOptions ParseArgs(int argc, char** argv) {
    elymon::LaunchOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const bool hasValue = i + 1 < argc;
        if (arg == "--gallery") {
            options.gallery = true;
        } else if (arg == "--starter-select") {
            options.starterSelect = true;
        } else if (arg == "--quickstart" && hasValue) {
            options.quickstartPet = argv[++i];
        } else if (arg == "--shot" && hasValue) {
            options.screenshotPath = argv[++i];
        } else if (arg == "--shot-frame" && hasValue) {
            options.screenshotFrame = std::atoi(argv[++i]);
        } else if (arg == "--gallery-page" && hasValue) {
            options.galleryPage = std::atoi(argv[++i]);
        } else if (arg == "--gallery-pan" && i + 2 < argc) {
            options.galleryPanX = static_cast<float>(std::atof(argv[++i]));
            options.galleryPanY = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--gallery-expression" && hasValue) {
            options.galleryExpression = std::atoi(argv[++i]);
        } else if (arg == "--pet-variant" && hasValue) {
            const std::string spec = argv[++i];
            const std::size_t eq = spec.find('=');
            if (eq != std::string::npos) options.petVariants.emplace_back(spec.substr(0, eq), spec.substr(eq + 1));
        } else if (arg == "--shot-crop" && i + 4 < argc) {
            options.shotCropX = static_cast<float>(std::atof(argv[++i]));
            options.shotCropY = static_cast<float>(std::atof(argv[++i]));
            options.shotCropW = static_cast<float>(std::atof(argv[++i]));
            options.shotCropH = static_cast<float>(std::atof(argv[++i]));
            if (i + 1 < argc && argv[i + 1][0] != '-') options.shotCropScale = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--vfx-lab") {
            options.vfxLab = true;
            if (hasValue && argv[i + 1][0] != '-') options.vfxLabPet = argv[++i];
        } else if (arg == "--lab-demo" && hasValue) {
            options.labDemoFrame = std::atoi(argv[++i]);
        } else if (arg == "--lab-cast" && i + 2 < argc) {
            options.labCastKeys = argv[++i];
            options.labCastFrame = std::atoi(argv[++i]);
        } else if (arg == "--lab-every" && hasValue) {
            options.labCastEvery = std::max(1, std::atoi(argv[++i]));
        } else if (arg == "--lab-speed" && hasValue) {
            options.labSpeed = std::clamp(std::atoi(argv[++i]), 0, 2);
        } else if (arg == "--lab-quality" && hasValue) {
            options.labQuality = std::clamp(std::atoi(argv[++i]), 0, 3);
        } else if (arg == "--lab-clean") {
            options.labClean = true;
        } else if (arg == "--lab-profile") {
            options.labProfile = true;
        } else if (arg == "--bench-frames" && hasValue) {
            options.benchFrames = std::max(1, std::atoi(argv[++i]));
            options.labProfile = true;
        } else if (arg == "--bench-seconds" && hasValue) {
            options.benchSeconds = static_cast<float>(std::atof(argv[++i]));
            options.labProfile = true;
        } else if (arg == "--lab-period" && hasValue) {
            options.labPeriod = std::max(0.02f, static_cast<float>(std::atof(argv[++i])));
        } else if (arg == "--monitor" && hasValue) {
            options.monitor = argv[++i];
        } else if (arg == "--window" && i + 2 < argc) {
            options.windowWidth = std::atoi(argv[++i]);
            options.windowHeight = std::atoi(argv[++i]);
        } else if (arg == "--bench-uncapped") {
            options.benchUncapped = true;
        } else if (arg == "--bench-walk") {
            options.benchWalk = true;
        } else if (arg == "--lab-cycle" && hasValue) {
            options.labCycle = std::max(60, std::atoi(argv[++i]));
        } else if (arg == "--bench-out" && hasValue) {
            options.benchOut = argv[++i];
        } else if (arg == "--bench-label" && hasValue) {
            options.benchLabel = argv[++i];
        } else if (arg == "--open-settings") {
            options.openSettings = true;
        } else if (arg == "--gallery-gray") {
            options.galleryGray = true;
        } else if (arg == "--gallery-pet" && hasValue) {
            options.galleryPet = std::atoi(argv[++i]);
        } else if (arg == "--spawn-wild" && hasValue) {
            options.spawnWild = argv[++i];
        } else if (arg == "--die-at-frame" && hasValue) {
            options.dieAtFrame = std::atoi(argv[++i]);
        } else if (arg == "--hold-use" && i + 2 < argc) {
            options.holdUseFrom = std::atoi(argv[++i]);
            options.holdUseTo = std::atoi(argv[++i]);
        } else if (arg == "--open-crafting") {
            options.openCrafting = true;
        } else if (arg == "--open-chest") {
            options.sampleBuildings = true;
            options.openChest = true;
        } else if (arg == "--sample-buildings") {
            options.sampleBuildings = true;
        } else if (arg == "--open-build") {
            options.openBuild = true;
        } else if (arg == "--open-inventory") {
            options.openInventory = true;
        } else if (arg == "--sample-items") {
            options.giveSample = 1;
        } else if (arg == "--save-dir" && hasValue) {
            options.saveDir = argv[++i];
        } else if (arg == "--open-pause") {
            options.openPause = true;
        } else if (arg == "--confirm-new-game") {
            options.openNewGameConfirm = true;
        } else if (arg == "--continue") {
            options.continueGame = true;
        } else if (arg == "--save-at-frame" && hasValue) {
            options.saveAtFrame = std::atoi(argv[++i]);
        } else if (arg == "--autosave-seconds" && hasValue) {
            options.autosaveSeconds = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--open-map") {
            options.openMap = true;
        } else if (arg == "--rotation-interval" && hasValue) {
            options.rotationInterval = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--rotation-index" && hasValue) {
            options.rotationIndex = std::atoi(argv[++i]);
        } else if (arg == "--rotate-at-frame" && hasValue) {
            options.rotateAtFrame = std::atoi(argv[++i]);
        } else if (arg == "--rotation-freeze" && hasValue) {
            options.rotationFreeze = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--view" && hasValue) {
            options.viewSpot = argv[++i];
        } else if (arg == "--hud-demo" && hasValue) {
            options.hudDemo = std::atoi(argv[++i]);
        } else if (arg == "--ui-mouse" && i + 2 < argc) {
            options.uiMouseX = static_cast<float>(std::atof(argv[++i]));
            options.uiMouseY = static_cast<float>(std::atof(argv[++i]));
        } else if (arg == "--gallery-zoom" && hasValue) {
            options.galleryZoom = static_cast<float>(std::atof(argv[++i]));
        } else {
            TraceLog(LOG_WARNING, "ELYMON: Unknown argument '%s'", arg.c_str());
        }
    }
    return options;
}

}  // namespace

int main(int argc, char** argv) {
    elymon::Paths::Init();

    elymon::GameConfig config;
    elymon::LoadGameConfig(elymon::Paths::Data("balance.json"), config);
    elymon::LoadBuildingsConfig(elymon::Paths::Data("buildings.json"), config.buildings);

    try {
        const elymon::LaunchOptions options = ParseArgs(argc, argv);
        // Automatic screenshot runs open without taking the keyboard focus, so keys typed in
        // another window cannot leak into the capture (raylib ORs this with the window flags).
        if (!options.screenshotPath.empty() || options.benchFrames > 0 || options.benchSeconds > 0.0f) {
            SetConfigFlags(FLAG_WINDOW_UNFOCUSED);
        }
        if (options.windowWidth > 0 && options.windowHeight > 0) {  // UI checks at other window sizes
            config.window.width = std::max(config.window.minWidth, options.windowWidth);
            config.window.height = std::max(config.window.minHeight, options.windowHeight);
        }
        if (!options.monitor.empty()) config.window.monitor = options.monitor;
        if (options.benchUncapped) {  // benchmark only: measure the real frame cost, not the cap
            config.window.vsync = false;
            config.window.targetFps = 0;
        }
        elymon::Game game(config, options);
        return game.Run();
    } catch (const std::exception& e) {
        TraceLog(LOG_ERROR, "ELYMON: Fatal error: %s", e.what());
        return 1;
    }
}
