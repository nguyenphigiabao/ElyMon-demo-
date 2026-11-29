# DEVELOPMENT.md — ELYMON

**Mới nhất 2026-11-29 — D7 Final QA & Optimization (chủ dự án duyệt và yêu cầu commit):** baseline A–F 60 lượt (capped 140–144 FPS mọi kịch bản; uncapped 815–1109 FPS ≈ 0,9–1,2 ms/frame; không có nút cổ chai), phiên dài 750 s không tăng RAM, UBSan + `_GLIBCXX_ASSERTIONS` sạch. Sửa 5 lỗi: thu nhỏ cửa sổ làm game đứng còn âm lặp vẫn kêu, SFX Volume chưa tác động âm đang phát/tạm dừng, voice tạm dừng bị giành, lượt `--shot`/`--bench` ghi đè `saves/settings.json`, chú thích Gallery. Tối ưu: tổng hợp âm đa luồng (643 → ~354 ms, giống từng sample). Không đổi gameplay/balance/VFX/recipe. Release/Debug **719 checks/bản, 0 failures**. Chưa chạy lại đủ A–F sau sửa (chủ dự án dừng để commit). Chi tiết: `docs/D7_QA_REPORT.md`, `docs/PERFORMANCE_BENCHMARK.md`. Không mở Phase 4/Mythical. Các dòng D6 "chờ review" bên dưới là lịch sử.


**Mới nhất 2026-11-29 — D6 Combat Synchronization:** chủ dự án xác nhận D5 xong (commit `a633f3c`) và yêu cầu D6. Đã audit, sửa lỗi đồng bộ (âm khi mở menu/pause/về Main Menu, mixer cap + limiter, cue trùng, passive aura, animation tụ lực, KO/hồi sinh, HUD casting, tooltip, Starter Select). Release/Debug 629 checks/bản, 0 failures; 139–142 FPS ở Ultra. **Chưa commit, chờ chủ dự án review; chưa mở D7/Phase 4.** Chi tiết: `docs/SKILL_VFX_SFX_PLAN.md` §9.4. Các ghi nhận "D6 chưa mở" bên dưới là lịch sử.


**Chốt review 2026-11-28:** chủ dự án xác nhận âm Basic/F mới đạt ("Oke perfect r") và yêu cầu commit. Q/E/R Ice và R Fox đã được duyệt ở các lượt trước. D5-A được duyệt để ghi Git; không mở D5-B/C/D/D6/D7. Release/Debug:343 checks/bản,0 failures. Các dòng chờ review/chưa commit bên dưới giữ lịch sử từng lượt.

Theo dõi tiến độ phát triển. Tài liệu thiết kế chính thức: [`GAME_DESIGN.md`](GAME_DESIGN.md). Hướng dẫn build: [`README.md`](README.md).

**Phase hiện tại:** Phase 3.5 — Visual Overhaul (từ 2026-11-27 phát triển bằng Claude Code).
- **2026-11-28 — Basic/F Ice:** chủ dự án đã duyệt Q/E/R fracture và yêu cầu đổi cả F/đánh thường. Chỉ sửa IceAudio:7 recipe (phóng/chạm Basic, tạo/vỡ F, Chill/Freeze/thaw đi kèm) thành tiếng nứt/vụn, bỏ helper nốt Crystal. Q/E/R và nền chung26 biến thể giữ nguyên từng sample. Release/Debug343 checks/bản đạt; đã xuất mẫu WAV, chạy Lab. Không đổi hình/gameplay/Fox. Báo cáo D5 §7; chờ nghe review Basic/F mới, chưa commit/merge/push.
- **2026-11-28 — Q/E/R Ice sau phản hồi tiếng piano:** chủ dự án duyệt F Owl và R Fox. Thay lớp nốt ngân Q/E/R bằng fracture noise/vụn bất quy tắc; tách âm status khỏi F. R thêm24 cọc nhiều mặt tới sát viền radius hiện có. Hai video tham chiếu không tải được, chưa nghe đối chiếu; bản tổng hợp mới dựa trên mô tả, chờ nghe review. Release/Debug343 checks/bản đạt;47 biến thể Ice hợp lệ,23 biến thể ngoài phạm vi sửa giữ nguyên từng sample. Đã xem hình; không sửa dữ liệu/gameplay/F/Fox. Báo cáo D5 §6; chưa commit/merge/push.
- **2026-11-28 — Revision sau review Owl (Codex):** chủ dự án đánh giá VFX Owl đạt, báo mất âm Basic/Q/E, yêu cầu R băng vỡ mạnh và bung quanh cú; đồng thời yêu cầu Fox R thành cầu lửa/nổ/đốt7s. Sửa filter Ice mất ổn định tại8500Hz sinh NaN, dùng5500Hz cho Ice; test38 biến thể, làm lại âm Freeze/R. Owl selfArea180/200/220; Fox projectile tầm620/speed520/radius28, nổ170/190/210, Inferno+đất7s. Va chạm quét chống xuyên vật cản, lửa bám props, icon R cáo mới. Release/Debug **328 checks/bản, 0 failures**; đã xem hình, xuất WAV để nghe review. Chi tiết [`docs/D5_REMAINING_PETS_AUDIT.md`](docs/D5_REMAINING_PETS_AUDIT.md) §5. Chưa commit/merge/push; không bắt đầu D5-B/D6/D7.
- **2026-11-28 — D5-A ban đầu (Codex, lịch sử trước revision trên):** chủ dự án yêu cầu D5 và duyệt Glacial Bloom theo D1. Đã kiểm kê bốn pet; triển khai Snowy Owl Basic/Passive/Q/E/F/R với 10 SVG VFX, icon hoa băng, 13 recipe âm Ice. Dùng lại pool/atlas/mixer; thêm IceVfx/IceRenderer/IceAudio, hooks Skill/Combat/Unit, animation cánh charge và preview J/Y + CLI quality/speed/profile. R ground point khóa từ lúc tụ0.35s, damage/Freeze theo ba rank, sương3s Slow40% không damage. Dữ liệu cũ không đổi. Release/Debug + CTest: **276 checks/bản, 0 failures**. Đã xem screenshots; SFX chưa nghe, CC0 Kenney tải lỗi chưa tích hợp. Stress Ultra 141.9 FPS trung bình, peak421 particles/22 voices (16 one-shot + 8 loops). Chi tiết/bằng chứng: [`docs/D5_REMAINING_PETS_AUDIT.md`](docs/D5_REMAINING_PETS_AUDIT.md). Chưa commit/merge/push.
- Vòng 1 (audit), Vòng 2 (Pet Soul Redesign) và Vòng 3 (Skill Icon Overhaul, commit `8051222`) đã xong.
- **Vòng 4 (3.5H-D, Skill VFX/SFX + Ultimate):** D1 (kế hoạch `docs/SKILL_VFX_SFX_PLAN.md`) đã duyệt; D2 (nền tảng VFX/Audio, Settings, VFX Lab, R 10/25/40, Petrify) và D3 (Red Fox) xong, commit `74e47e7`; **D4 (Cobra + Petrifying Venom + Petrify) xong và được chủ dự án duyệt (2026-11-28)**.
- Phase 2.1 và Phase 3 đã code xong, vẫn chờ chủ dự án chơi thử theo checklist §3D.6.

**Tiến độ đã kiểm chứng:** [`docs/PROGRESS.md`](docs/PROGRESS.md). **Điểm vào cho session mới:** [`CLAUDE.md`](CLAUDE.md).
**Cập nhật lần cuối:** 2026-11-28

---

## 1. Tổng quan trạng thái

