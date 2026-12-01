#pragma once

#include <future>
#include <string>
#include <utility>
#include <vector>

#include "core/AssetManager.h"
#include "core/Config.h"
#include "core/GameSession.h"
#include "core/GameSettings.h"
#include "core/GameStateManager.h"
#include "core/GameWindow.h"
#include "core/InputManager.h"
#include "core/SaveManager.h"
#include "data/PetDatabase.h"
#include "data/WildlifeDatabase.h"
#include "render/GalleryScene.h"
#include "render/Minimap.h"
#include "render/WorldRenderer.h"
#include "systems/AmbientAudio.h"
#include "systems/AudioSystem.h"
#include "ui/CraftingMenu.h"
#include "ui/DeathScreen.h"
#include "ui/HUD.h"
#include "ui/InventoryScreen.h"
#include "ui/MainMenu.h"
#include "ui/PauseMenu.h"
#include "ui/SettingsMenu.h"
#include "ui/StarterSelect.h"
#include "world/CameraController.h"
#include "world/World.h"

namespace elymon {

// Development-only launch options (command line, see main.cpp). Defaults = normal game.
struct LaunchOptions {
    bool gallery = false;           // open the Graphics Preview / Asset Gallery
    std::string quickstartPet;      // skip the menus and start a run with this starter
    bool starterSelect = false;     // open the starter pet selection directly
    std::string screenshotPath;     // save one screenshot, then quit
    int screenshotFrame = 90;
    int galleryPage = 0;
    float galleryZoom = 1.0f;
    float galleryPanX = 0.0f;
    float galleryPanY = 0.0f;
    int galleryExpression = -1;  // -1 auto, 0 open, 1 blink, 2 happy, 3 focus
    std::vector<std::pair<std::string, std::string>> petVariants;  // --pet-variant red_fox=b
    bool galleryGray = false; // --gallery-gray: Skill Icons page starts in the grayscale test
    int galleryPet = 0;      // --gallery-pet n: pet shown on the Skill Icons page at zoom 2x
    int hudDemo = 0;         // --hud-demo 1|2: skill bar in mixed states (with --quickstart)
    float uiMouseX = -1.0f;   // --ui-mouse X Y: fixed UI cursor (hover / tooltip screenshots)
    float uiMouseY = -1.0f;
    float shotCropX = 0.0f, shotCropY = 0.0f, shotCropW = 0.0f, shotCropH = 0.0f;  // --shot-crop
    float shotCropScale = 2.0f;
    bool vfxLab = false;          // --vfx-lab [pet]: skill effects preview (Phase 3.5H-D)
    std::string vfxLabPet = "red_fox";
    int labDemoFrame = -1;        // --lab-demo N: fire the foundation demo at frame N (screenshots)
    std::string labCastKeys;      // --lab-cast <keys> N: B/Q/E/F/R, X/Y = petrify/freeze, O = R at an obstacle
    int labCastEvery = 0;         // --lab-every M: repeat that every M frames (stress test)
    int labCastFrame = -1;
    int labSpeed = 0;            // --lab-speed 0/1/2 = 1x/0.5x/0.25x
    int labQuality = -1;         // --lab-quality 0..3, temporary override
    bool labClean = false;       // --lab-clean hides range guides
    bool labProfile = false;     // --lab-profile logs frame-time statistics after warmup
    // Benchmark (D7). Development tools only: they never change gameplay or rendering.
    int benchFrames = 0;         // --bench-frames N: quit after N frames (also turns the profile on)
    bool benchUncapped = false;  // --bench-uncapped: no VSync / FPS cap, to see the real frame cost
    bool benchWalk = false;      // --bench-walk: the player walks a loop by itself (normal gameplay)
    int labCycle = 0;            // --lab-cycle N: VFX Lab switches to the next pet every N frames
    float labPeriod = 0.0f;      // --lab-period S: repeat --lab-cast every S seconds (instead of frames)
    float benchSeconds = 0.0f;   // --bench-seconds S: quit after S seconds of measuring
    std::string monitor;         // --monitor laptop|primary|N: which screen opens the window
    int windowWidth = 0;         // --window W H: start size (UI checks at other resolutions)
    int windowHeight = 0;
    std::string benchOut;        // --bench-out file: append the summary (and a memory timeline)
    std::string benchLabel;      // --bench-label text: name of the scenario in that file
    bool openSettings = false;    // --open-settings: start on the Settings screen (screenshots)
    bool openMap = false;         // --open-map: with --quickstart, open the World Map (screenshots)
    bool openInventory = false;   // --open-inventory: with --quickstart, open the inventory (screenshots)
    bool openBuild = false;       // --open-build: preview the build menu
    bool openChest = false;       // --open-chest: show a stocked chest for UI review
    bool sampleBuildings = false; // --sample-buildings: populated camp for screenshots
    bool openCrafting = false;    // --open-crafting: with --quickstart, open the Crafting screen (screenshots)
    int giveSample = 0;
    int holdUseFrom = -1;         // --hold-use FROM TO: dev, hold the left mouse button over these frames,
    int holdUseTo = -1;           // aiming 450 units to the right of the player (bow / tool screenshots)           // --sample-items N: dev, a filled inventory (Lv 6, bow, arrows, drops) for screenshots
    // Phase 4A biome rotation (dev): --rotation-interval S, --rotation-index K (start on layout K),
    // --rotate-at-frame N (start a shift at frame N), --rotation-freeze T (hold a shift at 0..1).
    float rotationInterval = 0.0f;
    int rotationIndex = 0;
    int rotateAtFrame = -1;
    float rotationFreeze = -1.0f;
    // Phase 4B: --spawn-wild id[,id...] puts these animals around the player (with --quickstart),
    // --die-at-frame N kills the player at frame N (Death Screen screenshots).
    std::string spawnWild;
    int dieAtFrame = -1;
    std::string viewSpot;         // --view NAME: with --quickstart, start at a terrain showcase spot
                                  // (spawn, lake, ford, river, grove, edge) or "X,Y"
    // Demo Save System. Dev runs (--quickstart, --vfx-lab, --shot, --bench-*) never touch the
    // player's save unless --save-dir points them at a test folder.
    std::string saveDir;          // --save-dir DIR: save folder (instead of %LOCALAPPDATA%/ELYMON)
    bool continueGame = false;    // --continue: start by loading the save (like Continue)
    int saveAtFrame = -1;         // --save-at-frame N: save the run at frame N
    float autosaveSeconds = 0.0f; // --autosave-seconds S: auto-save period (default 60)
    bool openPause = false;       // --open-pause: with --quickstart, open the Pause menu (screenshots)
    bool openNewGameConfirm = false; // --confirm-new-game: Main Menu with the New Game warning open
};

// Owns every system and runs the main loop: input -> update -> render.
class Game {
public:
    explicit Game(GameConfig config, LaunchOptions options = {});
    int Run();

private:
    enum class Command {
        None,
        NewGame,       // opens the starter pet selection
        StartRun,      // starter chosen
        OpenSettings,
        OpenCrafting,
        CloseOverlay,
        Craft,
        ToMainMenu,
        Respawn,
        ToggleFullscreen,
        Quit,
        SaveGame,      // Pause > Save Game
        SaveAndMenu,   // Pause / Death Screen > Save & Return to Menu
        Continue       // Main Menu > Continue
    };

