# ELYMON

**Explore. Survive. Evolve.**

ELYMON is a 2D top-down survival RPG developed with C++ and Raylib, inspired by Taming.io. Set in a dynamic world where biomes periodically shift, players can explore diverse environments, gather resources, encounter wildlife, build their own bases, and grow alongside powerful elemental companions.

Each companion features unique abilities, progression mechanics, custom animations, and distinctive visual and sound effects. With its handcrafted cartoon-style graphics, evolving environments, and survival mechanics, ELYMON aims to deliver an immersive, relaxing, yet challenging gameplay experience where every adventure feels different.

ELYMON is currently in active development as an independent game project, with more features, creatures, boss encounters, and elemental evolution mechanics planned for future updates.

Built with **C++17 + raylib + CMake** for Windows.
Official design documentation: [`GAME_DESIGN.md`](GAME_DESIGN.md). Development progress: [`DEVELOPMENT.md`](DEVELOPMENT.md).

> Current status: Phases 1–3 are implemented. **Phase 3.5 — Visual Overhaul**, Round 4 (VFX, SFX, and Ultimates for all 6 pets) has passed D1–D7 and is awaiting the project's final QA approval. Detailed progress: [`docs/PROGRESS.md`](docs/PROGRESS.md). QA and performance: [`docs/D7_QA_REPORT.md`](docs/D7_QA_REPORT.md), [`docs/PERFORMANCE_BENCHMARK.md`](docs/PERFORMANCE_BENCHMARK.md).

---

## 1. Screenshots
Menu Screen:
<tr>
   <td align="center"><img src="https://i.postimg.cc/Gh6Kqnst/Elymondemo1.png" width="1766" height="989" alt="2DGAME" />
</tr>
Picking your pets:
<tr>
   <td align="center"><img src="https://i.postimg.cc/Pf9RJRQY/Elymondemo2.png" width="1766" height="989" alt="2DGAME" />
</tr>
Gameplay:
<tr>
   <td align="center"><img src="https://i.postimg.cc/x1R5vxMP/Elymondem3.png" width="1766" height="989" alt="2DGAME" />
</tr>
## 2. Download And Play (Step by step)

-Step 1: Download the .ZIP file

<tr>
   <td align="center"><img src="https://i.postimg.cc/NMMNb5XB/guide1.png" width="589" height="521" alt="Tutor" />
</tr>

-Step 2: Extract the .ZIP file

<tr>
   <td align="center"><img src="https://i.postimg.cc/fLLH5JdM/guide2.png" width="636" height="501" alt="Tutor" />
</tr>

-Step 3: Find the "ELYMON-v0.4.0-alpha-Windows-x64" game folder

<tr>
   <td align="center"><img src="https://i.postimg.cc/LXXyvnPR/guide3.png" width="738" height="380" alt="Tutor" />
</tr>

-Step 4: Open the .exe game file and enjoy the gameplay 🎉🎉

<tr>
   <td align="center"><img src="https://i.postimg.cc/500Pp6zd/guide4.png" width="801" height="349" alt="Tuto" />
</tr>

In PowerShell, from the project directory:

```powershell
cmake --preset mingw-release          # configure (creates build\release)
cmake --build --preset release        # build
.\build\release\ELYMON.exe            # run the game
ctest --preset release                # run unit tests
```

For a Debug build, replace `release` with `debug` (`cmake --preset mingw-debug`, `cmake --build --preset debug`, `.\build\debug\ELYMON.exe`).

The game finds the `data/` and `assets/` directories by walking upward from the `.exe` location, so running directly from `build\...` still uses the correct project files. Edit `data/balance.json` and restart the game to see changes without rebuilding.

### Visual Studio Code

1. Install the **C/C++** and **CMake Tools** extensions.
2. Open the project directory → `Ctrl+Shift+P` → **CMake: Select Configure Preset** → choose *Windows MinGW - Release* (or Debug).
3. Click **Build** in the status bar, then click **Run** (▶) to launch `ELYMON`.

### Package the game for another computer

```powershell
cmake --install build\release --prefix dist
```