| Phase | Tên | Trạng thái |
|---|---|---|
| 0 | Chuẩn bị: thiết kế, môi trường, kế hoạch | 🟢 Hoàn thành |
| 1 | Core Engine | 🟢 Hoàn thành (chạy ổn định 143–144 FPS trên Windows) |
| 2 | Resources and Equipment | 🟢 Hoàn thành (build, `ctest` và chơi thử trên Windows đạt) |
| 2.1 | Bổ sung Design Update 1 cho Phase 2: Apple, Apple Crossbow, hotbar 6 ô | 🟡 Đã code và test sandbox, chờ chơi thử trên Windows |
| 3 | Starter Pet System (gồm Skill Point theo Design Update 1) | 🟡 Đã code và test sandbox, chờ chơi thử trên Windows |
| 3.5 | Complete Visual & Art Overhaul (chèn trước Phase 4 theo yêu cầu chủ dự án) | 🟡 Đang làm: lượt 1 + Vòng 1, 2, 3 xong; Vòng 4 D1–D4 xong. Chi tiết: `docs/PROGRESS.md` §3 |
| 4 | Combat and Bosses | ⚪ Chưa bắt đầu |
| 5 | Evolution | ⚪ Chưa bắt đầu |
| 6 | Extended Pet Collection | ⚪ Chưa bắt đầu |
| 7 | World Expansion | ⚪ Chưa bắt đầu |
| 8 | Final Polish | ⚪ Chưa bắt đầu |

Ký hiệu: ⚪ chưa bắt đầu · 🟡 đang làm / chờ xác nhận · 🟢 hoàn thành · 🔴 bị chặn

---

## 2. Môi trường

**Máy chủ dự án:** Windows x64 (`laptop-sfmq70q9`). Thư mục: `C:\Users\Admin\Documents\KiTE Project\Elymon`.

Toolchain đã cài (chủ dự án xác nhận ngày 2026-11-26):

| Thành phần | Phiên bản |
|---|---|
| G++ | 16.2.0 |
| CMake | 4.5.1 |
| Ninja | 1.13.2 |
| raylib | 6.2.0 |
| Git, VS Code | ✅ Có |

Ghi chú: code yêu cầu raylib ≥ 5.0. raylib 6.2 build và chạy được.

---|---|---|
| Compiler | Có MinGW của Code::Blocks (chưa rõ phiên bản); `C:\msys64` gần như trống | Cài MSYS2 UCRT64 theo README mục 1 |
| CMake, Ninja | Chưa thấy | Cài qua `pacman` (README mục 1) |
| raylib, nlohmann/json | Chưa thấy | Cài qua `pacman`, hoặc để CMake tự tải (cần Internet) |
| Git, VS Code | ✅ Có | Chạy `git init` trong thư mục dự án (xem mục 6) |

---

## 3. Phase 1 — Core Engine

### 3.1 Tính năng đã triển khai

| Yêu cầu | Triển khai |
|---|---|
| CMake + C++17 + raylib | `CMakeLists.txt` dùng raylib/nlohmann_json có sẵn trên máy, nếu thiếu thì tự tải (raylib 5.5, json 3.11.3). `CMakePresets.json` có preset MinGW Debug/Release. Có thư viện `elymon_engine` dùng chung cho game và test. |
| Cấu trúc modular | `core/`, `entities/`, `world/`, `render/`, `gfx/`, `ui/` (theo §29). Logic gameplay không gọi hàm vẽ. |
| Cửa sổ 1920×1080, resize, fullscreen | `GameWindow` (RAII): resizable, MSAA 4x, VSync; tự thu nhỏ nếu màn hình không đủ chỗ; F11 / Alt+Enter chuyển borderless fullscreen; kích thước tối thiểu 1024×576. |
| Game loop dùng delta time, ≥ 60 FPS | `Game::Run`: input → update → render; delta time được giới hạn tối đa 50 ms; mục tiêu 144 FPS, VSync bật. |
| Main Menu tên ELYMON | Logo ELYMON hai tông vàng có viền dày, 6 quả cầu nguyên tố, tagline, các nút New Game / Continue (khóa, có tooltip) / Settings / Exit Game. Có hiệu ứng hover và intro; điều hướng được bằng chuột lẫn bàn phím. Nền là khu rừng thật trôi chậm. |
| Nhân vật cartoon vector | Đầu tròn viền dày, tóc, mầm lá (dấu hiệu nhận diện ELYMON), mắt, má hồng. Body, Left Hand, Right Hand và Shadow là các sprite riêng; slot Equipped Tool để sẵn cho Phase 2. Có animation đung đưa tay khi đi và nhịp thở khi đứng. |
| WASD + xoay theo chuột | `InputManager` chuẩn hóa vector đi chéo; gia tốc mượt; hướng nhìn tính qua `GetScreenToWorld2D`. Bảng phím §8 khai báo đầy đủ cho các phase sau. |
| Camera2D mượt | `CameraController`: làm mượt theo hàm mũ, không phụ thuộc FPS; zoom theo chiều cao cửa sổ; không nhìn quá xa ra ngoài biên thế giới. |
| Green Forest 6000×6000 | `World::Generate` dùng seed cố định: 175 cây, 150 đá, 360 bụi, cỏ, hoa, sỏi, lá rụng, vệt màu mặt đất (4085 đối tượng). Vùng spawn để trống. |
| Cây, đá, bụi cỏ, môi trường | Cây hình sao lá có gân, đá có vùng sáng, bụi hình sao, cỏ và hoa nhẹ nhàng đung đưa. Tất cả có bóng đổ mềm. Tán cây vẽ trên Player và mờ đi khi Player đứng dưới. |
| Collision | `CollisionSystem`: va chạm hình tròn, trượt theo vật cản, giữ Player trong biên thế giới. `SpatialGrid` (ô 256) dùng cho collision và để chỉ vẽ vật thể trong tầm nhìn. |
| Asset Manager | RAII; tra sprite theo id. Nếu có `assets/<id>.png` thì dùng PNG, nếu không thì dùng hình procedural được vẽ sẵn ở độ phân giải gấp 2–4 lần và có mipmap. Font lấy từ `assets/fonts` hoặc Segoe UI của Windows. Thiếu hình thì hiển thị ô báo lỗi, không crash. |
| HUD cơ bản + FPS | Khung Player (portrait, tên, huy hiệu level, thanh HP), chip FPS đổi màu theo mức, chip khu vực "Green Forest", thanh Level/EXP, gợi ý phím tự mờ sau 10 giây, bảng debug F3. |
| Màn hình phụ | Pause Menu (Resume / Settings / Main Menu); Settings (Display Mode, Show FPS, Interface Scale 80–130%); chuyển cảnh bằng hiệu ứng fade. |
| Data-driven | `data/balance.json` chứa cửa sổ, camera, player, kích thước/seed/mật độ/màu thế giới, UI. Giá trị sai kiểu hoặc ngoài phạm vi sẽ được kẹp lại an toàn. |

Toàn bộ chữ trong game là tiếng Anh.

### 3.2 Kiểm thử đã chạy (trong sandbox Linux)

Sandbox không có raylib và không có mạng, nên kiểm thử theo ba lớp:

| Kiểm tra | Kết quả |
|---|---|
| Kiểm tra cú pháp/kiểu toàn bộ 21 file `.cpp` với header giả lập theo API raylib 5.5, bằng GCC 13 (`-Wall -Wextra -Wpedantic`) và Clang (`-Wshadow -Wconversion`) | ✅ 0 lỗi, 0 warning |
| `cmake` configure + build + `ctest` thật bằng Ninja (raylib/json trỏ tới thư viện giả lập) | ✅ Build sạch, 1/1 test target đạt |
| Unit test `elymon_tests`: màu hex, chuẩn hóa đi chéo, state stack, spatial grid, sinh thế giới (tất định theo seed, không chồng lấn, nằm trong biên, spawn trống, ≥ 90% mật độ), collision (đẩy khỏi thân cây, giữ trong biên, đi ngẫu nhiên 2 phút không lún vào vật cản), kẹp giá trị config | ✅ 28/28 |
| Chạy **class `Game` thật** với bộ dựng hình raylib bằng CPU và input giả lập (menu → Enter → đi → F3 → ESC; menu → Settings → đổi scale) và chụp màn hình | ✅ Không crash, chuyển trạng thái đúng, hình đúng phong cách |

