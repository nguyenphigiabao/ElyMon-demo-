#include "core/Game.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/MathUtils.h"
#include "core/Paths.h"
#include "gfx/PetArt.h"
#include "gfx/PetRig.h"
#include "gfx/ProceduralArt.h"
#include "gfx/Shapes.h"
#include "gfx/SkillIcons.h"
#include "systems/SkillAudio.h"
#include "rlgl.h"

namespace elymon {

using namespace elymon::math;

namespace {
EquipmentConfig LoadEquipment() {
    EquipmentConfig equipment = EquipmentConfig::Defaults();
    LoadEquipmentConfig(Paths::Data("equipment.json"), equipment);
    return equipment;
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
      window_(config_.window),
      assets_(Paths::Assets()) {
    DrawLoadingFrame();

    settings_.showFps = config_.ui.showFps;
    settings_.uiScale = config_.ui.baseScale;
    LoadSettings(Paths::Saves("settings.json"), settings_);  // saved choices override the defaults
    if (settings_.fullscreen != window_.IsFullscreen()) window_.ToggleFullscreen();

    RegisterProceduralArt(assets_, config_.world.greenForest, equipmentConfig_);
    RegisterSkillIcons(assets_, pets_, Paths::Assets());  // before RegisterPetArt: SVG icons win
    RegisterPetArt(assets_, pets_);
    RegisterPetRigs(assets_, Paths::Assets());
    assets_.LoadFonts();
    assets_.LoadAllSprites();
    audio_.Init(Paths::Assets(), settings_.masterVolume);
    RegisterSkillSounds(audio_);
    audio_.LoadBank();
    audio_.SetVolumes(settings_.masterVolume, settings_.sfxVolume, settings_.musicVolume);

    world_.Generate(config_.world);
    session_.Init(config_, equipmentConfig_, &pets_, world_, &audio_);
    worldRenderer_.Init(assets_, config_.world.greenForest);
    for (const auto& [petId, variant] : options_.petVariants) worldRenderer_.SetPetVariant(petId, variant);
    hud_.Init(assets_);
    craftingMenu_.Init(assets_);
    starterSelect_.Init(assets_, pets_);

    camera_.Init(config_.camera, world_.SpawnPoint());
    menuCamera_.Init(config_.camera, world_.SpawnPoint());
    menuCamera_.SnapTo(world_.SpawnPoint(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
    mainMenu_.ResetIntro();

    gallery_.Init(assets_, pets_, config_, equipmentConfig_);
    gallery_.SetView(options_.galleryPage, options_.galleryZoom, {options_.galleryPanX, options_.galleryPanY});
    gallery_.SetForcedExpression(options_.galleryExpression);
    gallery_.SetIconPet(options_.galleryPet);
    gallery_.SetIconsGray(options_.galleryGray);
    galleryActive_ = options_.gallery;
    if (options_.starterSelect && !galleryActive_) {
        starterSelect_.Reset();
        states_.Push(GameState::StarterSelect);
    }
    if (!options_.quickstartPet.empty() && !galleryActive_) {
        StartNewGame(options_.quickstartPet, config_.player.defaultName);
        fade_ = 0.0f;
        if (options_.hudDemo > 0) SetUpHudDemo();
    }
    if (options_.vfxLab && !galleryActive_) SetUpVfxLab(options_.vfxLabPet);
    if (options_.openSettings && !galleryActive_) {
        settingsMenu_.Reset();
        states_.Push(GameState::Settings);
    }
}

void Game::SaveSettingsNow() {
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
    const bool castNow = !options_.labCastKeys.empty() && options_.labCastFrame >= 0 &&
                         (frameIndex_ == options_.labCastFrame ||
                          (options_.labCastEvery > 0 && frameIndex_ > options_.labCastFrame &&
                           (frameIndex_ - options_.labCastFrame) % options_.labCastEvery == 0));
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
    std::vector<float> labFrameMs;
    int peakParticles = 0, peakVoices = 0;
    while (!quit_ && !WindowShouldClose()) {
        const float rawDt = GetFrameTime();
        const float dt = std::min(rawDt, config_.window.maxFrameTime);
        lastFrameMs_ = rawDt * 1000.0f;
        time_ += dt;
        ++frameIndex_;

        input_.Update();
        HandleGlobalInput();
        Update(dt);

        // Presentation-only systems: mixer volumes, VFX quality, screen shake (visual only).
        audio_.SetVolumes(settings_.masterVolume, settings_.sfxVolume, settings_.musicVolume);
        audio_.SetListener(camera_.Camera().target);
        audio_.Update(dt);
        session_.SetVfxQuality(labActive_ && options_.labQuality >= 0 ? options_.labQuality : static_cast<int>(settings_.vfxQuality));
        if (labActive_ && options_.labProfile && frameIndex_ > 120) {
            labFrameMs.push_back(rawDt * 1000.0f);
            peakParticles = std::max(peakParticles, session_.Effects().AliveParticles());
            peakVoices = std::max(peakVoices, audio_.ActiveVoices());
        }
        camera_.SetShake(settings_.screenShake, settings_.shakeIntensity);
        camera_.AddTrauma(session_.TakeShakeTrauma());
        camera_.UpdateShake(labPaused_ ? 0.0f : dt);

        Render(dt);
        ExecuteCommand();
    }
    if (!labFrameMs.empty()) {
        float total = 0.0f;
        for (float ms : labFrameMs) total += ms;
        std::sort(labFrameMs.begin(), labFrameMs.end());
        TraceLog(LOG_INFO, "LAB PROFILE: %d frames, mean %.2f ms (%.1f FPS), p95 %.2f ms, max %.2f ms, peak particles %d, voices %d",
                 static_cast<int>(labFrameMs.size()), total / labFrameMs.size(), 1000.0f * labFrameMs.size() / total,
                 labFrameMs[static_cast<std::size_t>((labFrameMs.size() - 1) * 0.95f)], labFrameMs.back(), peakParticles, peakVoices);
    }
    SaveSettingsNow();
    return 0;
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
        case GameState::MainMenu:
        case GameState::StarterSelect:
            break;
    }

    if (!states_.Contains(GameState::Playing)) UpdateMenuCamera(dt);
    if (states_.Current() == GameState::Playing) hintTimer_ = std::max(0.0f, hintTimer_ - dt);
    fade_ = std::max(0.0f, fade_ - dt * 2.5f);
}

void Game::UpdateGameplay(float dt) {
    const ui::Context ctx = MakeUIContext(dt);
    const Vector2 mouse = input_.MouseScreen();
    const bool overHud = HUD::IsOverHud(ctx, mouse, session_.HasPet());
    const int hoveredSlot = HUD::HotbarSlotAt(ctx, mouse);
    const bool leftPressed = input_.IsPressed(Action::UseTool);

    GameSession::FrameInput frame;
    frame.move = input_.MoveVector();
    frame.aimWorld = camera_.ScreenToWorld(mouse);
    frame.useHeld = input_.IsDown(Action::UseTool) && !overHud;  // clicks on the HUD never swing
    frame.usePressed = leftPressed && !overHud;

    const Action itemKeys[HUD::kHotbarSlots] = {Action::SelectSword,     Action::SelectAxe,   Action::SelectPickaxe,
                                                Action::SelectBareHands, Action::SelectApple, Action::SelectFeeder};
    for (int i = 0; i < HUD::kHotbarSlots; ++i) {
        if (input_.IsPressed(itemKeys[i])) frame.selectItem = i;  // slot index == HeldItem index
    }
    if (hoveredSlot >= 0 && leftPressed) frame.selectItem = hoveredSlot;

    // "+" buttons on the skill bar spend a Skill Point (same as Ctrl+key).
    if (leftPressed) {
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

    session_.Update(dt, frame, world_);
    camera_.Update(dt, session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
}

void Game::UpdateMenuCamera(float dt) {
    // Slow drift across the forest behind the main menu.
    const float t = time_ * config_.camera.menuDriftSpeed;
    const Vector2 c = world_.SpawnPoint();
    const Vector2 focus{c.x + std::cos(t) * config_.world.width * 0.28f,
                        c.y + std::sin(t * 0.73f) * config_.world.height * 0.22f};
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
        info.showStats = states_.Current() == GameState::Playing && input_.IsDown(Action::Statistics);
        info.biome = world_.BiomeAt(session_.GetPlayer().Position());
        info.hintAlpha = Clamp(hintTimer_, 0.0f, 1.0f);
        info.propsDrawn = worldRenderer_.Stats().drawn;
        info.propsTotal = static_cast<int>(world_.Props().size());
        info.collisionTests = session_.LastCollision().tested;
        info.particles = session_.Effects().AliveParticles();
        info.depletedNodes = session_.Resources().DepletedCount();
        info.cameraZoom = camera_.Camera().zoom;
        hud_.Draw(ctx, session_, info);
        if (labActive_) DrawVfxLabOverlay(ctx);
    }

    switch (states_.Current()) {
        case GameState::MainMenu: {
            const MainMenu::Action action = mainMenu_.Draw(ctx, input_, /*hasSaveGame=*/false);
            if (action == MainMenu::Action::NewGame) pending_ = Command::NewGame;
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
            const PauseMenu::Action action = pauseMenu_.Draw(ctx, input_);
            if (action == PauseMenu::Action::Resume) pending_ = Command::CloseOverlay;
            if (action == PauseMenu::Action::Crafting) pending_ = Command::OpenCrafting;
            if (action == PauseMenu::Action::Settings) pending_ = Command::OpenSettings;
            if (action == PauseMenu::Action::MainMenu) pending_ = Command::ToMainMenu;
            break;
        }
        case GameState::Settings: {
            if (!inSession) ui::DimScreen(ctx, 0.35f);
            const SettingsMenu::Action action = settingsMenu_.Draw(ctx, input_, settings_, window_.IsFullscreen());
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
            }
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
        case Command::Craft: session_.Craft(pendingTool_); break;
        case Command::ToMainMenu:
            states_.Reset(GameState::MainMenu);
            mainMenu_.ResetIntro();
            fade_ = 1.0f;
            break;
        case Command::ToggleFullscreen: window_.ToggleFullscreen(); break;
        case Command::Quit: quit_ = true; break;
    }
}

void Game::StartNewGame(const std::string& petId, const std::string& playerName) {
    // A fresh run starts at the Green Forest spawn with bare hands, a free Apple
    // Crossbow and the chosen starter pet at Level 1 (Phase 3).
    session_.StartNewRun(world_, petId, playerName);
    camera_.SnapTo(session_.GetPlayer().Position(), world_.Bounds(), GetScreenWidth(), GetScreenHeight());
    hintTimer_ = config_.ui.controlsHintSeconds;
    fade_ = 1.0f;
    states_.Reset(GameState::Playing);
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
