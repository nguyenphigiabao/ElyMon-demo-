# PROGRESS.md — Tiến độ thực tế ELYMON

Ghi lại tiến độ **đã kiểm tra trên mã nguồn và bản build thật**, đối chiếu với roadmap trong `GAME_DESIGN.md` §30 và Design Update 1 §9. Nhật ký chi tiết các phase cũ vẫn nằm trong `DEVELOPMENT.md`.

**Cập nhật:** 2026-11-27 (tiếp nhận dự án sang Claude Code + Phase 3.5A/B/C/E một phần)

---

## 1. Môi trường đã kiểm chứng (máy Windows của chủ dự án)

| Thành phần | Phiên bản |
|---|---|
| Compiler | GCC 16.2.0 (MSYS2 UCRT64) |
| CMake / Ninja | 4.5.1 / có sẵn trong `C:\msys64\ucrt64\bin` |
| raylib | 6.2 (gói MSYS2, DLL được chép cạnh exe) |
| Build | `cmake --build --preset release` — 0 lỗi, 0 cảnh báo (`-Wall -Wextra -Wpedantic`) |
| Test | `ctest --preset release` — đạt (187 kiểm tra trong `tests/test_main.cpp`) |
| Chạy | Cửa sổ 1766×993 (tự thu nhỏ cho màn 1920×1200), ~141–144 FPS trong game |

Dự án **chưa phải git repository** (xem `DEVELOPMENT.md` §6).

## 2. Đối chiếu roadmap

| Phase | Nội dung roadmap | Thực tế trong code | Trạng thái |
|---|---|---|---|
| 1 Core Engine | CMake, window, loop, movement, mouse aim, camera, Green Forest, collision, AssetManager, Main Menu | Đủ cả (`core/`, `world/`, `ui/MainMenu`) | 🟢 |
| 2 Resources & Equipment | Wood/Stone, gathering, respawn, crafting, hotbar, EXP/Level, tier | Đủ (`ResourceSystem`, `EquipmentSystem`, `CraftingMenu`, `data/equipment.json`) | 🟢 |
| 2.1 Design Update 1 | Apple drop/ăn, Apple hotbar, Apple Crossbow | Đủ (`GameSession`, `items` trong balance.json) | 🟡 code xong, chờ chủ dự án chơi thử |
| 3 Starter Pets | Chọn 6 pet, Follow AI, click phải, AA, Passive, Q/E/F, indicator, status | Đủ (`PetController` FSM 7 trạng thái, `SkillSystem` 30 kỹ năng, 15 status) | 🟡 code xong, checklist 3D.6 chờ xác nhận |
| 3 DU1 | Pet feeding, Pet EXP, Skill Point, Rank scaling, Upgrade UI | Đủ | 🟡 như trên |
| **3.5 Visual Overhaul** | Art direction, preview scene, redesign | Đang làm — xem §3 | 🟡 |
| 4 Combat & Bosses | Quái, spawn, 5 boss, boss bar, kill/assist EXP | Chưa có quái/boss; chỉ có Training Ground (`UnitSystem`) làm mục tiêu. `Unit::isBoss`, `Pet::KnockOut` đã chuẩn bị sẵn | ⚪ |
| 5 Evolution | Awakened/Mythical, Ultimate R | Chỉ có nhãn giai đoạn theo level; R luôn khóa | ⚪ |
| 6 Extended Pets | 18 pet + shop + collection + switching | Chưa có; phím P đã khai báo | ⚪ |
| 7 World Expansion | 6 biome còn lại, map/minimap | Chỉ Green Forest; `Biome.h` có enum; phím M đã khai báo | ⚪ |
| 8 Final Polish | Save/Load, death/respawn, audio đầy đủ | Chưa có Save/Load; HP player không xuống dưới 1; audio tổng hợp bằng code | ⚪ |

## 3. Phase 3.5 — Complete Visual & Art Overhaul

### 3.5A Graphics Foundation — 🟢 xong (chờ duyệt)
- `docs/ART_DIRECTION.md`: bảng màu, viền, ánh sáng, shading, tỷ lệ, animation, môi trường, UI, pipeline, checklist.
- Helpers vector mới trong `gfx/Shapes`: `MakeEllipse`, `SmoothClosed` (Chaikin), `OffsetPolygon` (viền dày đều), `ScaleAbout`, `Translate`, `ShadowTone`, `LightTone`.
- `palette::kInk`, `palette::kShadowTint`, `palette::kPetVisualScale` (1.3).
- `DrawSpriteEx` (squash & stretch, lật gương) trong `render/SpriteDraw.h`.
- `WorldRenderer` tách prop thành `DrawPropShadow / DrawObjectProp / DrawCanopy` + API `Preview*` dùng chung cho gallery.
- **Graphics Preview / Asset Gallery** (`render/GalleryScene`): 4 trang (Characters & Pets, Environment, Items & Icons, Pet Close-ups), zoom 1×/2×/3× + cuộn chuột, kéo chuột phải để pan, ESC về menu. Không đụng `GameSession`.
- Tham số dòng lệnh dev: `--gallery`, `--gallery-page`, `--gallery-zoom`, `--gallery-pan`, `--quickstart <pet>`, `--starter-select`, `--shot <png> --shot-frame <n>` (chụp màn hình tự động rồi thoát).
- Sửa lỗi chụp màn hình: phải `rlDrawRenderBatchActive()` trước `LoadImageFromScreen()` nếu không UI bị mất.