Lỗi phát hiện và đã sửa nhờ ảnh chụp: hàm `MakeLeaf` sinh NaN (`pow` của số âm rất nhỏ) làm mất cỏ và mầm lá; đá xoay ngẫu nhiên làm vùng sáng sai hướng (nay chỉ nghiêng ±15°); gợi ý phím đè lên thanh EXP (đã chuyển lên giữa phía trên).

### 3.3 Chưa được kiểm tra (cần chạy trên Windows)

- Build bằng raylib thật (MSYS2 hoặc bản tự tải) và chạy trên GPU thật.
- FPS thực tế, MSAA, VSync, chất lượng mipmap của sprite procedural.
- Font Segoe UI thật (ảnh xem trước dùng font DejaVu thay thế).
- Bật/tắt fullscreen, kéo đổi kích thước cửa sổ, tự thu nhỏ cửa sổ trên màn hình laptop.
- Thay hình bằng PNG trong `assets/`; tự chép DLL sau khi build.
- Đọc `balance.json` bằng nlohmann/json thật (sandbox chỉ kiểm tra giá trị mặc định khớp với file JSON).

### 3.4 File đã tạo

```text
CMakeLists.txt, CMakePresets.json, cmake/CopyRuntimeDlls.cmake, .gitignore, LICENSE, README.md
data/balance.json
include/core/   AssetManager.h Config.h Game.h GameSettings.h GameStateManager.h GameWindow.h InputManager.h MathUtils.h Paths.h
include/entities/Player.h
include/gfx/    Palette.h ProceduralArt.h Shapes.h
include/render/ SpriteDraw.h WorldRenderer.h
include/ui/     HUD.h MainMenu.h PauseMenu.h SettingsMenu.h UI.h
include/world/  Biome.h CameraController.h CollisionSystem.h SpatialGrid.h World.h
src/main.cpp
src/core/       AssetManager.cpp Config.cpp Game.cpp GameStateManager.cpp GameWindow.cpp InputManager.cpp Paths.cpp
src/entities/   Player.cpp
src/gfx/        ProceduralArt.cpp Shapes.cpp
src/render/     WorldRenderer.cpp
src/ui/         HUD.cpp MainMenu.cpp PauseMenu.cpp SettingsMenu.cpp UI.cpp
src/world/      CameraController.cpp CollisionSystem.cpp SpatialGrid.cpp World.cpp
tests/test_main.cpp
assets/**/.gitkeep, saves/.gitkeep
```
Đã sửa: `GAME_DESIGN.md` (đổi tên thành ELYMON trong Change Log, thêm Phụ lục A.3), `DEVELOPMENT.md`.

### 3.5 Giới hạn đã biết (có chủ đích)

- Nút Continue bị khóa vì Save System thuộc Phase 8. Settings chưa được lưu ra file.
- New Game vào thẳng Green Forest. Màn hình nhập tên và chọn Starter Pet thuộc Phase 3.
- Thanh EXP chỉ hiển thị Level 1; tính EXP và lên cấp thuộc Phase 2.
- Mini Map và World Map (phím M) thuộc Phase 7. Hotbar trang bị thuộc Phase 2.
- Mỗi loại sprite là một texture riêng nên số lần gọi vẽ khoảng 100–300 mỗi khung hình. Mức này đủ cho 60+ FPS; texture atlas có thể làm ở Phase 7 (tối ưu hiệu năng).

### 3.6 Tiêu chí hoàn thành Phase 1 (cần chủ dự án xác nhận trên Windows)

- [x] Build thành công và game chạy được trên Windows (2026-11-26).
- [x] FPS ổn định 143–144, input phản hồi tốt (chủ dự án xác nhận bằng F3).
- [x] Main Menu, di chuyển WASD, xoay theo chuột, camera hoạt động.
- [ ] Chưa xác nhận riêng: `ctest`, collision ở mép bản đồ, F11 và kéo cửa sổ. Kiểm tra lại cùng Phase 2.

---

## 3B. Phase 2 — Resources and Equipment

### 3B.1 Tính năng đã triển khai

| Yêu cầu | Triển khai |
|---|---|
| Wood và Stone | Cây và khúc gỗ cho Wood; đá cho Stone. Mỗi node (`ResourceSystem`) có vị trí, loại tài nguyên, durability hiện tại/tối đa, phần thưởng, thời gian hồi sinh, sprite và bán kính collision (§18). |
| Gathering | Giữ chuột trái để vung công cụ liên tục theo tốc độ đánh. Mỗi lần trúng: node rung, bắn vụn gỗ/lá hoặc vụn đá, hiện chữ "+3 Wood", phát âm thanh. Khi khai thác hết, node biến mất (cây để lại gốc), Player nhận Gold. Tay không đánh đá sẽ hiện gợi ý cần Pickaxe. |
| Resource Respawn | Cây hồi sau 45 giây, khúc gỗ 30 giây, đá 60 giây, có hiệu ứng mọc lại. Node chỉ hồi sinh khi Player không đứng ở chỗ đó. |
| Wooden Tool Crafting | Menu Crafting (phím C hoặc Pause Menu > Crafting): 3 thẻ Sword 20 / Axe 30 / Pickaxe 25 Wood, có hình công cụ, mô tả, giá, nút Craft. Không chế tạo trùng được. Công cụ vừa chế tạo được cầm lên tay ngay. |
| Equipment Hotbar | 4 ô phía dưới (1 Sword, 2 Axe, 3 Pickaxe, 4 Bare Hands). Ô đang chọn nổi lên và viền vàng; ô chưa có công cụ hiện ổ khóa. Chọn bằng phím 1–4 hoặc click; rê chuột vào ô để xem chỉ số. |
| Player EXP / Level | `EXPRequired = round(100 × Level^1.5)` (lấy từ `balance.json`), Level tối đa 50. Thanh EXP có số liệu. Khi lên cấp: Max HP, Attack, Defense tăng; có vòng sáng, chữ "LEVEL UP!", thông báo và âm thanh. |
| Equipment Tier Upgrades | Wooden 1–9, Stone 10–19, Iron 20–29, Golden 30–49, Diamond 50 (`equipment.json`). **Chỉ công cụ đã chế tạo** mới được nâng cấp; có thông báo "Your tools were upgraded to Iron!". |
| Sprite và animation | 15 sprite công cụ (3 loại × 5 tier) vẽ bằng code, mỗi tier một màu. Mỗi công cụ có kiểu vung riêng: Sword chém ngang có vệt chém, Axe bổ mạnh, Pickaxe giơ cao rồi bổ xuống và dừng một nhịp, tay không đấm luân phiên hai tay. |
| HUD | Bảng tài nguyên góc trên phải (Wood, Stone, Gold, Elemental Shards, Boss Cores), danh sách thông báo ở giữa phía trên, bảng Statistics khi giữ TAB. |
| Âm thanh | `AudioSystem`: tiếng vung, gỗ, đá, từ chối, chế tạo, lên cấp, nâng tier, click UI. Âm thanh được tổng hợp bằng code; có file trong `assets/audio/` thì dùng file. Không có thiết bị âm thanh thì game vẫn chạy bình thường. |
| Hiệu ứng | `EffectsSystem`: particle dùng pool cố định 700 hạt, chữ bay, vòng sáng. |
| Kiến trúc | `GameSession` gom logic một lượt chơi (Player, Equipment, Resources, Effects, Notifications). `Game` chỉ lo trạng thái, giao diện và vòng lặp. |

### 3B.2 Kiểm thử đã chạy (sandbox)