    // Demo Save System (docs/SAVE_SYSTEM.md).
    static constexpr float kAutosaveSeconds = 60.0f;
    bool SavingAllowed() const;
    bool SaveGameNow(bool announce);   // false when saving is off or the write failed (message shown)
    void ContinueGame();
    bool ApplyLoadedSave(const nlohmann::json& data, std::string* error);
    void EnterLoadedRun();

    void DrawLoadingFrame();
    void SetUpHudDemo();
    // VFX Lab (--vfx-lab): pet Lv 40 with every rank, at the Training Ground, unlimited casting.
    void SetUpVfxLab(const std::string& petId);
    void UpdateVfxLab();
    void DrawVfxLabOverlay(ui::Context& ctx);
    void SaveSettingsNow();
    void ApplyFrameLimit();
    void CaptureScreenshotIfRequested();
    void HandleGlobalInput();
    void HandleDevTools();
    void Update(float dt);
    void UpdateGameplay(float dt);
    void UpdateMenuCamera(float dt);
    void Render(float dt);
    void ExecuteCommand();
    void StartNewGame(const std::string& petId, const std::string& playerName);
    ui::Context MakeUIContext(float dt) const;
    RenderScene MakeScene(bool inSession) const;

    // Declaration order matters: the window is created first and destroyed last,
    // so GPU and audio resources are released while it still exists.
    GameConfig config_;
    LaunchOptions options_;
    EquipmentConfig equipmentConfig_;
    PetDatabase pets_;
    WildlifeDatabase wildlifeDb_;
    GameWindow window_;
    AssetManager assets_;
    AudioSystem audio_;
    AmbientAudio ambient_;  // Phase 4A environment sound
    InputManager input_;
    GameStateManager states_;
    GameSettings settings_;

