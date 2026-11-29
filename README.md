# ELYMON

**Explore. Survive. Evolve.**

ELYMON là game 2D top-down open-world survival RPG (single-player, offline) viết bằng **C++17 + raylib + CMake** cho Windows.
Tài liệu thiết kế chính thức: [`GAME_DESIGN.md`](GAME_DESIGN.md). Tiến độ: [`DEVELOPMENT.md`](DEVELOPMENT.md).

> Trạng thái hiện tại: Phase 1–3 đã code xong; **Phase 3.5 — Visual Overhaul**, Vòng 4 (VFX, SFX và Ultimate của cả 6 pet) đã qua D1–D7, chờ chủ dự án duyệt QA cuối. Tiến độ chi tiết: [`docs/PROGRESS.md`](docs/PROGRESS.md); QA và hiệu năng: [`docs/D7_QA_REPORT.md`](docs/D7_QA_REPORT.md), [`docs/PERFORMANCE_BENCHMARK.md`](docs/PERFORMANCE_BENCHMARK.md).

---

## 1. Cài môi trường (Windows, một lần)

Khuyến nghị **MSYS2 UCRT64**, vì cài được compiler, CMake, Ninja và raylib bằng một lệnh.

1. Tải và cài MSYS2 từ <https://www.msys2.org> (mặc định vào `C:\msys64`).
2. Mở **MSYS2 UCRT64** từ Start Menu và chạy:
   ```bash
   pacman -Syu
   pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake \
       mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-raylib mingw-w64-ucrt-x86_64-nlohmann-json
   ```
3. Thêm `C:\msys64\ucrt64\bin` vào biến môi trường **PATH** của Windows, rồi mở lại terminal / VS Code.
4. Kiểm tra trong PowerShell:
   ```powershell
   g++ --version     # GCC 9 trở lên (khuyến nghị 13+)
   cmake --version   # 3.21 trở lên
   ninja --version
   ```

Nếu máy chưa có raylib hoặc nlohmann/json, CMake sẽ **tự tải** raylib 5.5 và nlohmann/json 3.11.3 ở lần build đầu (cần Internet).

## 2. Build và chạy

Trong PowerShell, tại thư mục dự án:

```powershell
cmake --preset mingw-release          # cấu hình (tạo build\release)
cmake --build --preset release        # build
.\build\release\ELYMON.exe            # chạy game
ctest --preset release                # chạy unit test
```

Bản Debug: thay `release` bằng `debug` (`cmake --preset mingw-debug`, `cmake --build --preset debug`, `.\build\debug\ELYMON.exe`).

Game tự tìm thư mục `data/` và `assets/` bằng cách đi ngược lên từ vị trí file `.exe`, nên chạy trực tiếp từ `build\...` vẫn dùng đúng file trong thư mục dự án. Sửa `data/balance.json` rồi chạy lại là thấy thay đổi, không cần build lại.

### Visual Studio Code

1. Cài extension **C/C++** và **CMake Tools**.
2. Mở thư mục dự án → `Ctrl+Shift+P` → **CMake: Select Configure Preset** → chọn *Windows MinGW - Release* (hoặc Debug).
3. Nhấn **Build** ở thanh trạng thái, sau đó **Run** (▶) để chạy `ELYMON`.

### Đóng gói để chạy ở máy khác

