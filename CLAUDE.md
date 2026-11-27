# CLAUDE.md — ELYMON

2D top-down open-world survival RPG (single-player, offline), **C++17 + raylib 6.2 + CMake/Ninja (MSYS2 UCRT64, GCC 16)**, Windows. Inspired by Taming.io's look but must stay original. Game UI text is **English**; docs and conversation with the owner are **Vietnamese**.

## Source of truth
- `GAME_DESIGN.md` — master prompt + Design Update 1 + Appendix A (decisions). Roadmap: §30 and DU1 §9.
- `DEVELOPMENT.md` — historical per-phase log (Phases 0–3).
- `docs/PROGRESS.md` — **verified** current progress; update it after every (sub)phase.
- `docs/ART_DIRECTION.md` — mandatory art rules (palette, outlines, lighting, proportions, animation).

## Hard rules from the owner
- Work phase by phase; **never start the next phase (currently Phase 4) unless asked**. Phase 3.5 is split into subphases A–G: after each one build, test, update `docs/PROGRESS.md`, report changed files + screenshots, then stop for review.
- Do not rewrite the project, change engine/language, delete features, or change gameplay/stats/AI/balance while doing visual work.
- No pixel art, no 3D, no emoji as assets, no copied Taming.io assets.
- Target ≥ 60 FPS (currently ~141 FPS at 1766×993).

## Build / run / test (PowerShell or Git Bash, project root)
```
cmake --preset mingw-release          # once
cmake --build --preset release
ctest --preset release
./build/release/ELYMON.exe
```
Dev tools build: `cmake --preset mingw-debug -DELYMON_DEV_TOOLS=ON` (F6 resources, F7/F8 player levels, F9/F10 pet levels).
`data/*.json` is read at startup from the project root (no rebuild needed).

## Visual verification (use this, don't guess)
```
./build/release/ELYMON.exe --gallery [--gallery-page 0..3] [--gallery-zoom 2] [--gallery-pan X Y]
./build/release/ELYMON.exe --quickstart red_fox        # skip menus (pet ids: red_fox snowy_owl otter pangolin cheetah cobra)
./build/release/ELYMON.exe --starter-select
... --shot "<abs path>.png" --shot-frame 150           # auto screenshot then quit
```
Gallery pages: 0 Characters & Pets, 1 Environment, 2 Items & Icons, 3 Pet Close-ups. Save comparison shots in `Claude outputs/`.
Shell note: `python - <<EOF` heredocs hang in the Bash tool here (Python falls into its interactive REPL) — write helper scripts to the scratchpad with the Write tool and run them with `</dev/null`. Plain `git commit -F - <<'MSG'` heredocs work.

## Architecture
- `core/` Game (loop, states, launch options), GameSession (owns gameplay systems), GameWindow, InputManager (Action bindings), AssetManager (sprite registry: PNG in `assets/<id>.png` overrides procedural art), Config (balance.json), Paths.
- `entities/` Player, Pet (one class for all species; data-driven). `data/` PetDatabase (pets.json, skills.json).
- `systems/` Resource, Equipment, Effects (particles, rings, floating text), Notifications, Audio (synth fallback), Skill, PetController (FSM), Combat (projectiles, zones), Unit (training targets; Phase 4 enemies will reuse it).
- `world/` World (procedural Green Forest props), SpatialGrid, Collision, Camera, Biome.
- `render/` WorldRenderer (+ CombatRenderer.cpp members), GalleryScene, SpriteDraw.h. `gfx/` ProceduralArt (env, player, tools, icons), PetArt (pets, targets, items, skill icons, `PetLook`), Shapes (vector helpers), Palette.
- `ui/` immediate-mode toolkit (UI.h theme) + MainMenu, StarterSelect, HUD, PauseMenu, SettingsMenu, CraftingMenu.
- Gameplay code never draws; rendering only reads state. Keep visual-only state in renderers (e.g. canopy fade, `PetLook`).

## Art pipeline conventions
- Procedural vector painters bake once at startup (`SpriteDefinition` painter, supersample 2–4×, mipmaps, trilinear). Never load/bake in the game loop.
- Art faces **+X**; tools pivot at the grip; pet tails pivot at the tail base; wings pivot at the shoulder (`_wing`, mirrored for the right side).
- Use `palette::kInk` for character/item outlines, `gfx::OffsetPolygon` for outlines, `gfx::ShadowTone/LightTone` for tones.
- Static lit props (tree, bush, rock) are drawn unrotated; rotating entities use rotation-independent dome shading.
- Pets render at `palette::kPetVisualScale` × collision radius; never change `pets.json` radius for visuals.

## SVG pet rigs (Phase 3.5H-B)
- Hand-authored parts in `assets/svg/pets/<pet>/<variant>/{body,head,ear,tail,crest,paw,eye_open,eye_closed,eye_happy,eye_focus}.svg`, loaded by `gfx/SvgLite` (own parser/rasteriser; raylib here has no SVG support) and registered by `RegisterPetRigs` (`gfx/PetRig.cpp`, which also holds per-variant name/paw layout/`RigMotion`).
- Convention: pet-centred coordinates, facing +X, `data-units="4"` (4 SVG units = 1 art unit, art radius 30), `data-pivot` = rotation point. Left ear/eye only; the right side is mirrored. Shading goes inside `<g clip-path="url(#clip)">` (drawn source-atop = clipped to what is already drawn), silhouette outline `<use href="#sil" stroke>` last.
- Runtime: `WorldRenderer::DrawRiggedPet` (`render/PetRenderer.cpp`), state in `PetAnimState` (springs; one state per on-screen pet — never share). Variant per species: `SetPetVariant`, default = the rig marked `isDefault` (owner approved **Red Fox C "Spirit Ember"** and the matching "spirit series" for all 6 starters), "classic" = Phase 3.5 procedural art. Optional parts: `wing` (owl), no `paw` = legless; `RigMotion.slither`, `crestMode` 1 = tongue flick. HUD portrait and starter cards use `DrawPetRigStill` (`render/PetPortrait.h`). Gallery page 5 compares fox variants; `--pet-variant red_fox=b`, `--gallery-expression 0..3`.
- Generated SVGs: `tools/gen_pangolin_svg.py`, `tools/gen_cobra_svg.py` (run with `python tools/<file> </dev/null`). SvgLite has no `<rect>`/arcs — use polygon/path.

## Gotchas
- `LoadImageFromScreen` misses UI unless `rlDrawRenderBatchActive()` is called first (see `Game::CaptureScreenshotIfRequested`).
- Sources are LF; `src/*.cpp` is globbed by CMake (`CONFIGURE_DEPENDS`) — new files are picked up automatically.
- Git: baseline `ca6c3f6` on `master`; Phase 3.5H work on branch `phase-3.5h-b-pet-soul`. Commit only when the owner asks.