The `dist\` directory will contain `ELYMON.exe`, `data\`, and `assets\`. When raylib is used as an MSYS2 DLL, the DLL is copied next to the `.exe` after the build.

## 3. Controls

| Key | Function |
|---|---|
| W A S D | Move (diagonal movement is not faster than straight movement) |
| Mouse | The character faces the mouse direction |
| Left mouse button | Use the held item: hold to gather with a tool, click to eat an Apple or fire the Apple Crossbow |
| 1 – 6 | Select Sword / Axe / Pickaxe / Hands / Apple / Feeder (or click a hotbar slot) |
| Right mouse button | Command the pet: click the ground to move there, click a target to attack. Cancels skill aiming |
| Space | Call the pet back to follow you |
| Q / E / F | Pet skills. In *Indicator* mode, hold to aim and release to cast. In *Instant* mode, cast immediately toward the cursor |
| R | Ultimate. Learn it with Skill Points from Level 10 (rank 2 at Lv 25, rank 3 at Lv 40). Base form can use it. It charges for 0.35 s before activating. All 6 pets have an R: Inferno (Red Fox), Glacial Bloom (Snowy Owl), Tidal Surge (Otter), Earthen Rupture (Pangolin), Thunderstorm (Cheetah), Petrifying Venom (Cobra) |
| Ctrl + Q/E/F/R | Spend Skill Points to learn or upgrade a skill (or click the **+** button on the skill bar) |
| C | Open/close Crafting |
| TAB (hold) | Player and pet statistics panel |
| ESC | Cancel skill aiming. Otherwise pause the game (Resume / Crafting / Settings / Main Menu) |
| F11 or Alt+Enter | Toggle fullscreen |
| F3 | Debug panel: position, drawn object count, particle count, and collision circles |
| W/S or ↑/↓, A/D or ←/→, Enter | Navigate menus with the keyboard |

Change the skill casting mode in **Settings → Skill Casting** (Indicator / Instant).

**Quick start:** New Game → choose a starter pet and enter a name. Press **Ctrl+Q** to learn skill Q (Skill Points are not awarded automatically). Walk right to the **Training Ground** to test the pet. Right-click a dummy to make the pet attack, then use Q. Punch logs or tree trunks to collect Wood. Trees sometimes drop an **Apple**. Press 5 to eat an Apple and restore 15 HP. Press 6 to fire an Apple at the pet (+15 HP, +25 EXP). Pets receive Skill Points at Levels 1, 3, 5, 7, 10… With 30 Wood, press C to craft a Wooden Axe. Tools automatically upgrade to Stone at Level 10, Iron at 20, Golden at 30, and Diamond at 50.

The P (Pet Collection) and M (World Map) keys are already registered in `InputManager` and will become active when their respective phases are implemented.

### Development-only test keys

Build with `-DELYMON_DEV_TOOLS=ON` to enable: **F6** +100 Wood/Stone/Apples, **F7** +1 Player level, **F8** +10 Player levels, **F9** +1 pet level, **F10** +5 pet levels. These keys help test tool tiers, Skill Points, and E/F skills. Regular builds do not include them.

```powershell
cmake --preset mingw-debug -DELYMON_DEV_TOOLS=ON
cmake --build --preset debug
```

Performance measurement (D7): `bash tools/bench_d7.sh "Claude outputs/<folder>" 15` runs scenarios A–F with the Release build. `python tools/bench_table.py <folder> [<later folder>]` prints a comparison table. `--shot` and `--bench-*` runs do not write to `saves/settings.json`. Details: [`docs/PERFORMANCE_BENCHMARK.md`](docs/PERFORMANCE_BENCHMARK.md).

## 4. Project structure

```text
ELYMON/
├── CMakeLists.txt, CMakePresets.json
├── data/balance.json        # window, camera, player, world, EXP/levels, resources, UI
├── data/equipment.json      # tiers, crafting recipes, damage, and gathering for each tool
├── data/pets.json           # 6 starter pets: Level 1 and Mythical stats, Basic Attack, Passive, Q/E/F/R
├── data/skills.json         # 36 skills (6 pets × Basic/Passive/Q/E/F/R): behavior, aiming, rank stats
├── assets/                  # optional PNG/audio/font overrides (see section 5)
├── include/ + src/
│   ├── core/      Game, GameSession, GameWindow, InputManager, AssetManager, GameStateManager, Config, Paths
│   ├── entities/  Player (stats, EXP, inventory, tool swing timing), Pet (one class for every pet)
│   ├── data/      PetDatabase (reads pets.json and skills.json)
│   ├── combat/    StatusEffects (15 effects), HitPayload
│   ├── systems/   EquipmentSystem, ResourceSystem, EffectsSystem, Notifications, AudioSystem,
│   │              SkillSystem, PetController (FSM), CombatSystem (projectiles, ground zones), UnitSystem (Training Ground)
│   ├── world/     World, SpatialGrid, CollisionSystem, CameraController, Biome
│   ├── render/    WorldRenderer, CombatRenderer, SpriteDraw
│   ├── gfx/       ProceduralArt, PetArt, Shapes, Palette (vector graphics drawn in code)
│   └── ui/        UI toolkit, MainMenu, StarterSelect, HUD, PauseMenu, SettingsMenu, CraftingMenu
├── tests/test_main.cpp      # unit tests (no window required)
└── saves/                   # save files (Phase 8)
```

Gameplay logic (`entities/`, `world/`, `systems/`, `combat/`) does not call drawing functions. Rendering lives in `render/` and `ui/`. To change pet or skill values, edit `data/pets.json` and `data/skills.json`, then restart the game without rebuilding.

## 5. Replacing placeholder graphics and audio

All current graphics are drawn in code using a cartoon vector style. To replace them with hand-drawn art, place a **transparent-background PNG** with the correct name in `assets/`. The game uses the PNG instead of the procedural art without code changes.

| File | Contents |
|---|---|
| `assets/player/body.png`, `hand_left.png`, `hand_right.png` | Top-down character, **face pointing right (+X)** |
| `assets/environment/tree_0.png` … `tree_2.png` | Tree canopies |
| `assets/environment/tree_trunk.png` | Tree trunk (shown when the canopy fades) |
| `assets/environment/rock_0.png` … `rock_2.png`, `bush_0..2`, `grass_0..2`, `flower_0..2`, `pebble_0..1`, `ground_leaf_0..2` | Environment props |
| `assets/effects/shadow.png`, `soft_glow.png` | Shadows and ground color patches |
| `assets/environment/log_0.png`, `log_1.png` | Fallen logs |
| `assets/equipment/sword_0.png` … `sword_4.png`, `axe_0..4`, `pickaxe_0..4` | Tool tiers (0 Wooden, 1 Stone, 2 Iron, 3 Golden, 4 Diamond), **horizontal, tool head pointing right**, handle on the left |
| `assets/icons/wood.png`, `stone.png`, `gold.png`, `elemental_shard.png`, `boss_core.png` | Resource icons |
| `assets/pets/basic/<pet_id>_body.png`, `<pet_id>_tail.png` | Pets (`red_fox`, `snowy_owl`, `otter`, `pangolin`, `cheetah`, `cobra`), **face pointing right (+X)**. The tail is drawn separately, with its base at the right edge and the tail pointing left |
| `assets/pets/basic/<pet_id>_paw.png`, `snowy_owl_wing.png` | Pet paw (used for all 4 legs) and the owl's left wing (the right wing is mirrored) |
| `assets/icons/skills/<skill_id>.png` | Skill icons (IDs are in `data/skills.json`, for example `fireball.png`) |
| `assets/equipment/apple.png`, `apple_crossbow.png`, `assets/icons/bare_hands.png` | Apple, Apple Crossbow (horizontal, pointing right), Hands slot icon |
| `assets/enemies/training_dummy.png`, `sparring_dummy.png`, `moving_target.png` | Training Ground targets |
| `assets/fonts/ui.ttf`, `assets/fonts/title.ttf` | UI and logo fonts |
| `assets/audio/swing`, `gather_wood`, `gather_stone`, `deny`, `craft`, `level_up`, `tier_up`, `ui_click` (`.wav` or `.ogg`) | Audio. If no file is present, the game synthesizes the sound in code |

Images should be square, with the object centered and approximately 10% transparent padding.

### Graphics Preview (development)

```powershell
.\build\release\ELYMON.exe --gallery            # Graphics Preview: A/D changes pages, Z zooms 1x/2x/3x, mouse wheel, right-drag, ESC exits
.\build\release\ELYMON.exe --quickstart red_fox # start the game immediately with the selected pet
```

Add `--shot "<path>.png" --shot-frame 150` to capture a screenshot and exit. Page 5 of Graphics Preview compares Red Fox design variants. Select a variant in the game with `--pet-variant red_fox=a` (or `b`, `c`, `classic`). Pet SVG sources are in `assets/svg/pets/`. Art direction: [`docs/ART_DIRECTION.md`](docs/ART_DIRECTION.md). Actual progress: [`docs/PROGRESS.md`](docs/PROGRESS.md).

## 6. Troubleshooting

| Symptom | Solution |
|---|---|
| `cmake` cannot find `g++` / `ninja` | Check that `C:\msys64\ucrt64\bin` is in PATH, then reopen the terminal. |
| Running `.exe` reports missing `libraylib.dll` / `libstdc++-6.dll` | Run from a terminal with the PATH above, or rebuild (the DLLs are copied next to the `.exe`). |
| raylib download fails during configuration | raylib is not installed and the machine has no Internet access. Install raylib with `pacman` as described in section 1. |
| The window does not open and the log mentions OpenGL | A GPU/driver supporting OpenGL 3.3 is required. Update the graphics driver. |
| Text appears pixelated | A font was not found. Add `assets/fonts/ui.ttf` and `title.ttf`. |

The game writes logs to the console. Lines begin with `INFO:`, `WARNING:`, or `ERROR:`.