| Kiểm tra | Kết quả |
|---|---|
| Kiểm tra cú pháp toàn bộ 29 file `.cpp` bằng GCC (`-Wall -Wextra -Wpedantic`) và Clang (`-Wshadow -Wconversion`), cả khi bật `ELYMON_DEV_TOOLS` | ✅ 0 lỗi, 0 warning |
| `cmake` + Ninja + `ctest` với `ELYMON_DEV_TOOLS` OFF và ON | ✅ Build sạch, test đạt |
| Unit test: **81/81** (Phase 1: 28, Phase 2: 53). Phần mới gồm: công thức EXP (L1=100, L2=283, L10=3162), lên cấp và giới hạn Level 50, ranh giới tier ở 9/10/19/20/29/30/49/50, chế tạo (thiếu gỗ, đủ gỗ, chế tạo trùng, tay không), không cấp công cụ miễn phí khi lên cấp, gathering từng tier, tay không không khai thác được đá, node hết thì biến mất và mất collision, không hồi sinh đè lên Player, và một test **end-to-end**: Player mới đấm khúc gỗ 4 giây → nhận đủ 4 Wood + 2 Gold + 12 EXP | ✅ |
| Chạy class `Game` thật bằng bộ dựng hình CPU, và một bản dựng riêng điều khiển `GameSession` để chụp: đấm gỗ, menu Crafting, chặt cây bằng Axe, chém bằng Iron Sword (Level 25), bảng TAB, Diamond Pickaxe đập đá | ✅ Không crash, hình đúng |

Lỗi tìm thấy và đã sửa nhờ ảnh chụp: đầu rìu trông như cây nấm (đã vẽ lại thành lưỡi rìu hình quạt); khúc gỗ quá nhỏ và quá nhiều, trông như que củi (đã tăng kích thước và giảm số lượng); mô tả trong thẻ Crafting bị sát mép (đã nới rộng thẻ).

### 3B.3 Chưa được kiểm tra (cần chơi trên Windows)

- Âm thanh thật: âm lượng, độ hay của tiếng tổng hợp, độ trễ.
- Cảm giác vung công cụ ở 144 FPS: tốc độ, thời điểm trúng.
- Cân bằng: thời gian để có 30 Wood và lên các level đầu.
- Đọc `equipment.json` bằng nlohmann/json thật (nhất là các mảng giá trị theo tier).

### 3B.4 File

Mới: `include/core/GameTypes.h`, `include/core/GameSession.h`, `src/core/GameSession.cpp`, `include|src/systems/` (`EquipmentSystem`, `ResourceSystem`, `EffectsSystem`, `Notifications`, `AudioSystem`), `include|src/ui/CraftingMenu`, `data/equipment.json`.
Sửa: `Config`, `Player`, `World`, `CollisionSystem`, `AssetManager` (thêm pivot), `SpriteDraw`, `ProceduralArt`, `WorldRenderer`, `HUD`, `PauseMenu`, `GameStateManager`, `Game`, `CMakeLists.txt` (v0.2.0, option `ELYMON_DEV_TOOLS`), `data/balance.json`, `tests/test_main.cpp`, `README.md`, `GAME_DESIGN.md` (Phụ lục A.4).

### 3B.5 Tiêu chí hoàn thành Phase 2 (chờ chủ dự án xác nhận)

- [x] Build không lỗi, `ctest --preset release` đạt trên Windows (2026-11-26).
- [x] Chủ dự án chơi thử: công cụ, hiệu ứng và chuyển động mượt, hợp lý.
- [ ] Đấm khúc gỗ và cây bằng tay không ra Wood; đánh đá bằng tay không thì hiện gợi ý.
- [ ] Chế tạo đủ 3 công cụ; công cụ chưa chế tạo không chọn được.
- [ ] Lên cấp có hiệu ứng và âm thanh; đến Level 10 công cụ chuyển sang Stone (có thể build với `-DELYMON_DEV_TOOLS=ON` rồi dùng F7/F8 để kiểm tra nhanh).
- [ ] Node hết tài nguyên thì biến mất và mọc lại; không bị kẹt khi đứng ở chỗ node hồi sinh.

---

## 3C. Phase 2.1 — Bổ sung Design Update 1 cho Phase 2

Design Update 1 đưa Apple và Apple Crossbow vào Phase 2 (đã hoàn thành), nên phần này được thêm vào mà không đổi cách khai thác, chế tạo và lên cấp đang chạy.

### 3C.1 Tính năng đã triển khai

- **Apple:** mỗi cú đánh trúng **cây đứng** có 20% rơi 1 Apple (khúc gỗ không rơi). Apple tự vào ô 5, tối đa 999. Chọn ô 5 rồi nhấn chuột trái để ăn: hồi 15 HP, hồi chiêu 1 giây, có animation đưa táo lên miệng, vụn táo và số "+15 HP". Đầy máu thì không ăn và không mất Apple.
- **Apple Crossbow ("Feeder"):** có sẵn khi New Game (và sẽ được cấp lại khi hồi sinh ở Phase 8), ô 6, không nâng cấp, không gây sát thương. Nhấn chuột trái: bắn một quả táo bay tự tìm về pet đang hoạt động trong tầm 650. Khi trúng: pet +15 HP và **+25 EXP kể cả khi đầy máu**, hiệu ứng tim và vòng sáng. Hồi chiêu 1,5 giây. Không có pet hợp lệ (chưa có, đang KnockedOut hoặc ở xa) thì không bắn và không mất Apple.
- **Hotbar mới theo ảnh mẫu:** 6 ô trên một bảng tối bo góc; số ở góc trên trái, biểu tượng ở giữa, nhãn dưới ô (Sword, Axe, Pickaxe, Hands, Apple, Feeder), số Apple ở góc dưới phải, ô đang chọn viền vàng có ánh sáng. Ô Apple và Feeder có lớp phủ hồi chiêu. Phím 1–6 hoặc click để chọn; click vào hotbar không làm vung công cụ.
- Sprite mới: Apple, Apple Crossbow (cầm hai tay, giật lại khi bắn), nắm tay cho ô Hands.
- Số liệu nằm trong `data/balance.json` → `items`.

### 3C.2 Kiểm thử (sandbox)

Unit test: không ăn khi đầy máu, ăn hồi 15 HP, hồi chiêu 1 giây; Feeder bắn được và cộng 25 EXP khi pet đầy máu; không tốn Apple khi pet KnockedOut; chặt cây bằng Axe có rơi Apple. Ảnh dựng lại của hotbar và cảnh bắn Feeder đã được kiểm tra.

---

## 3D. Phase 3 — Starter Pet System

### 3D.1 Tính năng đã triển khai

**Chọn pet và tên**
- New Game → màn hình **Choose Your Starter Pet**: 6 thẻ pet có hình động, hệ, vai trò; bảng chi tiết bên phải (chỉ số Level 1 dạng thanh, Basic Attack, Passive, Q/E/F kèm mốc mở khóa, R Locked với tên dạng Mythical). Ô **Explorer Name** (tối đa 16 ký tự, mặc định "Explorer"). Chọn bằng chuột hoặc phím mũi tên/WASD, Enter để xác nhận, ESC để quay lại.
- Pet mới luôn bắt đầu ở Level 1 và đứng cạnh Player.

**Dữ liệu (không có class riêng cho từng pet)**
- `data/pets.json`: 6 starter với chỉ số Level 1 (§11), chỉ số Mythical Level 40 (§13), bán kính, Basic Attack, Passive, Q/E/F, R rỗng.
- `data/skills.json`: 30 kỹ năng. Mỗi kỹ năng có `behavior` (Projectile, Cone, Dash, GroundZone, SelfPulse, HealAllies, ShieldAllies, SelfBuff, ChainLightning, TargetDebuff, BasicRanged, BasicMelee, Passive), `targeting` và chỉ số theo rank (mảng 5 giá trị hoặc 1 hằng số). Ví dụ Fireball: sát thương 30 → 70, cooldown 6 → 4 giây, đúng ví dụ trong Design Update.
- Một class `Pet` duy nhất; `SkillSystem` biến dữ liệu thành hành động.

