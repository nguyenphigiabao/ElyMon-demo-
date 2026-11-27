# PROGRESS.md — Tiến độ thực tế ELYMON

Tiến độ **đã kiểm tra trên mã nguồn và bản build thật**, đối chiếu roadmap `GAME_DESIGN.md` §30 và Design Update 1 §9.
Nhật ký chi tiết các phase cũ: `DEVELOPMENT.md`. Kế hoạch đồ họa: `docs/VISUAL_OVERHAUL_PLAN.md`. Quy tắc mỹ thuật: `docs/ART_DIRECTION.md`.

**Cập nhật:** 2026-11-27, Vòng 3 (Skill Icon Overhaul, 3.5H-C) đã làm xong cả 30 icon và Skill HUD. Đang chờ chủ dự án duyệt.
**Việc tiếp theo:** chủ dự án quyết định.

---

## 1. Môi trường đã kiểm chứng (máy Windows của chủ dự án)

| Thành phần | Trạng thái |
|---|---|
| Compiler / build | GCC 16.2.0 (MSYS2 UCRT64), CMake 4.5.1, Ninja; preset `mingw-release` và `mingw-debug` |
| raylib | 6.2 (gói MSYS2, **không hỗ trợ SVG** → dự án có `gfx/SvgLite` riêng) |
| Build | release + debug: 0 lỗi, 0 cảnh báo (`-Wall -Wextra -Wpedantic`) |
| Test | `ctest --preset release` đạt (187 kiểm tra, `tests/test_main.cpp`) |
| Chạy | Cửa sổ 1766×993 trên màn 1920×1200. ~140 FPS khi cắm sạc; ~70 FPS khi chạy pin (do Windows giới hạn, không phải code) |
| Git | `master` = baseline `ca6c3f6`. Nhánh hiện tại `phase-3.5h-b-pet-soul` (`f14ab47`, `eac2b75`, `41f609b`), chưa merge, chưa có remote. Vòng 3 chưa commit |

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

### 3.4 Vòng 3 — Skill Icon Overhaul (3.5H-C) — 🟢 xong, chờ chủ dự án duyệt
- **Yêu cầu mới của chủ dự án** (thay cho hướng "glyph minimal" cũ):
  - Icon minh họa cartoon fantasy vector: cel shading nhiều lớp, viền ink, một chủ thể rõ cho mỗi kỹ năng.
  - Không dùng hình hình học sơ sài.
  - Làm lại cả khu Skill HUD.
- **Quy trình:**
  - Red Fox làm trước và chủ dự án đã khen: "đẹp, có hồn, chỉn chu".
  - Sau đó làm 5 pet còn lại cùng phong cách.
- **Kỹ thuật:**
  - `gfx/SvgLite` có thêm **layer** (`<g data-layer>`): mỗi bộ phận được vẽ ra target riêng rồi ghép lại, nên bóng clip không lem sang bộ phận khác. Thêm hàm `RasterizeToImage`. SVG pet cũ không bị ảnh hưởng.
  - `gfx/SkillIcons` ghép **plate** nền (`assets/svg/icons/plates/<nguyên tố>_<square|round|basic>.svg`) với hình minh họa (`assets/svg/icons/skills/<id>.svg`).
    - Vẽ ở 768 px rồi thu nhỏ còn 384 px để khử răng cưa.
    - Vẫn dùng id sprite `icons/skills/<id>`, nên HUD, màn chọn pet, tooltip và gallery tự nhận icon mới.
    - Kỹ năng không có SVG thì dùng icon procedural cũ làm fallback.
  - Icon Red Fox và plate lửa được vẽ tay. 25 icon còn lại và 15 plate do `tools/gen_skill_icons.py` sinh ra (sửa trong script rồi chạy lại).
- **Hình dạng ô:** Q/E/F/R vuông bo góc, Passive tròn, Basic vát góc.
- **30 icon:**

| Pet | Basic | Passive | Q | E | F |
|---|---|---|---|---|---|
| Red Fox | Tia lửa hình giọt | Dấu chân cáo trên ngọn lửa | Cầu lửa có đuôi sao chổi 3 lưỡi | Quạt lửa có dải nhiệt | Đầu cáo Spirit Ember lao + vệt lửa |
| Snowy Owl | Lông vũ băng đầu tinh thể | Tinh thể tuyết 6 cánh | Mũi băng nhiều mặt + mảnh vụn | Luồng gió xoắn ốc | Nền băng lục giác nứt + 3 cột tinh thể |
| Otter | Bong bóng nước | Giọt nước mang dấu cộng | Cầu nước + đuôi sóng | Sóng cuộn có bọt + dấu cộng | Khiên nước |
| Pangolin | Cục đá có bụi | Các hàng vảy giáp có khe hổ phách | Tảng đá rêu + mây bụi | Khiên đá nhiều lớp + ngọc hổ phách | Mặt đất nứt, đá bắn lên |
| Cheetah | 3 vết vuốt điện | Tia sét + vệt tốc độ | Đầu báo lao + vệt sét | Tia sét nối 3 điểm | Lõi điện bung tia |
| Cobra | Giọt nọc bay | 2 nanh nhỏ nọc | Cầu độc nhỏ giọt | Vũng độc sủi bọt | Mắt rắn khe dọc |