### 3.5B Player — 🟡 lượt 1 xong
- Thân mới: tóc mái lượn sóng + highlight, mầm 2 lá, mắt to có điểm sáng, lông mày, má hồng, tai, rim shading, **ba lô + cuộn chăn xanh**.
- Tay: màu da + vòng cổ tay xanh lá, vẽ **đè lên** mép đầu (trước đây nằm dưới đầu, cùng tông → trông như tai gấu).
- Thân nhấp nhô khi đi. Chưa làm: hiệu ứng hồi máu/bị đánh/lên cấp riêng cho player (dùng effects sẵn có).

### 3.5C Pets — 🟡 lượt 1 xong (6/6 pet)
- Vẽ lại toàn bộ: Red Fox, Snowy Owl, Otter, Pangolin, Cheetah, Cobra (xem bảng nhận diện trong ART_DIRECTION §1).
- Sprite mới tách bộ phận: `<id>_paw` (mọi pet), `<id>_wing` (cú). Dữ liệu lắp ráp/animation: `PetLook` (`gfx/PetArt.h`).
- Animation runtime: thở, chớp mắt, chân bước chéo, nảy, squash & stretch, đuôi, cánh vỗ, rắn uốn, vòng + sao khi lên cấp.
- Hiển thị lớn hơn ×1.3 so với vòng va chạm; bóng và thanh HP pet theo kích thước hiển thị.
- Màn chọn pet và chân dung HUD dùng cùng layout (chân, cánh, gốc đuôi theo `PetLook`).
- Chưa làm: hiệu ứng riêng cho nhận EXP, hồi máu, ăn táo, cộng skill point, hồi sinh (hiện dùng effects chung của Phase 3); pet chưa có hit-flash khi bị đánh.

### 3.5D Mobs & Bosses — ⚪ không áp dụng ở thời điểm này
Dự án chưa có mob/boss (Phase 4). Chỉ có 3 loại mục tiêu Training Ground — **chưa vẽ lại** (vẫn là bia tròn phẳng).

### 3.5E World — 🟡 lượt 1 xong
- Cây: tán cụm lá có bóng từng cụm; 3 biến thể (táo, hoa, sồi xanh đậm); thân có rễ.
- Bụi: cụm lá nhỏ, biến thể có hoa vàng.
- Đá: cụm đá nhiều mặt có vết nứt, biến thể có rêu; sỏi cùng phong cách.
- Cây/bụi/đá vẽ không xoay (ánh sáng nhất quán); gió = trôi + xoay ±1°.
- Bóng đổ màu xanh rừng thay vì đen.
- Chưa làm: mặt đất (patch/lá rụng/cỏ vẫn như cũ), khúc gỗ, nước (chưa có trong game), hạt môi trường.

### 3.5F Items & UI — ⚪ chưa bắt đầu
Icon công cụ/vật phẩm/kỹ năng và HUD giữ nguyên Phase 3.

### 3.5G Final Polish — ⚪ chưa bắt đầu

### 3.5H-A Visual Audit & Design Planning — 🟢 xong (chờ duyệt)
- Phân tích nguyên nhân pet/icon/Fireball/particle/nguyên tố trông thiếu chuyên nghiệp, kiểm kê 6 pet, 30 kỹ năng, 6 nguyên tố. Kế hoạch: `docs/VISUAL_OVERHAUL_PLAN.md` (vòng H-B → H-F).
- Git: khởi tạo repository, thêm `.gitattributes` (LF), `.gitignore` bỏ qua `Claude outputs/` và `.claude/settings.local.json`; baseline commit `ca6c3f6`.

### Ảnh so sánh
`Claude outputs/p35_before_*.png` (trước) và `Claude outputs/p35_after_*.png` (sau): `game`, `gallery_chars`, `gallery_env`, `gallery_items`, `gallery_pets`, cùng `p35_after_game_owl.png`, `p35_after_starter.png`.

## 4. Vấn đề cần lưu ý

1. Checklist Phase 3 (`DEVELOPMENT.md` §3D.6) vẫn chờ chủ dự án chơi thử xác nhận.
2. Trên màn 1920×1200 cửa sổ tự thu về 1766×993 — các screenshot có kích thước này.
3. Chữ "Training Ground" bị bảng tài nguyên góc phải che khi đứng ở spawn (có từ trước).
4. `GalleryScene.cpp` dùng biến tĩnh cấp file cho các pose player (chỉ dùng trong chế độ dev).
5. Chưa có git: nên `git init` trước khi làm tiếp để dễ so sánh/hoàn tác.