    World world_;
    GameSession session_;
    SaveManager saves_;
    float autosaveTimer_ = 0.0f;
    CameraController camera_;
    CameraController menuCamera_;
    WorldRenderer worldRenderer_;
    Minimap minimap_;  // Phase 4A: minimap + World Map picture
    std::future<Minimap::Picture> mapJob_;  // next biome layout's picture (worker thread)
    int mapJobIndex_ = -1;
    int mapRevision_ = -1;
    void SyncMinimap();

    MainMenu mainMenu_;
    PauseMenu pauseMenu_;
    SettingsMenu settingsMenu_;
    CraftingMenu craftingMenu_;
    DeathScreen deathScreen_;
    InventoryScreen inventoryScreen_;
    enum class BuildMode { Closed, Menu, Place, Remove, Chest };
    BuildMode buildMode_ = BuildMode::Closed;
    BuildingKind buildKind_ = BuildingKind::Spike;
    int chestId_ = -1;
    void DrawBuildingUI(ui::Context& ctx);
    Vector2 BuildPoint() const;
    bool inventoryOpen_ = false;  // Phase 4C-1: an overlay that does not pause the world
    StarterSelect starterSelect_;
    HUD hud_;
    GalleryScene gallery_;
    bool galleryActive_ = false;
    long long frameIndex_ = 0;

    Command pending_ = Command::None;
    ToolKind pendingTool_ = ToolKind::Sword;
    ItemId pendingItem_ = ItemId::None;
    float time_ = 0.0f;
    float fade_ = 1.0f;
    float hintTimer_ = 0.0f;
    float lastFrameMs_ = 0.0f;
    int lastCursor_ = -1;
    bool quit_ = false;
    // VFX Lab state (visual tools only).
    bool labActive_ = false;
    bool labPaused_ = false;
    bool labOverlay_ = true;   // H: real skill ranges
    int labSpeed_ = 0;         // T: 1x / 0.5x / 0.25x
    char labReplayKey_ = 'R';
    int labPet_ = 0;
    // Benchmark (D7, development only).
    double startupMs_ = 0.0;
    float labPeriodTimer_ = 0.0f;
    double minimizedSince_ = -1.0;  // window minimized: no drawing, world sounds paused
    std::vector<std::pair<std::string, double>> startupPhases_;
    struct BenchPeaks {
        int particles = 0, voices = 0, projectiles = 0, zones = 0, decals = 0;
        double wallSeconds = 0.0, cpuSeconds = 0.0;
        double memStartMB = 0.0, memEndMB = 0.0, memPeakMB = 0.0, privateStartMB = 0.0, privateEndMB = 0.0;
        double privatePeakMB = 0.0;
        int stalls = 0;              // frames > 100 ms by the wall clock (window event loop blocked)
        double stallSeconds = 0.0;
    };
    void WriteBenchReport(std::vector<float>& frameMs, std::vector<float>& updateMs, const BenchPeaks& peaks);
};

}  // namespace elymon