- **Skill HUD** (module mới `ui/SkillSlot`, dùng chung cho HUD và Graphics Preview):
  - Khung bezel 2 tông có viền ink. Nhãn phím Q/E/F/R ở góc trên trái.
  - Rank hiện bằng các vạch dưới ô. Nút + là đồng vàng.
  - Ô kỹ năng chưa học hiện màu xám (shader), kèm chip "Lv N" nếu chưa đủ level.
  - Ô R khóa có ổ khóa vẽ mới.
  - Rê chuột vào ô thì ô nhô lên và phát sáng theo màu nguyên tố. Khi đang ngắm, viền chuyển vàng và nhấp nháy.
  - Tooltip có icon và đường kẻ theo màu nguyên tố.
- **Cooldown:**
  - Lớp tối quét theo chiều kim đồng hồ.
  - Icon chỉ bị khử màu một phần nên vẫn nhận ra được.
  - Số đếm ngược; dưới 1 giây thì hiện số thập phân màu vàng.
  - Lúc hết cooldown có hiệu ứng chớp sáng.
- **Giữ nguyên:** phím, vùng bấm nút +, nâng rank, gameplay, `skills.json`.
- **Graphics Preview trang 6 "Skill Icons"** (`--gallery-page 5`):
  - Đủ 6 pet × 5 icon, kèm ô HUD cỡ thật ở các trạng thái Q sẵn sàng, E cooldown, F chưa học, R khóa.
  - Phím **G**: grayscale test. Phím **Z**: xem một pet ở 256 px và 48 px. Phím **1–6**: chọn pet.
- **Cờ dev mới:**
  - `--hud-demo 1|2`: pet Lv 12, Q/E/F đã học, Q và F đang cooldown; số `2` để Q còn dưới 1 giây.
  - `--ui-mouse X Y`: cố định vị trí chuột của UI để chụp hover/tooltip.
  - `--shot-crop X Y W H [k]`: chỉ chụp một vùng màn hình, phóng to k lần.
  - `--gallery-pet n`, `--gallery-gray`: chọn pet và bật grayscale test cho trang Skill Icons.
- **Kiểm tra:**
  - Build release và debug không lỗi, không cảnh báo. `ctest` đạt ở cả hai bản.
  - 143 FPS trong game.
  - Grayscale test: cả 30 icon vẫn phân biệt được khi tắt màu.
- **Ảnh** (trong `Claude outputs/`):
  - Toàn bộ icon: `p35hc_icons_all.png`, `p35hc_icons_grayscale.png`.
  - Từng pet ở 256 px: `p35hc_focus_0..5.png`.
  - Cận cảnh HUD: `p35hc_hud_fresh.png` (chưa học/Lv/+), `p35hc_hud_cooldown.png`, `p35hc_hud_cooldown_tenths.png`, `p35hc_hud_hover_tooltip.png`.
  - Toàn màn hình: `p35hc_ingame_cobra.png`, `p35hc_starter_select.png`.
  - So sánh với trước: `p35hc_before_hud.png`, `p35hc_before_icons.png`.

## 4. Kiến trúc đồ họa hiện tại (tóm tắt)
- `gfx/SvgLite`: parser + rasterizer SVG con. Lớp trong `<g clip-path>` vẽ source-atop (cel shading gọn trong silhouette). `<g data-layer>` + `RasterizeToImage` ghép từng layer riêng.
- `gfx/SkillIcons`: icon kỹ năng = plate nguyên tố + hình minh họa SVG; `ui/SkillSlot`: vẽ ô kỹ năng (HUD + gallery).
- `gfx/PetRig`: registry rig, đọc `assets/svg/pets/<pet>/<variant>/*.svg`, pivot từ `data-pivot`, tham số chuyển động `RigMotion`.
- `render/PetRenderer.cpp`: `DrawRiggedPet` (lò xo trong `PetAnimState`), `DrawSpriteBent` (đuôi uốn trên dải quad), `DrawPetRigStill` (HUD/thẻ chọn pet).
- Chi tiết và quy ước: `CLAUDE.md` mục "Art pipeline" và "SVG pet rigs".

## 5. Còn thiếu / chưa làm (đồ họa)
| Hạng mục | Ghi chú |
|---|---|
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
2. `git config user.name` nay là `NguyenPhiGiaBao`. Hai commit cũ `f14ab47`, `eac2b75` vẫn mang tên mẫu "Tên của bạn" (giữ nguyên lịch sử).
3. Chữ "Training Ground" bị bảng tài nguyên góc phải che khi đứng ở spawn (có từ trước).
4. `GalleryScene.cpp` dùng biến tĩnh cấp file cho pose player (chỉ chế độ dev).
5. Màu ink trong SVG là `#2B1D1A`; `palette::kInk` trong code là `#2B211E`. Hai màu gần như trùng nhau; giữ nguyên.
