# PROGRESS.md — Tiến độ thực tế ELYMON

Tiến độ **đã kiểm tra trên mã nguồn và bản build thật**, đối chiếu roadmap `GAME_DESIGN.md` §30 và Design Update 1 §9.
Nhật ký chi tiết các phase cũ: `DEVELOPMENT.md`. Kế hoạch đồ họa: `docs/VISUAL_OVERHAUL_PLAN.md`. Quy tắc mỹ thuật: `docs/ART_DIRECTION.md`.

**Cập nhật:** 2026-11-27, bàn giao sau Vòng 2 (Pet Soul Redesign).
**Việc tiếp theo:** **Vòng 3 — Skill Icon Overhaul** (brief: `VISUAL_OVERHAUL_PLAN.md` §8). Chưa bắt đầu; chờ chủ dự án giao.

---

## 1. Môi trường đã kiểm chứng (máy Windows của chủ dự án)

| Thành phần | Trạng thái |
|---|---|
| Compiler / build | GCC 16.2.0 (MSYS2 UCRT64), CMake 4.5.1, Ninja; preset `mingw-release` và `mingw-debug` |
| raylib | 6.2 (gói MSYS2, **không hỗ trợ SVG** → dự án có `gfx/SvgLite` riêng) |
| Build | release + debug: 0 lỗi, 0 cảnh báo (`-Wall -Wextra -Wpedantic`) |
| Test | `ctest --preset release` đạt (187 kiểm tra, `tests/test_main.cpp`) |
| Chạy | Cửa sổ 1766×993 trên màn 1920×1200. ~140 FPS khi cắm sạc; ~70 FPS khi chạy pin (do Windows giới hạn, không phải code) |
| Git | `master` = baseline `ca6c3f6`. Nhánh hiện tại `phase-3.5h-b-pet-soul` (`f14ab47`, `eac2b75`), chưa merge, chưa có remote |

## 2. Đối chiếu roadmap

| Phase | Trong code | Trạng thái |
|---|---|---|
| 1 Core Engine | Đủ (window, loop, camera, Green Forest, collision, AssetManager, menu) | 🟢 |
| 2 Resources & Equipment | Đủ (gathering, respawn, crafting, hotbar, EXP/Level, tier) | 🟢 |
| 2.1 Design Update 1 (Apple, Apple Crossbow) | Đủ | 🟡 chờ chủ dự án chơi thử |
| 3 Starter Pets + DU1 (Skill Point, Pet EXP, feeding) | Đủ: FSM 7 trạng thái, 30 kỹ năng, 15 status, Training Ground | 🟡 checklist `DEVELOPMENT.md` §3D.6 chờ xác nhận |
| **3.5 Visual Overhaul** | Xem §3 | 🟡 đang làm |
| 4 Combat & Bosses | Chưa có quái/boss; chỉ có mục tiêu Training Ground (`UnitSystem`). `Unit::isBoss`, `Pet::KnockOut` đã sẵn | ⚪ **không bắt đầu khi chưa được yêu cầu** |
| 5 Evolution | Chỉ có nhãn giai đoạn theo level; R luôn khóa | ⚪ |
| 6 Extended Pets | Chưa có (phím P đã khai báo) | ⚪ |
| 7 World Expansion | Chỉ Green Forest (phím M đã khai báo) | ⚪ |
| 8 Final Polish | Chưa có Save/Load; HP player không xuống dưới 1; audio tổng hợp bằng code | ⚪ |

## 3. Phase 3.5 — Visual Overhaul

### 3.1 Lượt 1 (subphase 3.5A/B/C/E) — 🟢 xong
- **Nền tảng (3.5A):**
  - `docs/ART_DIRECTION.md`.
  - Helpers vector trong `gfx/Shapes`: `MakeEllipse`, `SmoothClosed`, `OffsetPolygon`, `ScaleAbout`, `ShadowTone`, `LightTone`.
  - `palette::kInk / kShadowTint / kPetVisualScale`; `DrawSpriteEx`.
  - **Graphics Preview** (`--gallery`) và các tham số dev; chụp màn hình tự động (`--shot`).