```powershell
cmake --install build\release --prefix dist
```
Thư mục `dist\` sẽ có `ELYMON.exe`, `data\` và `assets\`. Nếu dùng raylib dạng DLL từ MSYS2, file DLL được tự chép cạnh `.exe` sau khi build.

## 3. Điều khiển

| Phím | Chức năng |
|---|---|
| W A S D | Di chuyển (đi chéo không nhanh hơn đi thẳng) |
| Chuột | Nhân vật xoay theo hướng chuột |
| Chuột trái | Dùng vật phẩm đang cầm: giữ để khai thác bằng công cụ, nhấn để ăn Apple hoặc bắn Apple Crossbow |
| 1 – 6 | Chọn Sword / Axe / Pickaxe / Hands / Apple / Feeder (hoặc click vào ô hotbar) |
| Chuột phải | Ra lệnh cho pet: click xuống đất để đi tới đó, click lên mục tiêu để tấn công. Khi đang ngắm kỹ năng: hủy |
| Space | Gọi pet quay về đi theo |
| Q / E / F | Kỹ năng của pet. Chế độ *Indicator*: giữ phím để ngắm, thả để dùng. Chế độ *Instant*: dùng ngay về phía con trỏ |
| R | Ultimate: học bằng Skill Point từ Level 10 (rank 2 ở Lv 25, rank 3 ở Lv 40), dạng Base dùng được; tụ lực 0.35 s rồi mới kích hoạt. Cả 6 pet đều có R: Inferno (Red Fox), Glacial Bloom (Snowy Owl), Tidal Surge (Otter), Earthen Rupture (Pangolin), Thunderstorm (Cheetah), Petrifying Venom (Cobra) |
| Ctrl + Q/E/F/R | Dùng Skill Point để học hoặc nâng rank kỹ năng (hoặc click nút **+** trên thanh kỹ năng) |
| C | Mở/đóng Crafting |
| TAB (giữ) | Bảng chỉ số Player và pet |
| ESC | Hủy kỹ năng đang ngắm; nếu không thì tạm dừng (Resume / Crafting / Settings / Main Menu) |
| F11 hoặc Alt+Enter | Bật/tắt fullscreen |
| F3 | Bảng debug: vị trí, số đối tượng đang vẽ, số particle, vòng collision |
| W/S hoặc ↑/↓, A/D hoặc ←/→, Enter | Điều hướng menu bằng bàn phím |

Chế độ thi triển kỹ năng đổi trong **Settings → Skill Casting** (Indicator / Instant).

**Cách chơi nhanh:** New Game → chọn starter pet và nhập tên. Nhấn **Ctrl+Q** để học kỹ năng Q (Skill Point không tự cộng). Đi sang phải đến **Training Ground** để thử pet: click phải lên hình nộm để pet tấn công, dùng Q. Đấm khúc gỗ hoặc thân cây để lấy Gỗ; cây đôi khi rơi **Apple**. Phím 5 để ăn Apple hồi 15 HP, phím 6 để bắn Apple cho pet (+15 HP, +25 EXP). Pet nhận Skill Point ở Level 1, 3, 5, 7, 10… Có 30 Gỗ thì nhấn C để chế tạo Wooden Axe; công cụ tự nâng lên Stone ở Level 10, Iron ở 20, Golden ở 30 và Diamond ở 50.

Các phím P (Pet Collection) và M (World Map) đã được khai báo sẵn trong `InputManager` và sẽ có chức năng khi phase tương ứng được làm.

### Phím kiểm thử (chỉ dành cho phát triển)

Build với `-DELYMON_DEV_TOOLS=ON` để bật: **F6** +100 Gỗ/Đá/Apple, **F7** +1 level Player, **F8** +10 level Player, **F9** +1 level pet, **F10** +5 level pet. Dùng để kiểm tra nhanh tier công cụ, Skill Point và các kỹ năng E/F. Bản build thường không có các phím này.

```powershell
cmake --preset mingw-debug -DELYMON_DEV_TOOLS=ON
cmake --build --preset debug
```

Đo hiệu năng (D7): `bash tools/bench_d7.sh "Claude outputs/<thư mục>" 15` chạy các kịch bản A–F bằng bản Release; `python tools/bench_table.py <thư mục> [<thư mục sau>]` in bảng. Các lượt `--shot` / `--bench-*` không ghi `saves/settings.json`. Chi tiết: [`docs/PERFORMANCE_BENCHMARK.md`](docs/PERFORMANCE_BENCHMARK.md).

## 4. Cấu trúc dự án

```text
ELYMON/
├── CMakeLists.txt, CMakePresets.json
├── data/balance.json        # cửa sổ, camera, player, thế giới, EXP/level, tài nguyên, UI
├── data/equipment.json      # tier, công thức chế tạo, sát thương và gathering từng công cụ
├── data/pets.json           # 6 starter pet: chỉ số Level 1 và Mythical, Basic Attack, Passive, Q/E/F/R
├── data/skills.json         # 36 kỹ năng (6 pet × Basic/Passive/Q/E/F/R): hành vi, cách ngắm, chỉ số theo rank
├── assets/                  # PNG/âm thanh/font thay thế (tùy chọn, xem mục 5)
├── include/ + src/
│   ├── core/      Game, GameSession, GameWindow, InputManager, AssetManager, GameStateManager, Config, Paths
│   ├── entities/  Player (chỉ số, EXP, túi đồ, nhịp vung công cụ), Pet (một class cho mọi pet)
│   ├── data/      PetDatabase (đọc pets.json, skills.json)
│   ├── combat/    StatusEffects (15 hiệu ứng), HitPayload
│   ├── systems/   EquipmentSystem, ResourceSystem, EffectsSystem, Notifications, AudioSystem,
│   │              SkillSystem, PetController (FSM), CombatSystem (đạn, vùng đất), UnitSystem (Training Ground)
│   ├── world/     World, SpatialGrid, CollisionSystem, CameraController, Biome
│   ├── render/    WorldRenderer, CombatRenderer, SpriteDraw
│   ├── gfx/       ProceduralArt, PetArt, Shapes, Palette  (đồ họa vector vẽ bằng code)
│   └── ui/        UI toolkit, MainMenu, StarterSelect, HUD, PauseMenu, SettingsMenu, CraftingMenu
├── tests/test_main.cpp      # unit test (không cần mở cửa sổ)
└── saves/                   # file save (Phase 8)
```

Logic gameplay (`entities/`, `world/`, `systems/`, `combat/`) không gọi hàm vẽ nào; việc vẽ nằm trong `render/` và `ui/`. Muốn chỉnh số liệu pet hay kỹ năng chỉ cần sửa `data/pets.json` và `data/skills.json` rồi chạy lại game, không cần build lại.

## 5. Thay đồ họa và âm thanh placeholder

Mọi hình hiện tại được vẽ bằng code (procedural) theo phong cách cartoon vector. Để thay bằng hình vẽ tay, đặt file **PNG nền trong suốt** đúng tên vào `assets/`. Game sẽ dùng PNG thay cho hình procedural mà không cần sửa code:

| File | Nội dung |
|---|---|
| `assets/player/body.png`, `hand_left.png`, `hand_right.png` | Nhân vật nhìn từ trên xuống, **mặt hướng sang phải (+X)** |
| `assets/environment/tree_0.png` … `tree_2.png` | Tán cây |
| `assets/environment/tree_trunk.png` | Thân cây (hiện khi tán mờ đi) |
| `assets/environment/rock_0.png` … `rock_2.png`, `bush_0..2`, `grass_0..2`, `flower_0..2`, `pebble_0..1`, `ground_leaf_0..2` | Môi trường |
| `assets/effects/shadow.png`, `soft_glow.png` | Bóng đổ và vệt màu mặt đất |
| `assets/environment/log_0.png`, `log_1.png` | Khúc gỗ |
| `assets/equipment/sword_0.png` … `sword_4.png`, `axe_0..4`, `pickaxe_0..4` | Công cụ theo tier (0 Wooden, 1 Stone, 2 Iron, 3 Golden, 4 Diamond), **nằm ngang, đầu công cụ hướng sang phải**, cán ở bên trái |
| `assets/icons/wood.png`, `stone.png`, `gold.png`, `elemental_shard.png`, `boss_core.png` | Icon tài nguyên |
| `assets/pets/basic/<pet_id>_body.png`, `<pet_id>_tail.png` | Pet (`red_fox`, `snowy_owl`, `otter`, `pangolin`, `cheetah`, `cobra`), **mặt hướng sang phải (+X)**. Đuôi vẽ riêng, gốc đuôi ở mép phải ảnh, đuôi hướng sang trái |
| `assets/pets/basic/<pet_id>_paw.png`, `snowy_owl_wing.png` | Bàn chân pet (dùng cho cả 4 chân) và cánh trái của cú (gốc cánh ở góc dưới-phải; cánh phải được lật gương) |
| `assets/icons/skills/<skill_id>.png` | Biểu tượng kỹ năng (ID trong `data/skills.json`, ví dụ `fireball.png`) |
| `assets/equipment/apple.png`, `apple_crossbow.png`, `assets/icons/bare_hands.png` | Apple, Apple Crossbow (nằm ngang, hướng sang phải), biểu tượng ô Hands |
| `assets/enemies/training_dummy.png`, `sparring_dummy.png`, `moving_target.png` | Mục tiêu ở Training Ground |
| `assets/fonts/ui.ttf`, `assets/fonts/title.ttf` | Font giao diện và font logo |
| `assets/audio/swing`, `gather_wood`, `gather_stone`, `deny`, `craft`, `level_up`, `tier_up`, `ui_click` (`.wav` hoặc `.ogg`) | Âm thanh. Nếu không có file, game dùng âm thanh tổng hợp bằng code |

Hình nên là hình vuông, với vật thể nằm giữa và chừa viền trong suốt khoảng 10%.

### Xem trước đồ họa (dành cho phát triển)

```powershell
.\build\release\ELYMON.exe --gallery            # Graphics Preview: A/D đổi trang, Z zoom 1x/2x/3x, cuộn chuột, kéo chuột phải, ESC thoát
.\build\release\ELYMON.exe --quickstart red_fox # vào game ngay với pet đã chọn
```

Thêm `--shot "<đường dẫn>.png" --shot-frame 150` để tự chụp màn hình rồi thoát. Trang 5 của Graphics Preview so sánh các biến thể thiết kế Red Fox. Chọn biến thể trong game bằng `--pet-variant red_fox=a` (hoặc `b`, `c`, `classic`). Nguồn SVG của pet nằm trong `assets/svg/pets/`. Quy tắc mỹ thuật: [`docs/ART_DIRECTION.md`](docs/ART_DIRECTION.md). Tiến độ thực tế: [`docs/PROGRESS.md`](docs/PROGRESS.md).

## 6. Xử lý sự cố

| Hiện tượng | Cách xử lý |
|---|---|
| `cmake` báo không tìm thấy `g++` / `ninja` | Kiểm tra PATH có `C:\msys64\ucrt64\bin`, mở lại terminal. |
| Chạy `.exe` báo thiếu `libraylib.dll` / `libstdc++-6.dll` | Chạy từ terminal đã có PATH ở trên, hoặc build lại (DLL được chép cạnh `.exe`). |
| Lỗi tải raylib khi cấu hình | Máy chưa có raylib và không có Internet: cài raylib bằng `pacman` như ở mục 1. |
| Cửa sổ không mở, log báo OpenGL | Cần GPU/driver hỗ trợ OpenGL 3.3; cập nhật driver đồ họa. |
| Chữ hiển thị kiểu pixel | Không tìm thấy font: thêm `assets/fonts/ui.ttf` và `title.ttf`. |

Log của game in ra cửa sổ console (dòng bắt đầu bằng `INFO:`, `WARNING:`, `ERROR:`).