**Chỉ số và EXP của pet**
- Chỉ số tăng tuyến tính từ Level 1 đến chỉ số Mythical ở Level 40; từ 40 đến 50 HP/ATK/DEF tăng thêm tối đa 25%.
- EXP cần lên cấp `round(100 × Level^1.5)`, tối đa Level 50. Ở Phase 3 pet nhận EXP từ **cho ăn** (25 EXP). EXP từ kill/assist thuộc Phase 4.
- Lên cấp: hiệu ứng, âm thanh, thông báo "Red Fox reached Level N! +1 Skill Point", HP giữ nguyên tỉ lệ.

**Skill Point (Design Update 1 §5)**
- Nhận điểm ở Level 1, 3, 5, 7, 10, 12, 15, 17, 20, 22, 25, 27, 30, 33, 36, 40, 45, 50 (18 điểm).
- Q/E/F tối đa rank 5, R tối đa rank 3. Mốc level: Q 1/10/20/30/40, E 5/12/22/32/42, F 10/15/25/35/45, R 40/45/50.
- **Không tự cộng điểm.** Nâng bằng **Ctrl+Q/E/F/R** hoặc nút **+** nhấp nháy trên thanh kỹ năng. Nâng rank không làm mới cooldown.
- Tooltip: tên, rank hiện tại, mô tả, từng chỉ số "hiện tại → rank sau" (màu xanh), Cooldown, **"Next Rank Requirement: Level N"** (đỏ nếu chưa đủ level), hướng dẫn nâng.
- R luôn Locked ở Phase 3 (dạng Basic không có Ultimate).

**Điều khiển pet và AI**
- Mặc định đi theo Player. Click phải xuống đất: đi tới điểm đó và đứng giữ vị trí (có dấu vòng xanh). Click phải lên mục tiêu: tiến lại và đánh thường (vòng đỏ xoay quanh mục tiêu). **Space**: gọi về.
- FSM: Idle, Follow, MoveToPosition, AttackTarget, Casting, Return, KnockedOut. Có tăng tốc bắt kịp, giới hạn khoảng cách (leash), né vật cản, dịch chuyển về khi bị kẹt quá 3 giây, không chồng lên Player.
- Pet có HP, ATK, DEF, Move Speed, Attack Speed, Attack Range riêng; sát thương theo công thức `raw × 100 / (100 + DEF)`.

**Kỹ năng**
- Basic Attack (đạn tự tìm mục tiêu hoặc cận chiến), Passive (gắn hiệu ứng khi đánh, hoặc hào quang cho Player: hồi máu, giáp, tốc độ), Q, E, F.
- Q mở ở Level 1, E ở Level 5, F ở Level 10 (rank 1), sau đó phải dùng Skill Point để học.
- Hai kiểu thi triển, đổi trong **Settings → Skill Casting**:
  - *Indicator* (mặc định): giữ phím để hiện vùng tác dụng (đường thẳng, hình nón, vòng tròn chọn điểm, vùng quanh pet, mục tiêu đơn kèm tầm), thả phím để dùng. ESC hoặc click phải hủy.
  - *Instant*: nhấn là dùng ngay về phía con trỏ.
- Tầm kỹ năng tính từ pet. Thanh kỹ năng có lớp phủ hồi chiêu và số giây.

**Status Effect System**
- 15 hiệu ứng: Burn, Inferno, Chill, Freeze, Shock, Root, Silence, Poison, Decay, Regeneration, Fortify, Shield, Knockback, Haste, Overcharge.
- Quy tắc: tối đa 10 giây; Freeze tối đa 3 giây với mục tiêu thường; Boss chịu khống chế cứng ngắn hơn 70%; làm chậm tối đa 80%; sát thương theo thời gian 0,5 giây/lần; Burn/Poison cộng dồn theo giới hạn; Shield vỡ thì biến mất.
- Mỗi hiệu ứng có hình riêng trên mục tiêu (lửa, bong bóng độc, khối băng, sao choáng, vòng khiên...) và chấm trạng thái trên thanh máu.

**Training Ground** (thay cho quái của Phase 4)
- Bãi tập có hàng rào cách điểm xuất phát khoảng 760 đơn vị: 3 Training Dummy, 2 Moving Target đi tuần, 1 Sparring Dummy đánh nhẹ Player để thử Apple và lá chắn. Mục tiêu hiện HP, DPS, số sát thương, hồi lại sau 2,5 giây khi bị hạ. HP của Player không xuống dưới 1 cho đến Phase 8.

**HUD**
- Bảng pet dưới bảng Player: chân dung động, tên, Level, hệ, giai đoạn, trạng thái, HP, EXP, huy hiệu "+N SP".
- Thanh kỹ năng góc dưới phải: Passive + Q/E/F/R với biểu tượng, phím, chấm rank, hồi chiêu, nút +, khóa R, "Skill Points: N".
- TAB có thêm bảng chỉ số pet. Dòng hướng dẫn phím đã cập nhật.

**Đồ họa**
- 6 pet vẽ lại theo ảnh tham khảo, cùng phong cách viền đậm top-down với Player: Red Fox (lông cam, má kem, chỏm lửa, đuôi lửa), Snowy Owl (thân tròn trắng, khăn sọc xám, mắt to, tinh thể băng), Otter (xanh nước bóng, đuôi xoáy nước), Pangolin (vảy be xếp lớp), Cheetah (đốm đen, vệt nước mắt, đuôi dài khoang), Cobra (thân tím cuộn, đốm xanh chanh, mang có hình đầu lâu hồng, mắt xanh). Thân và đuôi là hai sprite riêng để đuôi đung đưa.
- 30 biểu tượng kỹ năng (nền theo hệ + ký hiệu theo kiểu kỹ năng), đạn theo hệ (cầu lửa, mảnh băng, lông vũ, bong bóng, đá, tảng đá, nọc độc), vùng đất, hình nón, tia sét nhảy, đường lửa khi lướt.
- Mỗi sprite có thể thay bằng PNG: `assets/pets/basic/<pet_id>_body.png`, `_tail.png`, `assets/icons/skills/<skill_id>.png`.

### 3D.2 Kiểm thử đã chạy (sandbox)

- Kiểm tra cú pháp toàn bộ mã nguồn bằng GCC (`-Wall -Wextra -Wpedantic`) và Clang (`-Wshadow -Wconversion`): 0 lỗi, 0 cảnh báo.
- CMake thật (Ninja, gói raylib/nlohmann giả lập) build `elymon_engine`, `ELYMON`, `elymon_tests`; `ctest` đạt.
- **187 kiểm tra, 0 lỗi** (Phase 2: 81). Mới: đọc cả 4 file JSON; 6 starter đúng hệ và đủ kỹ năng; Fireball theo rank; chỉ số Level 1/40/50; Skill Point (mốc level, giới hạn rank, chặn theo level, không tự cộng, Ctrl+Q, không reset cooldown, Level 50 đủ điểm max Q/E/F); quy tắc status; Apple/Feeder; lệnh tấn công, gọi về, di chuyển; Indicator → thả phím thi triển; **cả 18 kỹ năng Q/E/F của 6 pet đều thi triển được**, và bộ kỹ năng của mỗi pet gây sát thương lên mục tiêu.
- Chạy lớp `Game` thật bằng bộ dựng hình phần mềm: Main Menu → Choose Your Starter Pet → chọn Snowy Owl bằng phím → vào game → Ctrl+Q học Ice Shard → chọn Feeder. Đã xem ảnh màn chọn pet, HUD, tooltip, indicator hình nón, Flame Wave, Feeder, Frozen Field, Cobra và bảng TAB.

### 3D.3 Chưa được kiểm tra (cần chơi trên Windows)