- **Player (3.5B):** tóc mái, mầm 2 lá, mắt to, ba lô + cuộn chăn xanh, tay màu da có vòng cổ tay xanh vẽ đè lên đầu, thân nhấp nhô khi đi.
- **Môi trường (3.5E):**
  - Cây là tán cụm lá có bóng riêng (3 biến thể: táo, hoa, sồi); bụi dạng cụm lá.
  - Đá là cụm nhiều mặt (biến thể có rêu).
  - Cây/bụi/đá không xoay; bóng đổ màu rừng.
- **Pet lượt 1 (3.5C):** bản procedural "classic", nay đã được thay ở Vòng 2 (vẫn giữ làm fallback `--pet-variant <pet>=classic`).

### 3.2 Vòng 1 — Visual Audit & Design Planning (3.5H-A) — 🟢 xong
- `docs/VISUAL_OVERHAUL_PLAN.md`:
  - nguyên nhân pet/icon/Fireball/particle/nguyên tố trông thiếu chuyên nghiệp;
  - kiểm kê 6 pet, 30 kỹ năng, 6 nguyên tố;
  - phân tích 3 ảnh tham khảo; các quyết định của chủ dự án.
- Git: khởi tạo repo, `.gitattributes` (LF), `.gitignore`, baseline commit.

### 3.3 Vòng 2 — Pet Soul Redesign (3.5H-B) — 🟢 xong, chờ chủ dự án duyệt 5 pet còn lại
- **Phương pháp mới:** pet vẽ bằng **SVG tự thiết kế** (Bézier, nhiều lớp cel shading clip theo silhouette), nướng thành texture ×6 lúc khởi động, ghép thành **rig nhiều bộ phận** và chạy animation procedural.
- **Red Fox:** làm 3 biến thể (A Ember Kit, B Blaze Runner, C Spirit Ember). **Chủ dự án chọn C**; C là mặc định (A/B vẫn xem được ở Graphics Preview trang 5).
- **"Spirit series" cho 6 pet** (mỗi loài một cấu trúc cơ thể riêng):

| Pet | Thiết kế | Chuyển động riêng |
|---|---|---|
| Red Fox – Spirit Ember (Fire) | Lông vàng hổ phách, mặt nạ kem, vạch đỏ trên má, đốm lửa trên trán, mắt ngọc lam, tai trong phát sáng, đuôi chẻ đôi đầu đỏ | Ngọn lửa trán chập chờn, tai lò xo, đuôi uốn |
| Snowy Owl – Frost Spirit (Ice) | Thân tròn không chân, túm tai tinh thể băng, chevron sương, đĩa mặt hình tim, mắt vàng, cánh rời đầu xanh băng | Cánh vỗ khi chạy, xòe khi cast; xoay đầu ±55° |
| Otter – Tide Spirit (Water) | Thân dài xanh, mặt nạ trắng, đệm ria lớn, mũi xanh đậm, vạch sóng aqua, giọt nước trên trán, mắt mật ong | Nảy tưng; đuôi bánh lái có giọt nước ở chóp |
| Pangolin – Grove Spirit (Earth) | Vảy xếp lớp với khe phát sáng hổ phách, rêu và hoa nhỏ, mõm dài, mắt ngọc bích, móng kem | Nặng, chậm; đuôi vảy 5 đốt |
| Cheetah – Storm Spirit (Lightning) | Thon, đốm, vệt điện xanh hai sườn, tia sét trên trán, vạch nước mắt, mắt xanh điện | Nhanh; đuôi 6 đốt quất mạnh, đầu đuôi có tia điện |
| Cobra – Venom Spirit (Poison) | Cuộn hai tầng, chevron vàng chanh, hoa văn "kính" phát sáng sau mang, mắt khe vàng chanh | Uốn lượn thay vì nảy; lưỡi thè định kỳ (nhanh hơn khi tấn công) |

- **Animation chung (chỉ hình ảnh):**
  - Thở, chớp mắt (đôi khi chớp đôi); đầu xoay trước, thân theo sau; ngó quanh khi đứng yên.
  - Tai lò xo: cụp khi chạy, dựng khi đánh, giật ngẫu nhiên.
  - Đuôi là chuỗi lò xo vẽ uốn cong; chân bước chéo; nảy và co giãn; đầu vươn khi đánh/cast.
  - Mắt focus khi tấn công/cast, happy khi lên cấp.
