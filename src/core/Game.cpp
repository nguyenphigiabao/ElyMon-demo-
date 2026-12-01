#include "core/Game.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <utility>

#include "core/ProcessStats.h"

#include "core/MathUtils.h"
#include "core/Paths.h"
#include "gfx/PetArt.h"
#include "gfx/ItemArt.h"
#include "gfx/PetRig.h"
#include "gfx/ProceduralArt.h"
#include "gfx/Shapes.h"
#include "gfx/SkillIcons.h"
#include "systems/SkillAudio.h"
#include "systems/WildlifeAudio.h"
#include "rlgl.h"

namespace elymon {

using namespace elymon::math;

namespace {
EquipmentConfig LoadEquipment() {
    EquipmentConfig equipment = EquipmentConfig::Defaults();
    LoadEquipmentConfig(Paths::Data("equipment.json"), equipment);
    return equipment;
}

WildlifeDatabase LoadWildlife() {
    std::string itemError;  // Phase 4C-1: item names / stacks (code keeps the defaults if the file is missing)
    if (!LoadItemTable(Paths::Data("items.json"), &itemError)) TraceLog(LOG_WARNING, "ELYMON: %s", itemError.c_str());
    WildlifeDatabase db;
    db.Load(Paths::Data("wildlife.json"));
    for (const std::string& e : db.Errors()) TraceLog(LOG_WARNING, "ELYMON: %s", e.c_str());
    return db;
}

PetDatabase LoadPets() {
    PetDatabase db;
    db.Load(Paths::Data("pets.json"), Paths::Data("skills.json"));
    for (const std::string& e : db.Errors()) TraceLog(LOG_WARNING, "ELYMON: %s", e.c_str());
    TraceLog(LOG_INFO, "ELYMON: loaded %d pets (%d starters)", static_cast<int>(db.Pets().size()),
             static_cast<int>(db.Starters().size()));
    return db;
}
}  // namespace

Game::Game(GameConfig config, LaunchOptions options)
    : config_(std::move(config)),
      options_(std::move(options)),
      equipmentConfig_(LoadEquipment()),
      pets_(LoadPets()),
      wildlifeDb_(LoadWildlife()),
      window_(config_.window),
      assets_(Paths::Assets()) {
    // Startup timing (logged once): where the loading time goes.
    using Clock = std::chrono::steady_clock;
    const Clock::time_point start = Clock::now();
    Clock::time_point mark = start;
    auto phase = [&](const char* name) {
        const Clock::time_point now = Clock::now();
        const double ms = std::chrono::duration<double, std::milli>(now - mark).count();
        TraceLog(LOG_INFO, "STARTUP: %-18s %8.1f ms", name, ms);
        startupPhases_.emplace_back(name, ms);
        mark = now;
    };
    DrawLoadingFrame();

    settings_.showFps = config_.ui.showFps;
    settings_.uiScale = config_.ui.baseScale;
    LoadSettings(Paths::Saves("settings.json"), settings_);  // saved choices override the defaults
    if (settings_.fullscreen != window_.IsFullscreen()) window_.ToggleFullscreen();
    ApplyFrameLimit();
    phase("settings");

    RegisterProceduralArt(assets_, config_.world.greenForest, equipmentConfig_);
    RegisterSkillIcons(assets_, pets_, Paths::Assets());  // before RegisterPetArt: SVG icons win
    RegisterPetArt(assets_, pets_);
    RegisterPetRigs(assets_, Paths::Assets());
    RegisterItemArt(assets_);  // Phase 4C-1 item icons + loot bag
    phase("register sprites");
    assets_.LoadFonts();
    phase("fonts");
    assets_.LoadAllSprites();
    phase("bake sprites");
    audio_.Init(Paths::Assets(), settings_.masterVolume);
    RegisterSkillSounds(audio_);
    RegisterEnvironmentSounds(audio_);
    RegisterWildlifeSounds(audio_);
    audio_.LoadBank();
    audio_.SetVolumes(settings_.masterVolume, settings_.sfxVolume, settings_.musicVolume);
    phase("audio bank");

    world_.Generate(config_.world);
    session_.SetWildlife(&wildlifeDb_);
    session_.Init(config_, equipmentConfig_, &pets_, world_, &audio_);
    phase("world + session");
    worldRenderer_.Init(assets_, config_.world.greenForest);
    worldRenderer_.InitTerrain(world_, config_.world.terrain);
    minimap_.Init(world_, config_.world.terrain);
    mapRevision_ = world_.ShiftRevision();
    phase("renderer + VFX atlas");
    for (const auto& [petId, variant] : options_.petVariants) worldRenderer_.SetPetVariant(petId, variant);
    hud_.Init(assets_);
    inventoryScreen_.Init(assets_);
    craftingMenu_.Init(assets_);
    starterSelect_.Init(assets_, pets_);

    camera_.Init(config_.camera, world_.SpawnPoint());
    menuCamera_.Init(config_.camera, world_.SpawnPoint());
    menuCamera_.SnapTo(world_.SpawnPoint(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
    mainMenu_.ResetIntro();

    gallery_.Init(assets_, pets_, config_, equipmentConfig_);
    gallery_.SetWorld(&world_);
    gallery_.SetWildlife(&wildlifeDb_);
    gallery_.SetView(options_.galleryPage, options_.galleryZoom, {options_.galleryPanX, options_.galleryPanY});
    gallery_.SetForcedExpression(options_.galleryExpression);
    gallery_.SetIconPet(options_.galleryPet);
    gallery_.SetIconsGray(options_.galleryGray);
    phase("UI + gallery");
    startupMs_ = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    TraceLog(LOG_INFO, "STARTUP: total %.1f ms (after the window opened), %d sprites, %d textures %.1f MB",
             startupMs_, assets_.SpriteCount(), assets_.TextureCount(), assets_.TextureBytes() / (1024.0 * 1024.0));
    // Demo Save System: one slot in %LOCALAPPDATA%/ELYMON (or --save-dir).
    saves_.SetDirectory(options_.saveDir.empty() ? SaveManager::DefaultDirectory() : std::filesystem::path(options_.saveDir));
    TraceLog(LOG_INFO, "SAVE: folder '%s' (saving %s)", saves_.Directory().u8string().c_str(), SavingAllowed() ? "on" : "off for this dev run");
    galleryActive_ = options_.gallery;
    if (options_.starterSelect && !galleryActive_) {
        starterSelect_.Reset();
        states_.Push(GameState::StarterSelect);
    }
    if (!options_.quickstartPet.empty() && !galleryActive_) {
        StartNewGame(options_.quickstartPet, config_.player.defaultName);
        fade_ = 0.0f;
        if (options_.hudDemo > 0) SetUpHudDemo();
        if (options_.rotationInterval > 0.0f) session_.DevSetRotationInterval(options_.rotationInterval);
        if (options_.rotationIndex > 0) session_.DevJumpRotation(world_, options_.rotationIndex);
        if (options_.rotationFreeze >= 0.0f) session_.DevFreezeShift(options_.rotationFreeze);
        if (!options_.viewSpot.empty()) {
            Vector2 at = world_.SpawnPoint();
            bool found = false;
            for (const auto& [name, spot] : world_.GetTerrain().Showcase()) {
                if (name == options_.viewSpot) {
                    at = spot;
                    found = true;
                }
            }
            const std::size_t comma = options_.viewSpot.find(',');
            if (!found && comma != std::string::npos) {
                at = {static_cast<float>(std::atof(options_.viewSpot.substr(0, comma).c_str())),
                      static_cast<float>(std::atof(options_.viewSpot.substr(comma + 1).c_str()))};
            }
            session_.DevTeleport(at, world_);
            camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
        }
        if (!options_.spawnWild.empty()) {
            // Dev: the listed animals in a ring in front of the player (screenshots, play-tests).
            std::vector<std::string> ids;
            std::string cur;
            for (char c : options_.spawnWild + ",") {
                if (c == ',') {
                    if (!cur.empty()) ids.push_back(cur);
                    cur.clear();
                } else {
                    cur += c;
                }
            }
            const Vector2 p = session_.GetPlayer().Position();
            for (std::size_t i = 0; i < ids.size(); ++i) {
                const float a = -0.9f + 1.8f * (ids.size() > 1 ? static_cast<float>(i) / static_cast<float>(ids.size() - 1) : 0.5f);
                session_.DevSpawnWild(ids[i], {p.x + std::cos(a) * 300.0f, p.y + std::sin(a) * 300.0f});
            }
        }
        if (options_.giveSample > 0) session_.DevSampleItems();
        if (options_.sampleBuildings) {
            session_.DevGrantResources(140);
            const Vector2 p = session_.GetPlayer().Position();
            session_.PlaceBuilding(world_, BuildingKind::Spike, Add(p, {-160, 120}));
            session_.PlaceBuilding(world_, BuildingKind::Wall, Add(p, {-130, -95}));
            session_.PlaceBuilding(world_, BuildingKind::Windmill, Add(p, {0, -128}));
            if (session_.PlaceBuilding(world_, BuildingKind::Chest, Add(p, {92, 0}))) {
                const int id = session_.NearbyChest(world_);
                for (int i = 0; i < Inventory::kSlots; ++i) {
                    const ItemId item = session_.GetPlayer().Items().Slot(i).id;
                    if (item == ItemId::Stone || item == ItemId::Hide) session_.TransferChest(world_, id, true, i);
                }
            }
        }
        if (options_.openChest && (chestId_ = session_.NearbyChest(world_)) >= 0) buildMode_ = BuildMode::Chest;
        if (options_.openBuild) buildMode_ = BuildMode::Menu;
        if (options_.openInventory) {
            inventoryOpen_ = true;
            inventoryScreen_.Reset();
        }
        if (options_.openMap) states_.Push(GameState::WorldMap);
        if (options_.openCrafting) {
            craftingMenu_.Reset();
            states_.Push(GameState::Crafting);
        }
    }
    if (options_.continueGame && !galleryActive_) ContinueGame();
    if (options_.openPause && states_.Current() == GameState::Playing) {
        pauseMenu_.Reset();
        states_.Push(GameState::Paused);
    }
    if (options_.openNewGameConfirm && states_.Current() == GameState::MainMenu) mainMenu_.OpenNewGameConfirm();
    if (options_.vfxLab && !galleryActive_) SetUpVfxLab(options_.vfxLabPet);
    if (options_.openSettings && !galleryActive_) {
        settingsMenu_.Reset();
        states_.Push(GameState::Settings);
    }
}

void Game::ApplyFrameLimit() {
    const bool unlock = settings_.unlockFps || options_.benchUncapped;
    if (!unlock && config_.window.vsync) SetWindowState(FLAG_VSYNC_HINT);
    else if (IsWindowState(FLAG_VSYNC_HINT)) ClearWindowState(FLAG_VSYNC_HINT);
    SetTargetFPS(unlock ? 0 : config_.window.targetFps);
}

void Game::SaveSettingsNow() {
    // Automatic screenshot / benchmark runs never write the player's settings: a stray click on
    // their window (or a temporary --lab-quality) must not change the saved Master Volume etc.
    if (!options_.screenshotPath.empty() || options_.benchFrames > 0 || options_.benchSeconds > 0.0f) return;
    settings_.fullscreen = window_.IsFullscreen();
    SaveSettings(Paths::Saves("settings.json"), settings_);
}

namespace {
const char* kLabPets[6] = {"red_fox", "snowy_owl", "otter", "pangolin", "cheetah", "cobra"};
constexpr float kLabSpeeds[3] = {1.0f, 0.5f, 0.25f};
}  // namespace

void Game::SetUpVfxLab(const std::string& petId) {
    // Preview only: a fresh throw-away run (nothing is saved), placed at the Training Ground.
    labActive_ = true;
    labSpeed_ = options_.labSpeed;
    if (options_.labClean) labOverlay_ = false;
    for (int i = 0; i < 6; ++i) {
        if (petId == kLabPets[i]) labPet_ = i;
    }
    StartNewGame(kLabPets[labPet_], "VFX Lab");
    const Vector2 c = world_.TrainingCenter();
    // Keep the nearest dummy inside Owl's self-centered ultimate in the preview.
    session_.DevPrepareLab(40, {c.x - (petId == "snowy_owl" ? 100.0f : 250.0f), c.y + 60.0f}, world_);
    camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
    hintTimer_ = 0.0f;
    fade_ = 0.0f;
}

void Game::UpdateVfxLab() {
    if (!labActive_ || states_.Current() != GameState::Playing) return;
    if (IsKeyPressed(KEY_LEFT_BRACKET) || IsKeyPressed(KEY_RIGHT_BRACKET)) {
        labPet_ = (labPet_ + (IsKeyPressed(KEY_RIGHT_BRACKET) ? 1 : 5)) % 6;
        SetUpVfxLab(kLabPets[labPet_]);
    }
    if (options_.labCycle > 0 && frameIndex_ % options_.labCycle == 0) {  // --lab-cycle: long-session test
        labPet_ = (labPet_ + 1) % 6;
        SetUpVfxLab(kLabPets[labPet_]);
    }
    if (IsKeyPressed(KEY_T)) labSpeed_ = (labSpeed_ + 1) % 3;
    if (IsKeyPressed(KEY_P)) labPaused_ = !labPaused_;
    if (IsKeyPressed(KEY_M)) audio_.SetMuted(!audio_.Muted());
    if (IsKeyPressed(KEY_H)) labOverlay_ = !labOverlay_;
    if (IsKeyPressed(KEY_V)) session_.DevVfxDemo(camera_.ScreenToWorld(input_.MouseScreen()));
    auto nearestDummy = [&]() -> const Unit* {
        const Unit* target = nullptr;
        float best = 1e9f;
        for (const Unit& u : session_.Units().Units()) {
            const float d = Distance(u.position, session_.ActivePet().position);
            if (u.alive && u.kind == UnitKind::TrainingDummy && d < best) {
                best = d;
                target = &u;
            }
        }
        return target;
    };
    for (int key : {KEY_Q, KEY_E, KEY_F, KEY_R}) {
        if (IsKeyPressed(key)) labReplayKey_ = static_cast<char>(key);
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) labReplayKey_ = 'B';
    if (IsKeyPressed(KEY_J)) {
        if (const Unit* target = nearestDummy()) {
            if (labReplayKey_ == 'B') session_.DevAttack(target->id);
            else session_.DevCast(labReplayKey_ == 'Q' ? SkillSlot::Q : labReplayKey_ == 'E' ? SkillSlot::E :
                                  labReplayKey_ == 'F' ? SkillSlot::F : SkillSlot::R, target->position);
        }
    }
    if (IsKeyPressed(KEY_Y)) {
        const int id = session_.Units().UnitAt(camera_.ScreenToWorld(input_.MouseScreen()), 400.0f);
        if (id >= 0) session_.DevFreeze(id, 1.4f);
    }
    // X: Petrify preview on the target nearest the cursor (the status look and its sounds, 3 s).
    if (IsKeyPressed(KEY_X)) {
        const int id = session_.Units().UnitAt(camera_.ScreenToWorld(input_.MouseScreen()), 400.0f);
        if (id >= 0) session_.DevPetrify(id, 3.0f);
    }
    // --lab-cast KEYS N [--lab-every M] (screenshots, stress tests): each key in turn on the nearest dummy.
    bool castNow = !options_.labCastKeys.empty() && options_.labCastFrame >= 0 &&
                   (frameIndex_ == options_.labCastFrame ||
                    (options_.labCastEvery > 0 && frameIndex_ > options_.labCastFrame &&
                     (frameIndex_ - options_.labCastFrame) % options_.labCastEvery == 0));
    // --lab-period S: the same in seconds of game time, so capped and uncapped runs get the same load.
    if (options_.labPeriod > 0.0f && !options_.labCastKeys.empty() && frameIndex_ >= options_.labCastFrame) {
        labPeriodTimer_ -= GetFrameTime();
        castNow = labPeriodTimer_ <= 0.0f;
        if (castNow) labPeriodTimer_ += options_.labPeriod;
    }
    if (castNow) {
        const Unit* target = nearestDummy();
        for (char key : options_.labCastKeys) {
            if (target == nullptr) break;
            switch (key) {
                case 'B': session_.DevAttack(target->id); break;
                case 'Q': session_.DevCast(SkillSlot::Q, target->position); break;
                case 'E': session_.DevCast(SkillSlot::E, target->position); break;
                case 'F': session_.DevCast(SkillSlot::F, target->position); break;
                case 'R': session_.DevCast(SkillSlot::R, target->position); break;
                case 'O': { // preview an ultimate aimed at the nearest solid obstacle
                    const WorldProp* obstacle = nullptr;
                    float distance = 1e9f;
                    for (const auto& prop : world_.Props()) {
                        const float d = DistanceSq(prop.position, session_.ActivePet().position);
                        if (prop.active && prop.colliderRadius > 0.0f && d < distance) {
                            obstacle = &prop;
                            distance = d;
                        }
                    }
                    if (obstacle != nullptr) session_.DevCast(SkillSlot::R, obstacle->position);
                    break;
                }
                case 'X': session_.DevPetrify(target->id, 3.0f); break;
                case 'Y': session_.DevFreeze(target->id, 1.4f); break;
                default: break;
            }
        }
    }
    if (frameIndex_ == options_.labDemoFrame) {  // --lab-demo N (screenshots)
        const Vector2 p = session_.GetPlayer().Position();
        session_.DevVfxDemo({p.x + 170.0f, p.y - 30.0f});
    }
    session_.DevLabTick();
}

void Game::SetUpHudDemo() {
    // Development aid (--hud-demo 1|2): puts the skill bar into a mix of states for screenshots,
    // through the same calls a player would trigger (levels, Ctrl+Q/E/F, cooldowns).
    // Pet level 12: Q rank 2 and E, F rank 1 learned, one Skill Point left for E (+ button).
    session_.DevAddPetLevels(11);
    session_.UpgradeSkill(SkillSlot::Q);
    session_.UpgradeSkill(SkillSlot::Q);
    session_.UpgradeSkill(SkillSlot::E);
    session_.UpgradeSkill(SkillSlot::F);
    Pet& pet = session_.ActivePet();
    pet.StartCooldown(SkillSlot::Q, pet.CooldownTotal(SkillSlot::Q) > 0.0f ? pet.CooldownTotal(SkillSlot::Q) : 5.5f);
    if (options_.hudDemo == 2) pet.TickCooldowns(4.2f);  // Q almost ready: shows tenths of a second
    pet.StartCooldown(SkillSlot::F, 15.0f);
}

void Game::CaptureScreenshotIfRequested() {
    // Development aid (--shot): grabs the finished back buffer before it is presented.
    if (options_.screenshotPath.empty() || frameIndex_ != options_.screenshotFrame) return;
    rlDrawRenderBatchActive();  // flush queued UI draws, or they are missing from the capture
    Image image = LoadImageFromScreen();
    if (options_.shotCropW > 0.0f && options_.shotCropH > 0.0f) {
        // --shot-crop X Y W H [scale]: close-up of one screen region (e.g. the skill bar).
        ImageCrop(&image, {options_.shotCropX, options_.shotCropY, options_.shotCropW, options_.shotCropH});
        const float k = std::max(1.0f, options_.shotCropScale);
        ImageResize(&image, static_cast<int>(static_cast<float>(image.width) * k),
                    static_cast<int>(static_cast<float>(image.height) * k));
    }
    if (ExportImage(image, options_.screenshotPath.c_str())) {
        TraceLog(LOG_INFO, "ELYMON: Screenshot saved to '%s'", options_.screenshotPath.c_str());
    }
    UnloadImage(image);
    quit_ = true;
}

void Game::DrawLoadingFrame() {
    BeginDrawing();
    ClearBackground(config_.world.greenForest.outsideColor);
    const char* text = "Loading ELYMON...";
    const int size = 30;
    DrawText(text, (GetScreenWidth() - MeasureText(text, size)) / 2, GetScreenHeight() / 2 - size / 2, size,
             Color{255, 246, 226, 255});
    EndDrawing();
}

int Game::Run() {
    // Profile (--lab-profile / --bench-frames): frame times after a 120-frame warm-up, peaks,
    // process memory and CPU. Measuring never changes what is simulated or drawn.
    std::vector<float> labFrameMs, labUpdateMs;
    BenchPeaks peaks;
    const bool profiling = options_.labProfile;
    if (profiling) {
        labFrameMs.reserve(200000);
        labUpdateMs.reserve(200000);
    }
    proc::Sample benchStart;
    double benchWallStart = 0.0, nextSample = 0.0, lastFrameStart = 0.0;
    FILE* memFile = nullptr;
    while (!quit_ && !WindowShouldClose()) {
        if (IsWindowMinimized()) {
            // Minimized: Windows blocks the buffer swap, so the game was frozen anyway while the
            // audio thread kept looping zone sounds. Now nothing is drawn, the world sounds pause
            // with the frozen simulation, and only window events are handled until it is restored.
            if (states_.Contains(GameState::Playing)) audio_.SetWorldPaused(true);
            if (minimizedSince_ < 0.0) {
                minimizedSince_ = GetTime();
                TraceLog(LOG_INFO, "WINDOW: minimized, world paused");
            }
            PollInputEvents();
            WaitTime(0.05);
            continue;
        }
        if (minimizedSince_ >= 0.0) {
            TraceLog(LOG_INFO, "WINDOW: restored after %.1f s", GetTime() - minimizedSince_);
            minimizedSince_ = -1.0;
        }
        const float rawDt = GetFrameTime();
        const float dt = std::min(rawDt, config_.window.maxFrameTime);
        lastFrameMs_ = rawDt * 1000.0f;
        time_ += dt;
        ++frameIndex_;
        const double frameStart = GetTime();
        if (options_.benchFrames > 0 && frameIndex_ >= options_.benchFrames) quit_ = true;

        input_.Update();
        HandleGlobalInput();
        Update(dt);

        // Presentation-only systems: mixer volumes, VFX quality, screen shake (visual only).
        audio_.SetVolumes(settings_.masterVolume, settings_.sfxVolume, settings_.musicVolume);
        audio_.SetListener(camera_.Camera().target);
        // A run that is not being simulated (menus over it, VFX Lab pause) is silent and still.
        const bool inRun = states_.Contains(GameState::Playing);
        const bool frozen = inRun && (states_.Current() != GameState::Playing || (labActive_ && labPaused_));
        audio_.SetWorldPaused(frozen);
        if (inRun && !frozen) ambient_.Update(dt, audio_, world_, camera_.Camera().target);
        audio_.Update(dt);
        if (inRun && states_.Current() != GameState::Playing) {
            // Window size / fullscreen changes made from Settings must re-centre the paused view.
            camera_.Update(0.0f, session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
        }
        session_.SetVfxQuality(labActive_ && options_.labQuality >= 0 ? options_.labQuality : static_cast<int>(settings_.vfxQuality));
        camera_.SetShake(settings_.screenShake, settings_.shakeIntensity);
        camera_.AddTrauma(session_.TakeShakeTrauma());
        camera_.UpdateShake(frozen ? 0.0f : dt);
        const double updateEnd = GetTime();

        Render(dt);
        ExecuteCommand();
        const double renderEnd = GetTime();
        if (profiling) {
            // Long frames: say which part took the time (the next frame's rawDt is this whole frame).
            const double updateMs = (updateEnd - frameStart) * 1000.0;
            const double renderMs = (renderEnd - updateEnd) * 1000.0;
            if (updateMs + renderMs > 50.0) {
                TraceLog(LOG_WARNING, "SPIKE: frame %lld update %.1f ms, render+present %.1f ms, particles %d, voices %d",
                         frameIndex_, updateMs, renderMs, session_.Effects().AliveParticles(), audio_.ActiveVoices());
            }
            if (rawDt > 0.05f) TraceLog(LOG_WARNING, "SPIKE: frame %lld measured %.1f ms between frames", frameIndex_, rawDt * 1000.0f);
        }

        if (profiling && frameIndex_ == 120) {
            benchStart = proc::Read();
            benchWallStart = GetTime();
            peaks.memStartMB = peaks.memPeakMB = benchStart.workingSetMB;
            peaks.privateStartMB = peaks.privatePeakMB = benchStart.privateMB;
            if (!options_.benchOut.empty()) {  // timeline written as it goes (survives a killed run)
                const std::string memPath =
                    options_.benchOut + "." + (options_.benchLabel.empty() ? "run" : options_.benchLabel) + ".mem.csv";
                memFile = std::fopen(memPath.c_str(), "w");
                if (memFile != nullptr) std::fprintf(memFile, "seconds,working_set_mb,private_mb,particles,voices\n");
            }
        }
        // Wall time between two frame starts: unlike GetFrameTime() it also contains the window
        // event polling, which Windows can block (window minimized, moved or resized).
        if (profiling && frameIndex_ > 121 && frameStart - lastFrameStart > 0.1) {
            ++peaks.stalls;
            peaks.stallSeconds += frameStart - lastFrameStart;
            TraceLog(LOG_WARNING, "SPIKE: frame %lld stalled %.1f ms (wall clock)", frameIndex_,
                     (frameStart - lastFrameStart) * 1000.0);
        }
        lastFrameStart = frameStart;
        if (profiling && frameIndex_ > 120 && options_.benchSeconds > 0.0f &&
            GetTime() - benchWallStart >= options_.benchSeconds) {
            quit_ = true;
        }
        if (profiling && frameIndex_ > 120) {
            // rawDt is the previous frame: the whole loop including Render, the buffer swap and any wait.
            labFrameMs.push_back(rawDt * 1000.0f);
            labUpdateMs.push_back(static_cast<float>((updateEnd - frameStart) * 1000.0));
            const EffectsSystem& fx = session_.Effects();
            peaks.particles = std::max(peaks.particles, fx.AliveParticles());
            peaks.voices = std::max(peaks.voices, audio_.ActiveVoices());
            peaks.projectiles = std::max(peaks.projectiles, static_cast<int>(session_.Combat().Projectiles().size()));
            peaks.zones = std::max(peaks.zones, static_cast<int>(session_.Combat().Zones().size()));
            peaks.decals = std::max(peaks.decals, static_cast<int>(fx.Decals().size() + fx.Shockwaves().size()));
            const double now = GetTime() - benchWallStart;
            if (now >= nextSample) {  // memory timeline, once per second
                const proc::Sample m = proc::Read();
                peaks.memPeakMB = std::max(peaks.memPeakMB, m.workingSetMB);
                peaks.privatePeakMB = std::max(peaks.privatePeakMB, m.privateMB);
                char line[128];
                std::snprintf(line, sizeof(line), "%.0f,%.1f,%.1f,%d,%d", now, m.workingSetMB, m.privateMB, fx.AliveParticles(),
                              audio_.ActiveVoices());
                if (memFile != nullptr) {
                    std::fprintf(memFile, "%s\n", line);
                    std::fflush(memFile);
                }
                nextSample += 1.0;
            }
        }
    }
    if (!labFrameMs.empty()) {
        const proc::Sample end = proc::Read();
        peaks.wallSeconds = GetTime() - benchWallStart;
        peaks.cpuSeconds = end.cpuSeconds - benchStart.cpuSeconds;
        peaks.memEndMB = end.workingSetMB;
        peaks.privateEndMB = end.privateMB;
        peaks.memPeakMB = std::max(peaks.memPeakMB, end.workingSetMB);
        WriteBenchReport(labFrameMs, labUpdateMs, peaks);
    }
    if (memFile != nullptr) std::fclose(memFile);
    SaveSettingsNow();
    // Closing the window during a run keeps the progress (the next Continue starts here).
    if (states_.Contains(GameState::Playing)) SaveGameNow(false);
    return 0;
}

void Game::WriteBenchReport(std::vector<float>& frameMs, std::vector<float>& updateMs, const BenchPeaks& peaks) {
    auto mean = [](const std::vector<float>& v) {
        double total = 0.0;
        for (float x : v) total += x;
        return v.empty() ? 0.0 : total / static_cast<double>(v.size());
    };
    const double meanMs = mean(frameMs);
    const double meanUpdate = mean(updateMs);
    std::sort(frameMs.begin(), frameMs.end());
    const std::size_t n = frameMs.size();
    auto pct = [&](double q) { return frameMs[static_cast<std::size_t>(static_cast<double>(n - 1) * q)]; };
    // 1% low = average FPS of the slowest 1% of frames.
    const std::size_t worst = std::max<std::size_t>(1, n / 100);
    double worstTotal = 0.0;
    for (std::size_t i = n - worst; i < n; ++i) worstTotal += frameMs[i];
    const double low1 = 1000.0 / (worstTotal / static_cast<double>(worst));
    int over16 = 0, over33 = 0;
    for (float ms : frameMs) {
        over16 += ms > 1000.0f / 60.0f ? 1 : 0;
        over33 += ms > 1000.0f / 30.0f ? 1 : 0;
    }
    const double cpuOneCore = peaks.wallSeconds > 0.0 ? 100.0 * peaks.cpuSeconds / peaks.wallSeconds : 0.0;
    const int cores = proc::LogicalCores();

    char summary[1600];
    std::snprintf(summary, sizeof(summary),
                  "label=%s frames=%d mean_ms=%.3f avg_fps=%.1f low1_fps=%.1f p50_ms=%.2f p95_ms=%.2f p99_ms=%.2f max_ms=%.2f "
                  "frames_over_16.7ms=%d frames_over_33ms=%d update_ms=%.3f cpu_pct_one_core=%.1f cpu_pct_total=%.2f "
                  "ram_ws_start=%.1f ram_ws_end=%.1f ram_ws_peak=%.1f ram_private_start=%.1f ram_private_end=%.1f "
                  "ram_private_peak=%.1f peak_particles=%d peak_voices=%d peak_projectiles=%d peak_zones=%d "
                  "peak_decals_waves=%d particles_overwritten=%lld stalls_over_100ms=%d stall_seconds=%.1f startup_ms=%.0f textures_mb=%.1f uncapped=%d quality=%d",
                  options_.benchLabel.empty() ? "-" : options_.benchLabel.c_str(), static_cast<int>(n), meanMs, 1000.0 / meanMs,
                  low1, pct(0.5), pct(0.95), pct(0.99), frameMs.back(), over16, over33, meanUpdate, cpuOneCore,
                  cpuOneCore / std::max(1, cores), peaks.memStartMB, peaks.memEndMB, peaks.memPeakMB, peaks.privateStartMB,
                  peaks.privateEndMB, peaks.privatePeakMB, peaks.particles, peaks.voices, peaks.projectiles, peaks.zones,
                  peaks.decals, session_.Effects().OverwrittenAlive(), peaks.stalls, peaks.stallSeconds, startupMs_, assets_.TextureBytes() / (1024.0 * 1024.0), (options_.benchUncapped || settings_.unlockFps) ? 1 : 0,
                  labActive_ && options_.labQuality >= 0 ? options_.labQuality : static_cast<int>(settings_.vfxQuality));
    TraceLog(LOG_INFO, "LAB PROFILE: %s", summary);
    if (options_.benchOut.empty()) return;
    if (FILE* f = std::fopen(options_.benchOut.c_str(), "a")) {
        std::fprintf(f, "%s\n", summary);
        std::fclose(f);
    }
}

void Game::HandleGlobalInput() {
    if (input_.IsPressed(Action::ToggleFullscreen)) window_.ToggleFullscreen();
    if (input_.IsPressed(Action::ToggleDebug)) settings_.showDebug = !settings_.showDebug;
}

void Game::HandleDevTools() {
#if defined(ELYMON_DEV_TOOLS)
    // Testing shortcuts, only compiled in with -DELYMON_DEV_TOOLS=ON.
    if (IsKeyPressed(KEY_F6)) session_.DevGrantResources(100);
    if (IsKeyPressed(KEY_F7)) session_.DevAddLevels(1, world_);
    if (IsKeyPressed(KEY_F8)) session_.DevAddLevels(10, world_);
    if (IsKeyPressed(KEY_F9)) session_.DevAddPetLevels(1);
    if (IsKeyPressed(KEY_F10)) session_.DevAddPetLevels(5);
    // Phase 4A biome rotation: F1 shift now, F2 reset the timer, F4 pause / resume it, F5 jump to the next layout.
    if (IsKeyPressed(KEY_F1)) session_.DevForceShift(world_);
    if (IsKeyPressed(KEY_F2)) session_.DevResetRotationTimer();
    if (IsKeyPressed(KEY_F4)) session_.DevToggleRotationPause();
    if (IsKeyPressed(KEY_F5)) session_.DevJumpRotation(world_, session_.RotationIndex() + 1);
#endif
}

void Game::Update(float dt) {
    if (galleryActive_) {
        if (gallery_.Update(dt, input_) == GalleryScene::Action::Exit) {
            galleryActive_ = false;
            states_.Reset(GameState::MainMenu);
            mainMenu_.ResetIntro();
            fade_ = 1.0f;
        }
        return;
    }
    switch (states_.Current()) {
        case GameState::Playing:
            if (!labActive_ && IsKeyPressed(KEY_B)) {
                buildMode_ = buildMode_ == BuildMode::Closed ? BuildMode::Menu : BuildMode::Closed;
                inventoryOpen_ = false;
                session_.CancelAim();
            } else if (!labActive_ && !inventoryOpen_ && IsKeyPressed(KEY_G)) {
                if (buildMode_ == BuildMode::Chest) buildMode_ = BuildMode::Closed;
                else if (buildMode_ == BuildMode::Closed && (chestId_ = session_.NearbyChest(world_)) >= 0) {
                    buildMode_ = BuildMode::Chest;
                    session_.CancelAim();
                }
            }
            if (buildMode_ != BuildMode::Closed) {
                const bool cancel = input_.IsPressed(Action::Pause) || input_.IsPressed(Action::CommandPet);
                HandleDevTools();
                UpdateGameplay(dt);
                if (cancel) buildMode_ = BuildMode::Closed;
                break;
            }
            if (input_.IsPressed(Action::Statistics) && !labActive_) {  // Tab: inventory (Phase 4C-1)
                inventoryOpen_ = !inventoryOpen_;
                if (inventoryOpen_) inventoryScreen_.Reset();
                session_.CancelAim();
            }
            if (input_.IsPressed(Action::Pause) && inventoryOpen_) {
                inventoryOpen_ = false;  // Esc closes the inventory first
                HandleDevTools();
                UpdateGameplay(dt);
                break;
            }
            if (input_.IsPressed(Action::Pause) && session_.IsAiming()) {
                session_.CancelAim();  // ESC cancels a skill indicator first
                break;
            }
            if (input_.IsPressed(Action::Pause)) {
                session_.CancelAim();
                pauseMenu_.Reset();
                states_.Push(GameState::Paused);
                break;
            }
            if (input_.IsPressed(Action::Crafting)) {
                session_.CancelAim();
                craftingMenu_.Reset();
                states_.Push(GameState::Crafting);
                break;
            }
            if (input_.IsPressed(Action::WorldMap) && !labActive_) {  // Phase 4A-2 (VFX Lab keeps M = mute)
                session_.CancelAim();
                states_.Push(GameState::WorldMap);
                break;
            }
            HandleDevTools();
            UpdateVfxLab();
            // VFX Lab: pause and slow motion apply to the whole simulation (gameplay + effects).
            UpdateGameplay(labActive_ ? (labPaused_ ? 0.0f : dt * kLabSpeeds[labSpeed_]) : dt);
            break;
        case GameState::Paused:
            if (input_.IsPressed(Action::Pause)) states_.Pop();
            break;
        case GameState::Settings:
            if (input_.IsPressed(Action::MenuBack)) states_.Pop();
            break;
        case GameState::Crafting:
            if (input_.IsPressed(Action::MenuBack) || input_.IsPressed(Action::Crafting)) states_.Pop();
            break;
        case GameState::WorldMap:
            if (input_.IsPressed(Action::MenuBack) || input_.IsPressed(Action::WorldMap)) states_.Pop();
            break;
        case GameState::Dead:
            break;  // only the Death Screen's buttons
        case GameState::MainMenu:
        case GameState::StarterSelect:
            break;
    }

    // Auto-save on world time (Pause, menus and the Death Screen stop it).
    if (states_.Current() == GameState::Playing && !labActive_ && SavingAllowed()) {
        autosaveTimer_ += dt;
        if (autosaveTimer_ >= (options_.autosaveSeconds > 0.0f ? options_.autosaveSeconds : kAutosaveSeconds)) SaveGameNow(false);
    }
    if (!states_.Contains(GameState::Playing)) UpdateMenuCamera(dt);
    if (states_.Current() == GameState::Playing) hintTimer_ = std::max(0.0f, hintTimer_ - dt);
    fade_ = std::max(0.0f, fade_ - dt * 2.5f);
}

void Game::UpdateGameplay(float dt) {
    const ui::Context ctx = MakeUIContext(dt);
    const Vector2 mouse = input_.MouseScreen();
    const bool overHud = HUD::IsOverHud(ctx, mouse, session_.HasPet()) ||
                         (inventoryOpen_ && (CheckCollisionPointRec(mouse, InventoryScreen::PanelRect(ctx)) || inventoryScreen_.Dragging()));
    const int hoveredSlot = HUD::HotbarSlotAt(ctx, mouse);
    const bool leftPressed = input_.IsPressed(Action::UseTool);

    GameSession::FrameInput frame;
    frame.move = input_.MoveVector();
    if (options_.benchWalk) {  // benchmark: walk a slow loop through the forest, the pet follows
        const float a = time_ * 0.35f;
        frame.move = {std::cos(a), std::sin(a)};
    }
    frame.aimWorld = camera_.ScreenToWorld(mouse);
    frame.useHeld = input_.IsDown(Action::UseTool) && !overHud;  // clicks on the HUD never swing
    frame.usePressed = leftPressed && !overHud;
    if (options_.holdUseFrom >= 0 && frameIndex_ >= options_.holdUseFrom && frameIndex_ < options_.holdUseTo) {
        frame.useHeld = true;
        frame.usePressed = frameIndex_ == options_.holdUseFrom;
        const Vector2 p = session_.GetPlayer().Position();
        frame.aimWorld = {p.x + 450.0f, p.y - 40.0f};
    } else if (options_.holdUseFrom >= 0 && frameIndex_ >= options_.holdUseTo && frameIndex_ < options_.holdUseTo + 120) {
        const Vector2 p = session_.GetPlayer().Position();
        frame.aimWorld = {p.x + 450.0f, p.y - 40.0f};
    }

    const Action itemKeys[HUD::kHotbarSlots] = {Action::SelectSword,     Action::SelectAxe,   Action::SelectPickaxe,
                                                Action::SelectBareHands, Action::SelectApple, Action::SelectFeeder,
                                                Action::SelectSlot7,     Action::SelectSlot8, Action::SelectSlot9};
    for (int i = 0; i < HUD::kHotbarSlots; ++i) {
        if (input_.IsPressed(itemKeys[i])) frame.selectItem = i;  // hotbar slot (keys 1-9)
    }
    if (buildMode_ == BuildMode::Closed && hoveredSlot >= 0 && leftPressed) frame.selectItem = hoveredSlot;

    // "+" buttons on the skill bar spend a Skill Point (same as Ctrl+key).
    if (leftPressed && buildMode_ == BuildMode::Closed) {
        const int plus = HUD::SkillPlusAt(ctx, mouse, session_);
        if (plus >= 0) session_.UpgradeSkill(static_cast<SkillSlot>(plus));
    }

    frame.commandPressed = input_.IsPressed(Action::CommandPet) && !overHud;
    frame.recallPressed = input_.IsPressed(Action::RecallPet);
    const Action skillKeys[kSkillSlotCount] = {Action::PetSkill1, Action::PetSkill2, Action::PetSkill3, Action::PetUltimate};
    for (int i = 0; i < kSkillSlotCount; ++i) {
        frame.skillPressed[static_cast<std::size_t>(i)] = input_.IsPressed(skillKeys[i]);
        frame.skillReleased[static_cast<std::size_t>(i)] = input_.IsReleased(skillKeys[i]);
    }
    frame.ctrlDown = input_.CtrlDown();
    frame.castMode = settings_.castWithIndicator ? CastMode::Indicator : CastMode::Instant;

    if (buildMode_ != BuildMode::Closed) {
        const Vector2 move = frame.move;
        frame = {};
        frame.cancelBowDraw = true;
        frame.aimWorld = camera_.ScreenToWorld(mouse);
        if (buildMode_ == BuildMode::Place || buildMode_ == BuildMode::Remove) frame.move = move;
        if (leftPressed && !overHud) {
            if (buildMode_ == BuildMode::Place) session_.PlaceBuilding(world_, buildKind_, BuildPoint());
            if (buildMode_ == BuildMode::Remove) {
                for (const auto& b : world_.Buildings()) {
                    if (!CheckCollisionPointRec(frame.aimWorld, BuildingSelectionRect(b, world_.BuildingSpecOf(b.kind)))) continue;
                    session_.RemoveBuilding(world_, b.id);
                    break;
                }
            }
        }
    }
    session_.Update(dt, frame, world_);
    if (buildMode_ == BuildMode::Chest && session_.NearbyChest(world_) != chestId_) buildMode_ = BuildMode::Closed;
    // --rotate-at-frame N: start a biome shift at that frame (screenshots of the transition).
    if (options_.rotateAtFrame >= 0 && frameIndex_ == options_.rotateAtFrame) session_.DevForceShift(world_);
    if (options_.dieAtFrame >= 0 && frameIndex_ == options_.dieAtFrame) session_.DevKillPlayer(true);
    if (options_.saveAtFrame >= 0 && frameIndex_ == options_.saveAtFrame) SaveGameNow(true);
    if (session_.PlayerDead() && states_.Current() == GameState::Playing) {
        // Phase 4B: the world stops under the Death Screen (simulation and world sounds).
        session_.CancelAim();
        buildMode_ = BuildMode::Closed;
        deathScreen_.Reset();
        states_.Push(GameState::Dead);
        SoundParams p;
        p.priority = SoundPriority::Ui;
        p.volume = 0.9f;
        p.pitchJitter = 0.0f;
        audio_.Play("ui/death", p);
        // Saved right after the death penalty: quitting now and loading never brings the lost items back.
        SaveGameNow(false);
    }
    camera_.Update(dt, session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
}

void Game::SyncMinimap() {
    // Phase 4A rotation: the next layout's map picture is baked on a worker thread as soon as the
    // session has prepared that layout; it is uploaded when the shift ends.
    if (session_.PreparedEcology() != nullptr && !mapJob_.valid() && mapJobIndex_ != session_.RotationIndex() + 1) {
        mapJobIndex_ = session_.RotationIndex() + 1;
        mapJob_ = std::async(std::launch::async, [terrain = &world_.GetTerrain(), bounds = world_.Bounds(), cfg = config_.world.terrain,
                                                  assignment = session_.PendingAssignment(),
                                                  trees = Minimap::TreesOf(*session_.PreparedEcology())]() {
            return Minimap::Bake(*terrain, bounds, cfg, assignment, trees);
        });
    }
    if (world_.ShiftRevision() == mapRevision_) return;
    mapRevision_ = world_.ShiftRevision();
    if (mapJob_.valid() && mapJobIndex_ == session_.RotationIndex()) {
        minimap_.Upload(mapJob_.get());
    } else {
        if (mapJob_.valid()) mapJob_.wait();
        mapJob_ = {};
        minimap_.Upload(Minimap::Bake(world_.GetTerrain(), world_.Bounds(), config_.world.terrain, world_.GetTerrain().Assignment(),
                                      Minimap::TreesOf(world_.Props())));
    }
    mapJob_ = {};
    mapJobIndex_ = -1;
}

void Game::UpdateMenuCamera(float dt) {
    // Slow drift across the forest behind the main menu.
    const float t = time_ * config_.camera.menuDriftSpeed;
    const Vector2 c = world_.SpawnPoint();
    // Phase 4A: the loop stays inside the Verdant Forest (the map is much larger than the forest).
    const float r = config_.world.terrain.verdantRadius;
    const Vector2 focus{c.x + std::cos(t) * r * 0.42f, c.y + std::sin(t * 0.73f) * r * 0.34f};
    menuCamera_.Update(dt * 0.5f, focus, world_.Bounds(), GetScreenWidth(), GetScreenHeight());
}

ui::Context Game::MakeUIContext(float dt) const {
    ui::Context ctx;
    ctx.font = &assets_.GetFont(FontRole::UI);
    ctx.titleFont = &assets_.GetFont(FontRole::Title);
    ctx.scale = window_.LayoutScale() * settings_.uiScale;
    ctx.dt = dt;
    ctx.time = time_;
    ctx.screenWidth = GetScreenWidth();
    ctx.screenHeight = GetScreenHeight();
    ctx.mouse = input_.MouseScreen();
    if (options_.uiMouseX >= 0.0f) ctx.mouse = {options_.uiMouseX, options_.uiMouseY};  // --ui-mouse (screenshots)
    ctx.mousePressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    ctx.mouseDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    return ctx;
}

RenderScene Game::MakeScene(bool inSession) const {
    RenderScene scene;
    scene.resources = &session_.Resources();
    scene.font = &assets_.GetFont(FontRole::UI);
    if (inSession) {
        scene.player = &session_.GetPlayer();
        scene.effects = &session_.Effects();
        scene.session = &session_;
        scene.item = session_.Equipment().SelectedItem();
        scene.toolTier = session_.CurrentTier();
    }
    return scene;
}

void Game::Render(float dt) {
    ui::Context ctx = MakeUIContext(dt);
    if (galleryActive_) {
        BeginDrawing();
        gallery_.Draw(ctx, worldRenderer_, time_, dt);
        CaptureScreenshotIfRequested();
        EndDrawing();
        return;
    }
    const bool inSession = states_.Contains(GameState::Playing);

    BeginDrawing();
    ClearBackground(config_.world.greenForest.outsideColor);

    worldRenderer_.Render(world_, inSession ? camera_ : menuCamera_, MakeScene(inSession), time_, dt,
                          inSession && settings_.showDebug);

    if (inSession) {
        HudInfo info;
        info.fps = GetFPS();
        info.frameMs = lastFrameMs_;
        info.showFps = settings_.showFps;
        info.debug = settings_.showDebug;
        info.showStats = states_.Current() == GameState::Playing && inventoryOpen_ &&
                         inventoryScreen_.CurrentTab() == InventoryScreen::Tab::Statistics;
        info.biome = world_.BiomeAt(session_.GetPlayer().Position());
        info.hintAlpha = Clamp(hintTimer_, 0.0f, 1.0f);
        info.propsDrawn = worldRenderer_.Stats().drawn;
        info.propsTotal = static_cast<int>(world_.Props().size());
        info.collisionTests = session_.LastCollision().tested;
        info.particles = session_.Effects().AliveParticles();
        info.depletedNodes = session_.Resources().DepletedCount();
        info.cameraZoom = camera_.Camera().zoom;
        info.rotationEnabled = session_.RotationEnabled();
        if (info.debug) {
            static const char* kPhase[3] = {"calm", "warning", "shifting"};
            static const char* kShort[6] = {"Verdant", "Tundra", "Shadow", "Dunes", "Coast", "Inferno"};
            static const char* kRegion[6] = {"centre", "N", "W", "E", "SE", "SW"};
            const BiomeAssignment& a = world_.GetTerrain().Assignment();
            info.rotationDebug[0] = TextFormat("Biome layout #%d  %s  %.0f s%s", session_.RotationIndex(),
                                               kPhase[static_cast<int>(session_.RotationPhase())], session_.SecondsToShift(),
                                               session_.RotationPaused() ? "  (paused)" : "");
            info.rotationDebug[1] = TextFormat("%s:%s %s:%s %s:%s", kRegion[0], kShort[static_cast<int>(a[0])], kRegion[1],
                                               kShort[static_cast<int>(a[1])], kRegion[2], kShort[static_cast<int>(a[2])]);
            info.rotationDebug[2] = TextFormat("%s:%s %s:%s %s:%s   pending %s", kRegion[3], kShort[static_cast<int>(a[3])], kRegion[4],
                                               kShort[static_cast<int>(a[4])], kRegion[5], kShort[static_cast<int>(a[5])],
                                               world_.Settled() ? "0" : "yes");
        }
        hud_.Draw(ctx, session_, info);
        if (inventoryOpen_ && states_.Current() == GameState::Playing) {
            const InventoryScreen::Request r = inventoryScreen_.Draw(ctx, input_, session_);
            switch (r.kind) {
                case InventoryScreen::Request::Kind::Move: session_.InventoryMove(r.from, r.to); break;
                case InventoryScreen::Request::Kind::QuickMove: session_.InventoryQuickMove(r.from); break;
                case InventoryScreen::Request::Kind::Split: session_.InventorySplit(r.from); break;
                case InventoryScreen::Request::Kind::Sort: session_.InventorySort(); break;
                case InventoryScreen::Request::Kind::Close: inventoryOpen_ = false; break;
                case InventoryScreen::Request::Kind::None: break;
            }
        }
        if (!labActive_) {
            // Under the resources panel, the FPS badge and the region badge (HUD right column).
            const float W = static_cast<float>(GetScreenWidth());
            const float top = ctx.S(18.0f + 210.0f + 10.0f) + (settings_.showFps ? ctx.S(44.0f) : 0.0f) + ctx.S(36.0f + 18.0f) +
                              (session_.RotationEnabled() ? ctx.S(42.0f) : 0.0f);
            SyncMinimap();
            const float size = ctx.S(178.0f);
            Minimap::Markers m;
            m.player = session_.GetPlayer().Position();
            m.playerFacing = session_.GetPlayer().Facing();
            m.hasPet = session_.HasPet() && !session_.ActivePet().IsKnockedOut();
            if (m.hasPet) m.pet = session_.ActivePet().position;
            m.camp = world_.SpawnPoint();
            m.hasTraining = world_.HasTrainingGround();
            m.training = world_.TrainingCenter();
            minimap_.Draw(ctx, {W - ctx.S(24.0f) - size, top, size, size}, m, 3200.0f);
        }
        if (labActive_) DrawVfxLabOverlay(ctx);
        else if (states_.Current() == GameState::Playing) DrawBuildingUI(ctx);
    }

    switch (states_.Current()) {
        case GameState::MainMenu: {
            const MainMenu::Action action = mainMenu_.Draw(ctx, input_, SavingAllowed() && saves_.HasSave());
            if (action == MainMenu::Action::NewGame) pending_ = Command::NewGame;
            if (action == MainMenu::Action::Continue) pending_ = Command::Continue;
            if (action == MainMenu::Action::Settings) pending_ = Command::OpenSettings;
            if (action == MainMenu::Action::Exit) pending_ = Command::Quit;
            break;
        }
        case GameState::StarterSelect: {
            const StarterSelect::Action action = starterSelect_.Draw(ctx, input_);
            if (action == StarterSelect::Action::Confirm) pending_ = Command::StartRun;
            if (action == StarterSelect::Action::Back) pending_ = Command::CloseOverlay;
            break;
        }
        case GameState::Paused: {
            const PauseMenu::Action action = pauseMenu_.Draw(ctx, input_, SavingAllowed());
            if (action == PauseMenu::Action::Resume) pending_ = Command::CloseOverlay;
            if (action == PauseMenu::Action::Crafting) pending_ = Command::OpenCrafting;
            if (action == PauseMenu::Action::Settings) pending_ = Command::OpenSettings;
            if (action == PauseMenu::Action::Save) pending_ = Command::SaveGame;
            if (action == PauseMenu::Action::SaveAndMenu) pending_ = SavingAllowed() ? Command::SaveAndMenu : Command::ToMainMenu;
            break;
        }
        case GameState::Settings: {
            if (!inSession) ui::DimScreen(ctx, 0.35f);
            const bool wasUnlocked = settings_.unlockFps;
            const SettingsMenu::Action action = settingsMenu_.Draw(ctx, input_, settings_, window_.IsFullscreen());
            if (wasUnlocked != settings_.unlockFps) {
                ApplyFrameLimit();
                SaveSettingsNow();
            }
            if (action == SettingsMenu::Action::Back) pending_ = Command::CloseOverlay;
            if (action == SettingsMenu::Action::ToggleFullscreen) pending_ = Command::ToggleFullscreen;
            break;
        }
        case GameState::Crafting: {
            const CraftingMenu::Result result = craftingMenu_.Draw(ctx, input_, session_);
            if (result.kind == CraftingMenu::Result::Kind::Close) pending_ = Command::CloseOverlay;
            if (result.kind == CraftingMenu::Result::Kind::Craft) {
                pending_ = Command::Craft;
                pendingTool_ = result.tool;
                pendingItem_ = result.item;
            }
            break;
        }
        case GameState::WorldMap: {
            Minimap::Markers m;
            m.player = session_.GetPlayer().Position();
            m.playerFacing = session_.GetPlayer().Facing();
            m.hasPet = session_.HasPet() && !session_.ActivePet().IsKnockedOut();
            if (m.hasPet) m.pet = session_.ActivePet().position;
            m.camp = world_.SpawnPoint();
            m.hasTraining = world_.HasTrainingGround();
            m.training = world_.TrainingCenter();
            minimap_.UpdateFog(session_.Explored(), session_.ExploredColumns(), session_.ExploredRevision());
            if (minimap_.DrawWorldMap(ctx, world_, session_, m)) pending_ = Command::CloseOverlay;
            break;
        }
        case GameState::Dead: {
            const DeathScreen::Action action = deathScreen_.Draw(ctx, input_, session_, SavingAllowed());
            if (action == DeathScreen::Action::Respawn) pending_ = Command::Respawn;
            if (action == DeathScreen::Action::SaveAndQuit) pending_ = Command::SaveAndMenu;
            break;
        }
        case GameState::Playing:
            break;
    }

    ui::DrawTooltip(ctx);
    if (fade_ > 0.0f) ui::DimScreen(ctx, fade_);
    CaptureScreenshotIfRequested();
    EndDrawing();

    const int cursor = ctx.wantsHandCursor ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT;
    if (cursor != lastCursor_) {
        SetMouseCursor(cursor);
        lastCursor_ = cursor;
    }
}

void Game::ExecuteCommand() {
    const Command command = std::exchange(pending_, Command::None);
    if (command != Command::None && command != Command::Craft) audio_.Play(SoundId::UiClick, 0.6f, 0.0f);
    switch (command) {
        case Command::None: break;
        case Command::NewGame:
            if (pets_.Starters().empty()) {
                StartNewGame({}, {});  // data missing: play without a pet rather than blocking the game
            } else {
                starterSelect_.Reset();
                states_.Push(GameState::StarterSelect);
            }
            break;
        case Command::StartRun: StartNewGame(starterSelect_.SelectedPetId(), starterSelect_.PlayerName()); break;
        case Command::OpenSettings:
            settingsMenu_.Reset();
            states_.Push(GameState::Settings);
            break;
        case Command::OpenCrafting:
            craftingMenu_.Reset();
            states_.Push(GameState::Crafting);
            break;
        case Command::CloseOverlay:
            if (states_.Current() == GameState::Settings) SaveSettingsNow();  // keep choices after quitting
            states_.Pop();
            break;
        case Command::Craft:
            if (pendingItem_ != ItemId::None) session_.CraftItem(pendingItem_);
            else session_.Craft(pendingTool_);
            break;
        case Command::ToMainMenu:
            session_.SilenceWorld();  // zones of the abandoned run must not keep sounding
            inventoryOpen_ = false;
            states_.Reset(GameState::MainMenu);
            mainMenu_.ResetIntro();
            fade_ = 1.0f;
            break;
        case Command::Respawn: {
            session_.Respawn(world_);
            if (states_.Current() == GameState::Dead) states_.Pop();
            camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
            fade_ = 0.8f;
            SoundParams p;
            p.priority = SoundPriority::Ui;
            p.volume = 0.8f;
            audio_.Play("ui/respawn", p);
            break;
        }
        case Command::SaveGame: SaveGameNow(true); break;
        case Command::SaveAndMenu:
            if (!SaveGameNow(true)) break;  // a failed save keeps the player in the run (message shown)
            session_.SilenceWorld();
            inventoryOpen_ = false;
            buildMode_ = BuildMode::Closed;
            states_.Reset(GameState::MainMenu);
            mainMenu_.ResetIntro();
            fade_ = 1.0f;
            break;
        case Command::Continue: ContinueGame(); break;
        case Command::ToggleFullscreen: window_.ToggleFullscreen(); break;
        case Command::Quit: quit_ = true; break;
    }
}

void Game::StartNewGame(const std::string& petId, const std::string& playerName) {
    inventoryOpen_ = false;
    buildMode_ = BuildMode::Closed;
    // A fresh run starts at the Green Forest spawn with bare hands, a free Apple
    // Crossbow and the chosen starter pet at Level 1 (Phase 3).
    session_.StartNewRun(world_, petId, playerName);
    camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
    hintTimer_ = config_.ui.controlsHintSeconds;
    fade_ = 1.0f;
    states_.Reset(GameState::Playing);
    autosaveTimer_ = 0.0f;
    SaveGameNow(false);  // the new run replaces the old save at once (the old one stays as the backup)
}

// ---------------------------------------------------------------------------------------------
// Demo Save System (docs/SAVE_SYSTEM.md): one slot, auto-save every 60 s of play, Save Game and
// Save & Return to Menu (Pause, Death Screen), Continue (Main Menu), a save right after death.
// ---------------------------------------------------------------------------------------------
bool Game::SavingAllowed() const {
    if (labActive_ || galleryActive_) return false;
    if (!options_.saveDir.empty()) return true;  // test runs with their own folder
    // Dev / automatic runs are throw-away: they never overwrite the player's save.
    const bool devRun = !options_.quickstartPet.empty() || options_.vfxLab || !options_.screenshotPath.empty() ||
                        options_.benchFrames > 0 || options_.benchSeconds > 0.0f;
    return !devRun;
}

bool Game::SaveGameNow(bool announce) {
    if (!SavingAllowed() || !states_.Contains(GameState::Playing)) return false;
    autosaveTimer_ = 0.0f;
    std::string error;
    const bool ok = saves_.Write(session_.CaptureSave(world_), &error);
    if (ok) {
        TraceLog(LOG_INFO, "SAVE: game saved to '%s'", saves_.SavePath().u8string().c_str());
        if (announce) session_.Notifications().Push("Game saved.", Color{170, 230, 160, 255}, 2.5f);
    } else {
        TraceLog(LOG_WARNING, "SAVE: failed - %s", error.c_str());
        session_.Notifications().Push("Save failed: " + error, Color{255, 150, 120, 255}, 6.0f);
    }
    return ok;
}

bool Game::ApplyLoadedSave(const nlohmann::json& data, std::string* error) {
    const std::uint32_t seed = GameSession::SavedWorldSeed(data);
    if (seed == 0u) {
        if (error != nullptr) *error = "the save has no world seed";
        return false;
    }
    if (seed != world_.Config().seed) {
        // The world comes from its seed: rebuild it (terrain, props, minimap) before the run is restored.
        TraceLog(LOG_INFO, "SAVE: world seed %u differs from %u, regenerating", seed, world_.Config().seed);
        config_.world.seed = seed;
        world_.Generate(config_.world);
        session_.Init(config_, equipmentConfig_, &pets_, world_, &audio_);
        worldRenderer_.InitTerrain(world_, config_.world.terrain);
        minimap_.Init(world_, config_.world.terrain);
        mapRevision_ = world_.ShiftRevision();
    }
    return session_.RestoreSave(data, world_, error);
}

void Game::ContinueGame() {
    if (!SavingAllowed()) return;
    SaveManager::LoadResult result = saves_.Load();
    if (!result.Loaded()) {
        TraceLog(LOG_WARNING, "SAVE: %s", result.message.c_str());
        mainMenu_.SetNotice(result.message);
        return;
    }
    std::string error;
    if (!ApplyLoadedSave(result.data, &error)) {
        // The file was intact but its contents could not be used: try the backup once.
        TraceLog(LOG_WARNING, "SAVE: could not apply the save (%s)", error.c_str());
        SaveManager::LoadResult backup;
        if (result.status == SaveManager::LoadStatus::Ok) backup = saves_.LoadBackup();
        std::string backupError;
        if (!backup.Loaded() || !ApplyLoadedSave(backup.data, &backupError)) {
            mainMenu_.SetNotice("The saved game could not be loaded: " + error);
            session_.StartNewRun(world_);  // nothing half-loaded stays behind the menu
            return;
        }
        result.message = "The save could not be used. The last good backup was loaded.";
    }
    EnterLoadedRun();
    TraceLog(LOG_INFO, "SAVE: game loaded from '%s'", saves_.Directory().u8string().c_str());
    if (!result.message.empty()) session_.Notifications().Push(result.message, Color{255, 196, 110, 255}, 7.0f);
    else session_.Notifications().Push("Welcome back!", Color{170, 230, 160, 255}, 3.0f);
}

void Game::EnterLoadedRun() {
    inventoryOpen_ = false;
    buildMode_ = BuildMode::Closed;
    autosaveTimer_ = 0.0f;
    hintTimer_ = 0.0f;
    camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
    fade_ = 1.0f;
    states_.Reset(GameState::Playing);
    if (session_.PlayerDead()) {
        // Saved on the Death Screen: the penalty is already applied; only Respawn (or leave) remains.
        deathScreen_.Reset();
        states_.Push(GameState::Dead);
    }
}

void Game::DrawVfxLabOverlay(ui::Context& ctx) {
    const Pet& pet = session_.ActivePet();
    if (!pet.Valid()) return;

    // H: real gameplay ranges / areas of the pet's skills (same numbers the game uses).
    if (labOverlay_) {
        const Camera2D cam = camera_.RenderCamera();
        const Vector2 at = GetWorldToScreen2D(pet.position, cam);
        const Color colors[4] = {Color{120, 220, 255, 255}, Color{150, 255, 140, 255}, Color{255, 200, 90, 255},
                                 Color{255, 110, 200, 255}};
        float labelY = at.y - ctx.S(150.0f);
        for (int i = 0; i < kSkillSlotCount; ++i) {
            const SkillSlot slot = static_cast<SkillSlot>(i);
            const SkillData* s = session_.Skills().Skill(pet, slot);
            if (s == nullptr) continue;
            const int r = std::max(0, pet.SkillRank(slot) - 1);
            const float range = s->Get("range", r, 0.0f);
            float area = s->Get("radius", r, 0.0f);
            if (area <= 0.0f) area = s->Get("explodeRadius", r, 0.0f);
            if (area <= 0.0f && s->Has("dashDistance")) area = s->Get("dashDistance", r, 0.0f);
            const Color c = colors[i];
            if (range > 0.0f) DrawRing(at, range * cam.zoom - 1.5f, range * cam.zoom, 0.0f, 360.0f, 96, gfx::WithAlpha(c, 0.55f));
            if (area > 0.0f && !s->Has("range")) {
                DrawRing(at, area * cam.zoom - 2.5f, area * cam.zoom, 0.0f, 360.0f, 96, gfx::WithAlpha(c, 0.8f));
            }
            char text[128];
            std::snprintf(text, sizeof(text), "%s %s  range %d  area %d%s", SkillSlotKey(slot), s->name.c_str(),
                          static_cast<int>(range), static_cast<int>(area),
                          s->Has("angle") ? (std::string("  cone ") + std::to_string(static_cast<int>(s->Get("angle", r)))).c_str() : "");
            ui::DrawTextOutlined(*ctx.font, text, {at.x + ctx.S(80.0f), labelY}, ctx.S(16.0f), c, ui::theme::kOutline,
                                 ctx.S(1.5f));
            labelY += ctx.S(22.0f);
        }
    }

    // Info panel, top centre.
    const EffectsSystem& fx = session_.Effects();
    char line1[192];
    std::snprintf(line1, sizeof(line1), "VFX LAB  -  %s (Lv %d, Base form)   %s%s   VFX %s   particles %d/%d   voices %d   %d FPS",
                  pet.Data()->name.c_str(), pet.Level(), labPaused_ ? "PAUSED " : "",
                  labSpeed_ == 0 ? "1x" : (labSpeed_ == 1 ? "0.5x" : "0.25x"), VfxQualityName(static_cast<VfxQuality>(fx.Quality())),
                  fx.AliveParticles(), fx.Capacity(), audio_.ActiveVoices(), GetFPS());
    const char* line2 =
        "[ ] pet   Q/E/F/R skills   RMB basic   J replay   X petrify   Y freeze   V demo   "
        "T speed   P pause   M mute   H ranges   ESC menu";
    const float w = std::max(ui::MeasureText(*ctx.font, line1, ctx.S(18.0f)).x, ui::MeasureText(*ctx.font, line2, ctx.S(15.0f)).x) +
                    ctx.S(36.0f);
    const Rectangle panel{static_cast<float>(ctx.screenWidth) * 0.5f - w * 0.5f, ctx.S(12.0f), w, ctx.S(62.0f)};
    ui::DrawPanel(panel, ctx.S(12.0f), ctx.S(2.0f), Color{14, 16, 22, 225}, ui::theme::kBorder);
    ui::DrawTextOutlined(*ctx.font, line1, {panel.x + ctx.S(18.0f), panel.y + ctx.S(8.0f)}, ctx.S(18.0f), ui::theme::kGold,
                         ui::theme::kOutline, ctx.S(1.5f));
    ui::DrawTextOutlined(*ctx.font, line2, {panel.x + ctx.S(18.0f), panel.y + ctx.S(35.0f)}, ctx.S(15.0f),
                         audio_.Muted() ? ui::theme::kBad : ui::theme::kTextMuted, ui::theme::kOutline, ctx.S(1.0f));
}

}  // namespace elymon