- Cảm giác điều khiển thật: giữ/thả phím Indicator, click phải, Space, Ctrl+phím, gõ tên bằng bàn phím thật.
- Font Segoe UI và độ rộng chữ thật trên các bảng (sandbox dùng font thay thế).
- Hiệu năng khi nhiều đạn, vùng đất và hiệu ứng cùng lúc.
- Âm thanh (sandbox không có thiết bị âm thanh).
- Biên dịch với raylib 6.2 thật (sandbox dùng header giả lập có cùng chữ ký hàm).

### 3D.4 File

- Mới: `data/pets.json`, `data/skills.json`, `include|src/combat/StatusEffects`, `include/combat/HitPayload.h`, `include|src/data/PetDatabase`, `include|src/entities/Pet`, `include|src/systems/{SkillSystem,PetController,CombatSystem,UnitSystem}`, `include|src/gfx/PetArt`, `src/render/CombatRenderer.cpp`, `include|src/ui/StarterSelect`, `src/core/GameTypes.cpp`.
- Sửa: `CMakeLists.txt` (0.3.0), `data/balance.json` (`world.trainingGround`, `items`, `pets`), `Config`, `GameTypes`, `GameSession`, `Game`, `GameSettings`, `GameStateManager`, `InputManager` (phím 5, 6, Ctrl), `Player` (status, hồi máu, nhận sát thương), `EquipmentSystem` (6 ô), `EffectsSystem` (hình nón, tia sét), `World` (bãi tập), `WorldRenderer`, `HUD`, `SettingsMenu`, `AssetManager`, `tests/test_main.cpp`.

### 3D.5 Giới hạn có chủ đích (thuộc Phase sau)

- Chưa có quái thật, kill/assist EXP, KnockedOut trong giao tranh (Phase 4). Mã KnockedOut 75 giây đã có và đã test.
- Chưa có Pet Shop, Mythical Evolution, Ultimate R, pet bổ sung (Phase 5–6). Nhãn Basic/Awakened/Mythical trong HUD chỉ để hiển thị theo level.
- Chưa có Save/Load (Phase 8): thoát game là mất tiến trình.
- Nút F9 (+1 level pet) và F10 (+5) chỉ có khi build với `-DELYMON_DEV_TOOLS=ON`.

### 3D.6 Tiêu chí hoàn thành Phase 3 (chờ chủ dự án xác nhận)

- [ ] Build không lỗi, `ctest` đạt trên Windows.
- [ ] Chọn được cả 6 pet, nhập tên, tên hiện trên HUD.
- [ ] Pet đi theo, nghe lệnh click phải và Space, không kẹt vào cây/đá.
- [ ] Ctrl+Q (hoặc nút +) học Q; Q/E/F dùng được ở cả hai chế độ thi triển; tooltip đúng.
- [ ] Bãi tập: mục tiêu nhận sát thương và hiệu ứng; Sparring Dummy đánh Player; Apple hồi máu; Feeder cho pet ăn và cộng EXP.
- [ ] FPS vẫn ổn định khi dùng kỹ năng liên tục.

---

## 4. Kế hoạch các Phase tiếp theo

(Chi tiết hạng mục giữ nguyên như kế hoạch Phase 0. Các dòng **Design Update 1** là phần bổ sung chính thức ngày 2026-11-26.)

### Phase 2 — Resources and Equipment
`ResourceNode` (cây → Wood, đá → Stone, durability, rung + particle, respawn); khai thác bằng tay không / Axe / Pickaxe; Crafting Menu (C): Wooden Sword 20, Axe 30, Pickaxe 25 Wood; hotbar 1–4 với animation vung riêng; EXP `round(100 × pow(Level, 1.5))`, Level 1–50; tier tự nâng **chỉ cho công cụ đã chế tạo**; `equipment.json`.
Phase 2 sẽ dùng lại `World` (thêm loại node có thể khai thác) và slot Equipped Tool đã có sẵn trong `WorldRenderer::DrawPlayer`.
**Design Update 1:** Apple drop, ăn Apple, Apple trên hotbar, Apple Crossbow → đã làm ở Phase 2.1 (mục 3C).

### Phase 3 — Starter Pet System
Nhập tên Player → chọn 6 Starter Pets; `PetData`/`SkillData` từ `pets.json`, `skills.json`; FSM Idle/Follow/MoveToPosition/AttackTarget/Casting/Return/KnockedOut; click phải, Space; AA/Passive/Q/E/F; Quick Cast + Instant Cast; 15 status effect; training dummy để thử.
**Design Update 1:** Pet Feeding, Pet EXP, Skill Point, Skill Rank Scaling, Skill Upgrade UI → đã làm (mục 3D).

### Phase 4 — Combat and Bosses
6 loại quái + FSM, spawn/respawn; `CombatSystem`, `DamageEvent`, công thức giáp; damage numbers; 5 boss, Boss Health Bar, Victory Screen.
**Design Update 1:** Pet Kill EXP (100%), Pet Assist EXP (60%), theo dõi đóng góp sát thương, pet KnockedOut khi hết HP, đồng hồ hồi sinh 75 giây trên HUD. `CombatSystem`, `StatusEffects` và `Pet::KnockOut` của Phase 3 sẽ được dùng lại.

### Phase 5 — Evolution
Awakened (Lv 20), Mythical (Lv 40) và Ultimate R cho 6 starter. (Pet EXP và nội suy chỉ số đã có từ Phase 3.)
**Design Update 1:** giữ nguyên Skill Rank khi tiến hóa, Mythical Skill Scaling, Ultimate Rank 1–3 (Level 40/45/50).

### Phase 6 — Extended Pet Collection
18 pet + 18 dạng Mythical; Pet Shop; Pet Collection; đổi pet (cooldown 15 giây); Elemental Nexus.
**Design Update 1:** mỗi pet có EXP, Skill Point, Skill Rank và đồng hồ hồi sinh riêng.

### Phase 7 — World Expansion
6 biome còn lại, phân bố quái, lãnh thổ boss, World Map/Mini Map, tối ưu (atlas, culling).

### Phase 8 — Final Polish
Death & Respawn, Save/Load JSON (backup, ghi file tạm), Audio, đầy đủ Settings, particle nguyên tố, cân bằng, sửa lỗi.
**Design Update 1:** lưu/tải toàn bộ dữ liệu mới (Apple, EXP pet, Skill Point, Skill Rank, cooldown, đồng hồ hồi sinh); cân bằng EXP, sát thương, hồi máu, lá chắn, cooldown; mất Apple khi chết; cấp lại Apple Crossbow khi hồi sinh; kiểm tra UI và gameplay.

---

## 5. Việc cần làm tiếp