- **HUD và màn chọn pet** dùng rig mới (`render/PetPortrait.h`, `DrawPetRigStill`).
- **Gameplay không đổi** (bán kính va chạm, AI, kỹ năng, chỉ số). `ctest` đạt.
- **Ảnh** (trong `Claude outputs/`, không nằm trong git):
  - `p35hb_spirit_pets_closeup.png`, `p35hb_spirit_pets_1x.png`, `p35hb_starter_select.png`;
  - `p35hb_ingame_{fox_a,fox_b,fox_c,snowy_owl,cobra}.png`;
  - `p35hb_fox_variants_overview.png`, `p35hb_fox_3x_*.png`.

### 3.4 Vòng 3 — Skill Icon Overhaul — ⚪ TIẾP THEO
Brief đầy đủ: `VISUAL_OVERHAUL_PLAN.md` §8.
- Hiện trạng: 30 icon trong `gfx/PetArt.cpp::SkillIconArt`, glyph chọn theo `behavior`, nên chỉ có khoảng 11 hình khác nhau.
- Mục tiêu đã chốt: glyph minimal **riêng cho từng kỹ năng**, đẹp, rõ ở 48 px.

## 4. Kiến trúc đồ họa hiện tại (tóm tắt)
- `gfx/SvgLite`: parser + rasterizer SVG con. Lớp trong `<g clip-path>` vẽ source-atop (cel shading gọn trong silhouette).
- `gfx/PetRig`: registry rig, đọc `assets/svg/pets/<pet>/<variant>/*.svg`, pivot từ `data-pivot`, tham số chuyển động `RigMotion`.
- `render/PetRenderer.cpp`: `DrawRiggedPet` (lò xo trong `PetAnimState`), `DrawSpriteBent` (đuôi uốn trên dải quad), `DrawPetRigStill` (HUD/thẻ chọn pet).
- Chi tiết và quy ước: `CLAUDE.md` mục "Art pipeline" và "SVG pet rigs".

## 5. Còn thiếu / chưa làm (đồ họa)
| Hạng mục | Ghi chú |
|---|---|
| Icon kỹ năng (Vòng 3) | Spec ở §8 của kế hoạch |
| VFX + Fireball nhiều lớp | Particle v2, emitter, ribbon, decal, VfxDirector, VFX Lab; phong cách "outlined cartoon VFX" (kế hoạch §3.4) |
| Ngôn ngữ hình ảnh nguyên tố cho 30 kỹ năng | Kế hoạch §3.5 |
| Rung màn hình + "Screen Shake: On/Off" trong Settings | Đã chốt (kế hoạch §3.6); chưa code |
| Y-sort thực thể | Pet có thể vẽ sai lớp khi chồng lên player (kế hoạch §3.7) |
| Thanh HP trên đầu làm lại | Hiện vẫn là que màu phẳng |
| Hiệu ứng pet: hit-flash, nhận EXP, ăn táo, hồi sinh, cộng Skill Point | Hiện chỉ dùng effects chung Phase 3 |
| Mục tiêu Training Ground | Vẫn là bia tròn phẳng |
| HUD/hotbar/icon vật phẩm | Giữ nguyên Phase 3 |
| Mặt đất, khúc gỗ, nước, hạt môi trường | Mặt đất vẫn như lượt 1 |
| Dạng Mythical / Awakened của pet | Thuộc Phase 5 |

## 6. Vấn đề cần lưu ý
1. Checklist Phase 3 (`DEVELOPMENT.md` §3D.6) vẫn chờ chủ dự án chơi thử xác nhận.
2. `git config user.name` trên máy đang là chữ mẫu "Tên của bạn" (commit `f14ab47`, `eac2b75` mang tên này). Chỉ sửa khi chủ dự án đồng ý.
3. Chữ "Training Ground" bị bảng tài nguyên góc phải che khi đứng ở spawn (có từ trước).
4. `GalleryScene.cpp` dùng biến tĩnh cấp file cho pose player (chỉ chế độ dev).
5. Màu ink trong SVG là `#2B1D1A`; `palette::kInk` trong code là `#2B211E`. Hai màu gần như trùng nhau; giữ nguyên.