- [x] Phase 0: phân tích thiết kế, kiểm tra sơ bộ môi trường, kế hoạch 8 phase
- [x] Chốt tên game: **ELYMON**
- [x] Phase 1: viết code, kiểm thử sandbox, cập nhật README/DEVELOPMENT
- [x] Chủ dự án cài toolchain, build và chạy Phase 1 trên Windows
- [x] Phase 1 hoàn thành
- [x] Phase 2: viết code, kiểm thử sandbox, cập nhật tài liệu
- [x] Chủ dự án build và chơi thử Phase 2, `ctest` đạt
- [x] Chốt các điểm Phụ lục A cho Phase 3 (#3, #4, #5, #9, #10) qua Design Update 1 (Phụ lục A.5)
- [x] Phase 2.1 + Phase 3: viết code, kiểm thử sandbox, cập nhật tài liệu
- [ ] Chủ dự án build, chạy `ctest` và chơi thử Phase 2.1 + Phase 3 (checklist 3D.6)
- [ ] Xem lại Phụ lục A (các điểm còn mở: #2 trùng tên Ancient Golem, #6–#8, #12–#13) trước Phase 4
- [x] Chuyển sang Claude Code: `CLAUDE.md`, `docs/PROGRESS.md`, git repository
- [x] Phase 3.5 lượt 1: Art Direction, Graphics Preview, player/môi trường/pet lượt 1
- [x] Phase 3.5 Vòng 1: audit + `docs/VISUAL_OVERHAUL_PLAN.md`
- [x] Phase 3.5 Vòng 2: Pet Soul Redesign (SVG rig, Red Fox C được chọn, 6 pet "Spirit series")
- [x] Phase 3.5 Vòng 3: Skill Icon Overhaul (30 icon SVG minh họa + Skill HUD; chờ chủ dự án duyệt)
- [x] Phase 3.5 Vòng 4 — D1: audit VFX/SFX/Ultimate + kế hoạch (`docs/SKILL_VFX_SFX_PLAN.md`)
- [x] Phase 3.5 Vòng 4 — D2: VFX & Audio Foundation
- [x] Phase 3.5 Vòng 4 — D3: Red Fox (VFX + SFX + R Inferno), chờ duyệt
- [x] Phase 3.5 Vòng 4 — D4: Cobra (VFX + SFX + R Petrifying Venom + Petrify hoàn chỉnh), đã duyệt
- [ ] Phase 3.5 Vòng 4 — D5 → D7

## 6. Git

Repository khởi tạo ngày 2026-11-27 (trong Claude Code).

| Nhánh | Commit | Nội dung |
|---|---|---|
| `master` | `ca6c3f6` | Baseline: Phase 1–3 + Phase 3.5 lượt 1 |
| `phase-3.5h-b-pet-soul` (chưa merge) | `f14ab47` | Tài liệu Vòng 1 (kế hoạch overhaul) |
| | `eac2b75` | Vòng 2: SVG pet rig + "Spirit series" cho 6 pet |
| | `41f609b` | Tài liệu bàn giao sau Vòng 2 |
| | `8051222` | Vòng 3: icon kỹ năng + Skill HUD |
| `phase-3.5h-d-complete-skill-vfx-sfx` (nhánh đang làm, tách từ `8051222`, chưa merge) | `74e47e7` | Vòng 4 D2 + D3: nền tảng VFX/Audio, Red Fox |

- Chưa có remote, chưa push.
- `.gitattributes` giữ LF.
- `.gitignore` bỏ qua `build/`, `Claude outputs/` (ảnh chụp), save, `.claude/settings.local.json`.
- Chỉ commit khi chủ dự án yêu cầu.

## 7. Nhật ký

| Ngày | Phase | Nội dung | File tạo/sửa | Chưa kiểm tra |
|---|---|---|---|---|
| 2026-11-26 | 0 | Phân tích thiết kế, kiểm tra sơ bộ môi trường, lập kế hoạch 8 phase. | `GAME_DESIGN.md`, `DEVELOPMENT.md` | Phiên bản compiler, CMake, raylib |
| 2026-11-26 | 1 | Core Engine: CMake, cửa sổ, game loop, Main Menu ELYMON, Player cartoon vector, Camera2D, Green Forest 6000×6000, collision, Asset Manager, HUD + FPS, Pause, Settings, 28 unit test. | Xem 3.4 | Xem 3.3 |
| 2026-11-26 | 1 | Chủ dự án build và chạy game thành công (G++ 16.2, CMake 4.5.1, Ninja 1.13.2, raylib 6.2). | `DEVELOPMENT.md` | Các mục còn mở trong checklist 3.6 |
| 2026-11-26 | 2 | Resources and Equipment: Wood/Stone, gathering, hồi sinh node, Crafting, hotbar, EXP/Level, nâng tier, 15 sprite công cụ, animation riêng từng công cụ, âm thanh cơ bản, 81 unit test. | Xem 3B.4 | Xem 3B.3 |
| 2026-11-26 | 2 | Chủ dự án build, chạy `ctest` (đạt) và chơi thử Phase 2 trên Windows. Phase 2 hoàn thành. | `DEVELOPMENT.md` | — |
| 2026-11-26 | — | Design Update 1 được ghi nguyên văn vào `GAME_DESIGN.md`, thêm Phụ lục A.5; roadmap ở mục 4 được bổ sung theo từng Phase. | `GAME_DESIGN.md`, `DEVELOPMENT.md` | — |
| 2026-11-27 | 2.1 | Apple (rơi 20% từ cây, ăn hồi 15 HP), Apple Crossbow (cho pet ăn +15 HP, +25 EXP), hotbar 6 ô theo ảnh mẫu. | Xem 3C | Chơi thử trên Windows |
| 2026-11-27 | 3.5 | Tiếp nhận dự án sang Claude Code (`CLAUDE.md`, `docs/PROGRESS.md`). Phase 3.5 lượt 1: `docs/ART_DIRECTION.md`, Graphics Preview (`--gallery`), screenshot tự động, vẽ lại Player, 6 pet (chân/cánh/chớp mắt/squash), cây, bụi, đá; bóng đổ màu rừng. Không đổi gameplay. | Xem `docs/PROGRESS.md` §3 | HUD/icon (3.5F), mục tiêu Training Ground, mặt đất |
| 2026-11-27 | 3.5 Vòng 1 | Audit đồ họa + `docs/VISUAL_OVERHAUL_PLAN.md`; phân tích 3 ảnh tham khảo. Chủ dự án chốt: rung màn hình có tùy chọn tắt; icon kỹ năng minimal; VFX dạng hình có viền. Khởi tạo git (baseline `ca6c3f6`). | `docs/VISUAL_OVERHAUL_PLAN.md`, `.gitignore`, `.gitattributes` | — |
| 2026-11-27 | 3.5 Vòng 2 | Pet Soul Redesign: `gfx/SvgLite` (SVG riêng), rig nhiều bộ phận (`gfx/PetRig`, `render/PetRenderer.cpp`), 3 biến thể Red Fox → chủ dự án chọn C "Spirit Ember"; vẽ lại 5 pet còn lại cùng phong cách; HUD và màn chọn pet dùng rig; Graphics Preview trang 5; script sinh SVG trong `tools/`. Commit `eac2b75`. | `assets/svg/pets/**`, `src/gfx/{SvgLite,PetRig}.cpp`, `src/render/{PetRenderer,GalleryScene,CombatRenderer}.cpp`, `src/ui/{HUD,StarterSelect}.cpp` | Chủ dự án duyệt 5 pet còn lại; xem animation chạy thật |
| 2026-11-28 | 3.5 Vòng 4 — D4 | Cobra: R Petrifying Venom (`cone`, tụ lực 0.35 s, quạt 80°, Petrify 1.2/1.4/1.6 s + Poison, dạng Base từ Lv 10); hình Petrify hoàn chỉnh (vỏ đá ink, tinh thể, nứt, vỡ) + âm; VFX v2 cho Venom Shot, Poison status, Poison Orb, Toxic Pool, Venom Curse, Petrifying Venom (14 sprite nọc/đá); 14 âm Cobra tổng hợp; âm lặp theo thời gian gameplay (`SoundLoop`); chọn preset theo nguyên tố; animation rắn ngóc đầu khi tụ R; icon `petrifying_venom.svg`; VFX Lab phím X, `--lab-cast` nhiều phím, `--lab-every`; ảnh chụp tự động không lấy focus bàn phím. 223 test đạt. | `data/{skills,pets}.json`, `src/systems/{SkillSystem,CombatSystem,UnitSystem,VfxLibrary,SkillAudio,SfxSynth,EffectsSystem}.cpp`, `src/render/{VfxRenderer,CombatRenderer,PetRenderer}.cpp`, `src/core/{Game,GameSession}.cpp`, `src/main.cpp`, `assets/svg/vfx/{poison,stone}/*`, `tools/gen_skill_icons.py`, `assets/svg/icons/skills/petrifying_venom.svg`, tests, docs | Chủ dự án đã duyệt hình, animation, âm thanh, hóa đá (2026-11-28); còn chờ duyệt số liệu R |
| 2026-11-27 | 3.5 Vòng 4 — D3 | Red Fox: R Inferno (`nova`, tụ lực 0.35 s, quy tắc hủy đã duyệt, Inferno status, đất cháy 3 s); VFX v2 cho Flame Shot, Burn, Fireball, Flame Wave, Blazing Dash, Inferno (sprite lửa 3 khung, bông lửa, vết cháy, đạn lửa nhiều lớp, vùng tác động lúc tụ lực); 11 âm lửa tổng hợp; icon `inferno.svg`; `--lab-cast`. 209 test đạt. | `data/{skills,pets}.json`, `src/systems/{SkillSystem,CombatSystem,PetController,UnitSystem,VfxLibrary,SkillAudio,EffectsSystem}.cpp`, `src/render/{VfxRenderer,CombatRenderer,GalleryScene}.cpp`, `src/core/{Game,GameSession}.cpp`, `assets/svg/vfx/fire/*`, `assets/svg/icons/skills/inferno.svg`, tests | Chủ dự án xem animation và nghe âm |
| 2026-11-27 | 3.5 Vòng 4 — D2 | Chủ dự án chốt 8 quyết định (R 10/25/40, Mythical chờ Phase 5, Petrify riêng, VFX 2 nhóm, âm CC0 + tổng hợp, tụ lực R 0.35 s, Settings + lưu). Làm: mở khóa R không cần Mythical; status Petrify; VFX v2 (atlas, curves, emitter, decal, shockwave, 4 lớp, quality); rung màn hình; sound bank + mixer + `SfxSynth`; Settings 2 cột + thanh trượt + `saves/settings.json`; VFX Lab `--vfx-lab`; `AUDIO_ASSET_MANIFEST.md`. 200 test đạt. Kỹ năng vẫn dùng hiệu ứng cũ tới D3. | `src/systems/{EffectsSystem,AudioSystem,SfxSynth,SkillAudio,VfxLibrary}.cpp`, `src/render/{VfxAtlas,VfxRenderer,WorldRenderer,CombatRenderer}.cpp`, `src/core/{Game,GameSession,GameSettings}.cpp`, `src/ui/{SettingsMenu,UI,HUD,StarterSelect}.cpp`, `src/combat/StatusEffects.cpp`, `src/entities/Pet.cpp`, `assets/svg/vfx/common/*`, `data/balance.json`, tests | Âm thanh: chủ dự án tự nghe; tụ lực R chờ duyệt quy tắc |
| 2026-11-27 | 3.5 Vòng 4 — D1 | Commit Vòng 3 (`8051222`), tạo nhánh `phase-3.5h-d-complete-skill-vfx-sfx`. Audit VFX/SFX/R: hạt chỉ tròn/vuông; mọi Q/E/F phát `Swing`; đòn đánh thường và va chạm không có âm; R rỗng + chặn Mythical. Đề xuất 6 Ultimate, mốc R, kiến trúc VFX/audio, VFX Lab. Không sửa code. | `docs/SKILL_VFX_SFX_PLAN.md`, `docs/PROGRESS.md`, `DEVELOPMENT.md`, `CLAUDE.md` | Chủ dự án duyệt §6 và §11 |
| 2026-11-27 | 3.5 Vòng 3 | Skill Icon Overhaul. Chủ dự án yêu cầu icon minh họa cartoon fantasy thay cho glyph minimal. Red Fox làm trước và được khen, sau đó làm 5 pet còn lại. Thêm layer cho SvgLite, plate theo nguyên tố, Skill HUD mới (khung bezel, cooldown quét tròn, trạng thái chưa học màu xám, Lv chip, ổ khóa, nút +, hover, tooltip có icon), Graphics Preview trang 6, các cờ dev `--hud-demo`, `--ui-mouse`, `--shot-crop`, `--gallery-pet`, `--gallery-gray`. Không đổi gameplay. | `assets/svg/icons/**`, `tools/gen_skill_icons.py`, `src/gfx/{SkillIcons,SvgLite}.cpp`, `src/ui/{SkillSlot,HUD}.cpp`, `src/render/GalleryScene.cpp`, `src/core/Game.cpp`, `src/main.cpp` | Chủ dự án duyệt 5 bộ icon mới |
| 2026-11-27 | 3 | Starter Pet System: màn chọn pet + nhập tên, 6 pet vẽ mới, pets.json/skills.json (30 kỹ năng), FSM, lệnh click phải/Space, Q/E/F với Indicator/Instant, Skill Point + tooltip, 15 status effect, Training Ground, HUD pet và thanh kỹ năng, 187 unit test. | Xem 3D.4 | Xem 3D.3 |

## D5-B/C/D — 2026-11-29

Đã triển khai Basic/Passive/Q/E/F/R Otter/Pangolin/Cheetah theo yêu cầu làm cả ba; Pangolin R là Earthen Rupture phía trước. Release/Debug520 checks/bản,0 failures. Báo cáo D5 §8 ghi thông số/files/ảnh/âm/giới hạn. Chưa commit, chờ review; chưa mở D6/D7.

## 2026-11-29 — Revision review ba pet / khiên xám

**Revision chủ dự án 2026-11-29 (§9 báo cáo D5):** tăng bong bóng/sỏi Q/E/F/R theo yêu cầu; F Otter hồi máu kèm khiên, R rộng240/tầm560; E Pangolin chia khiên/DEF cho player trong450, R quạt110° tầm340/370/400; R Cheetah5s,11/13/15 đợt đánh mọi địch trong vùng, damage40/50/60 +30%ATK/đợt, Shock0,55s. HUD/thanh trên đầu hiển thị khiên xám từ lượng hấp thụ thật. Các thông số tăng là bản cân bằng thử theo yêu cầu, chờ review. Release/Debug581 checks/bản,0 failures. Chưa commit.

## 2026-11-29 — Khiên bo tròn / Pangolin R

**Review tiếp 2026-11-29:** chủ dự án duyệt các thay đổi ba pet ở §9, yêu cầu khiên liền mạch/bo tròn và R Pangolin choáng lâu hơn một chút. Đã ghép HP/khiên vào cùng silhouette capsule (HUD và thanh trên đầu); tăng Shock R Pangolin lên1/1,2/1,4s (+0,2s/rank). Build Release/Debug và CTest581 checks/bản,0 failures; đã xem ảnh Otter/Pangolin. Chưa commit.

**Chốt review 2026-11-29:** chủ dự án đã duyệt bản cuối và yêu cầu commit. D5-B/C/D (Otter/Pangolin/Cheetah, VFX/SFX/Ultimate), hỗ trợ hồi máu/khiên/DEF, HUD khiên bo tròn liền HP và R Pangolin choáng1/1,2/1,4s được duyệt để ghi Git. Release/Debug581 checks/bản,0 failures. Các dòng chờ review/chưa commit phía dưới là lịch sử; không tự mở D6/D7.

## 2026-11-29 — Phase 4A-1: hạ tầng world v2 + Verdant Forest mẫu

Kế hoạch Phase 4 được duyệt theo đề xuất; nhánh `phase-4a-world-biomes`. Thêm `world/Terrain` (lưới khoảng cách
có dấu sinh từ seed), shader nền, prop/ambient/âm môi trường, minimap tạm, trang Biomes, `--view`, test địa hình.
Giữ số liệu gameplay; nước sâu và biên rừng chặn đường. Release/Debug 762 checks/bản. Chi tiết:
`docs/PHASE_4_PLAN.md` §12, `docs/WORLD_BIOME_DESIGN.md`. Chưa commit, chờ duyệt.

## 2026-11-29 — Phase 4A-2: năm biome còn lại + World Map

Chủ dự án duyệt 4A-1 (suối nhỏ hơn) và yêu cầu làm tiếp. Terrain v2 (trọng số biome, biên thế giới, nước theo biome, đảo + bãi cạn,
sông nối biển, landmark), shader nền 6 biome, 26 loại scenery dữ liệu hoá + art, hạt/ánh sáng/âm theo biome, World Map + khám phá.
Release/Debug 832 checks/bản. Chi tiết `docs/PHASE_4_PLAN.md` §13. Chưa commit, chờ duyệt.
