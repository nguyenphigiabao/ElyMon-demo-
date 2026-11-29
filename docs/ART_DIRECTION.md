# ART_DIRECTION.md — ELYMON

Hướng dẫn mỹ thuật chính thức cho Phase 3.5 trở đi. Mọi asset mới (procedural hoặc PNG/SVG) phải theo tài liệu này.
Phong cách: **Premium 2D Top-down Cartoon Vector** — lấy cảm hứng từ cảm giác của Taming.io (bo tròn, viền đậm, màu tươi) nhưng **không sao chép** hình dáng, nhân vật hay asset của game đó.

---

## 1. Bản sắc riêng của ELYMON

| Yếu tố | Quy ước ELYMON |
|---|---|
| Cây | Tán là **cụm lá tròn chồng lớp** (vòng 7–8 cụm + cụm đỉnh), mỗi cụm có bóng riêng. Không dùng tán hình sao/lá phẳng. |
| Đá | **Cụm đá nhiều mặt**: 1 tảng chính + 1–2 tảng nhỏ, mặt trên sáng, mặt bên tối, có vết nứt; biến thể có rêu. |
| Player | "Explorer" đầu tròn, tóc mái lượn sóng, **mầm 2 lá** trên đỉnh, **ba lô + cuộn chăn xanh lá** phía sau, tay màu da có **vòng cổ tay xanh lá**. |
| Pet | **"Spirit series"** (đã duyệt, xem §10c): mỗi pet là linh thú nguyên tố vẽ bằng SVG nhiều bộ phận, có mặt nạ sáng, vạch dấu nguyên tố, một điểm phát sáng, mắt màu tương phản có 2 điểm sáng. |
| Icon kỹ năng | **Icon minh họa cartoon fantasy**, mỗi kỹ năng một chủ thể, cel shading nhiều lớp trên plate theo nguyên tố (Vòng 3, xem §9b). |
| VFX | **Hai nhóm**: năng lượng/chất lỏng phẳng + glow, vật rắn có viền ink (Vòng 4, xem §9c). Nền tảng VFX v2 đã có; preset theo pet làm từ D3. |

## 2. Bảng màu chính

| Vai trò | Màu | Ghi chú |
|---|---|---|
| Ink (viền nhân vật, pet, item, icon) | `#2B211E` (43,33,30) | `palette::kInk` — **một** màu viền duy nhất. Trong file SVG dùng `#2B1D1A` (gần như trùng, giữ nguyên) |
| Viền tán lá | `#1E3E1E` → `#1A361C` | Ink pha xanh lá cho cây/bụi |
| Viền đá | `#342E30` | |
| Viền gỗ | `#3C2816` | `palette::kTrunkOutline` |
| Mặt đất | `#4B7C35` (ground), `#609642`/`#3A662A` (vệt sáng/tối) | `data/balance.json` |
| Tán cây (base/shade/light) | `#74B840` / `#4C8A34` / `#AAD862` | biến thể 0; xem `kTreeTones` |
| Đá (top/side/light) | `#A8A29A` / `#746E6C` / `#CEC8BC` | xám ấm, hợp nền xanh |
| Da Player | `#F4CF98`, tóc `#6B4429` | |
| Bóng đổ mặt đất | `#0E2214` α≈0.30–0.37 | `palette::kShadowTint` — **không** dùng đen thuần |
| Nguyên tố | Fire `#FF7A30`, Ice `#84E0FF`, Water `#3A8CFF`, Earth `#B0804E`, Lightning `#FFD63A`, Poison `#A660E0` | `palette::kFire...` |

Tông bóng/sáng sinh bằng `gfx::ShadowTone()` (nhân với tím lạnh) và `gfx::LightTone()` (pha kem ấm) — không tự chọn màu bóng ngẫu nhiên.

## 3. Ánh sáng

- **Môi trường tĩnh** (cây, bụi, đá, sỏi): ánh sáng **từ trên-trái**. Mảng sáng lệch lên trên-trái, mảng tối/crescent ở dưới-phải. Vì vậy các prop này **luôn vẽ không xoay** (rotation 0); gió chỉ làm lệch vị trí và xoay ±1°.
- **Thực thể xoay theo hướng** (player, pet, công cụ): dùng **dome shading** không phụ thuộc hướng — viền tối quanh mép (rim), lõi màu chuẩn, vệt sheen nhẹ ở giữa. Không bake bóng theo hướng cố định lên sprite xoay.
- Bóng đổ lệch xuống dưới-phải (+x, +y) khoảng 10–18% bán kính.

## 4. Độ dày viền

Đơn vị: world units tại bán kính thiết kế của sprite (camera zoom ≈1.06 khi 1080p).

| Đối tượng | Viền | Trên màn hình |
|---|---|---|
| Player (R 34) | 4.5 | ≈5 px |
| Pet (art R 30, vẽ ×1.3) | 3.2 chính, 2.2 chi tiết | ≈4.4 / 3 px |
| Tay, chân pet | 4.0 / 4.2 (art nhỏ) | ≈3 px |
| Đá (R 50) | 4.2 | 3–5 px tùy kích thước |
| Cây (R 100, vẽ 105–165) | 5.0 | 5–8 px (vật lớn được viền dày hơn) |
| Icon/item | 2.5–3.0 | |

Quy tắc: viền dùng `gfx::OffsetPolygon` (dày đều theo pháp tuyến), không phóng to từ tâm cho hình dài.

## 5. Quy tắc shading

1. Mỗi khối lớn = **ink → shadow tone → base (thu nhỏ/lệch về phía sáng) → highlight nhỏ**.
2. Tối đa 3 tông cho một khối (shade/base/light) + highlight trắng cho mắt/vật bóng.
3. Highlight là hình có chủ đích (elip/crescent), không rải chấm tròn ngẫu nhiên.
4. Chi tiết nội bộ (vân lá, vết nứt, sọc) dùng màu shade của chính khối đó, nét mảnh hơn viền ngoài.

## 6. Tỷ lệ thực thể

| Thực thể | Bán kính va chạm | Bán kính hiển thị |
|---|---|---|
| Player | 34 | 34 (+ ba lô phía sau) |
| Pet | 26–30 (`pets.json`) | ×1.3 = 34–39 (`palette::kPetVisualScale`) |
| Đá | 32–64 | bằng va chạm /0.9 |
| Cây | thân 0.26R | tán 105–165 |
| Bụi | — | 26–44 |

Pet hiển thị lớn hơn vòng va chạm để mặt đọc được ở zoom gameplay; **gameplay không đổi**.
Mắt pet tối thiểu ~4 px bán kính trên màn hình.

## 7. Animation

- Mọi animation dùng delta time / `animTime`, sin, easing; không phụ thuộc FPS.
- **Pet**: thở (scale ±2.5%), chớp mắt 3.4–5.2 s/lần (lệch theo loài), chân bước theo cặp chéo, nảy khi chạy (body nhấc lên, bóng giữ nguyên), squash & stretch dọc thân, đuôi đung đưa (biên độ theo loài), cánh cú vỗ khi di chuyển/tung chiêu, rắn uốn mình thay vì nảy, lunge khi đánh.
- **Player**: thở, tay đung đưa khi đi, thân nhấp nhô nhẹ, animation vung riêng từng công cụ (đã có từ Phase 2).
- **Môi trường**: tán cây trôi nhẹ + thở 0.8%, bụi thở 2%, cỏ đung đưa.
- Biên độ nhỏ, tự nhiên — không phóng đại.

## 8. Phong cách môi trường

- Nền không phẳng: vệt sáng/tối lớn (GroundPatch), lá rụng mờ, cỏ, hoa, sỏi.
- Lớp vẽ: ground → bóng → object (đá, bụi, thân cây, gỗ) → thực thể → tán cây (mờ đi khi player đứng dưới) → thanh máu/chữ nổi.
- Không dùng tileset ô vuông.

### 8c. Năm biome ngoài (Phase 4A-2, chờ duyệt)

- Mỗi biome có nền 2–3 tông riêng, chất lỏng riêng (băng, đầm lầy, biển, dung nham) và tông ánh sáng nhẹ; chuyển tiếp là trộn
  mềm theo trọng số, không có đường ranh thẳng. Bảng chi tiết: `docs/WORLD_BIOME_DESIGN.md` §9.
- Prop ngoài Verdant vẽ trong `src/gfx/BiomeArt.inc` theo cùng quy tắc: ánh sáng trên-trái (đá, tinh thể, xương rồng không xoay),
  cel shading 2–3 tông, ink theo vật liệu (xanh đen cho thông/băng, tím đen cho rừng tối/obsidian, nâu đỏ cho sa thạch, đen cho
  bazan/cây cháy). Vật phát sáng (tinh thể, nấm, khe dung nham) dùng glow cộng màu nhẹ, nhấp nháy chậm.
- Silhouette khác nhau giữa biome: thông = sao nhiều tầng, cây cổ thụ = cụm tán tối có rêu và bào tử, nấm khổng lồ = mũ đốm,
  cọ = lá xẻ toả tròn, xương rồng = khối có gân + gai.

### 8b. Môi trường Phase 4A (Verdant Forest mẫu, đã duyệt 2026-11-29)

- **Nền** vẽ bằng shader từ trường khoảng cách (`render/TerrainRenderer`): mỗi ranh giới là bước khử răng cưa
  → mảng màu phẳng, mép mềm 1 px, không gradient nhoè. Tối đa 3 tông cho mỗi lớp (cỏ sáng/thường/tối, nền rừng
  cụm). Màu ở `balance.json → world.terrain` (`meadow*`, `groveFloor`, `dirt*`, `shore`, `water*`, `foam`, `frontier`).
- **Nước** thuộc nhóm chất lỏng: 3 tông theo độ sâu, vệt sáng trôi, gợn sóng loang từ bờ, đường bọt trắng ngà,
  viền teal tối mảnh thay cho ink. Bờ là dải cát/bùn có vệt ướt.
- **Đường mòn**: viền nâu tối, lõi sáng, đốm nhỏ, cỏ bị giẫm hơi ngả màu đất; bãi trại quanh spawn.
- **Ngoài biên chơi được**: nền tối + tán rừng rậm (prop `WallTree` tối màu hơn, chỉ sồi/bạch dương), xa hơn là
  tán cây do shader vẽ (khối lá tròn, sáng trên-trái). Không có tường thẳng hay khung chữ nhật.
- Prop mới giữ quy tắc §1/§3: ánh sáng trên-trái, không xoay (sậy chỉ lắc nhẹ), ink theo vật liệu
  (`#1E3A2E` sậy/lá súng, ink chung cho quả/bướm). Bạch dương: tán sáng nhiều cụm nhỏ + lá vàng; thân trắng có vết.

## 9. Phong cách UI

- Panel tối bo góc (`ui::theme::kPanel`), viền vàng `kBorder`, chữ kem `kText` có viền ink.
- Icon kỹ năng: xem §9b (icon minh họa trên plate nguyên tố, khung bezel của `ui/SkillSlot`).
- Thanh máu: bo tròn, nền tối, màu theo vai trò (player cam, pet xanh lá, mục tiêu đỏ).
- (Phase 3.5F sẽ nâng cấp HUD/hotbar/inventory theo cùng quy tắc.)

## 9b. Icon kỹ năng (Vòng 3, đã làm)

Chủ dự án đã đổi hướng "glyph minimal" ban đầu sang **icon minh họa cartoon fantasy**. Bộ Red Fox là mẫu chuẩn đã được khen ("đẹp, có hồn, chỉn chu").

- **Một chủ thể duy nhất cho mỗi kỹ năng**, thể hiện đúng chức năng thật. Ví dụ: Fireball có lõi sáng và đuôi sao chổi 3 lưỡi; Blazing Dash là đầu cáo đang lao.
  - Chi tiết vừa đủ, rõ ở 48 px.
  - Không dùng hình học sơ sài (vòng tròn, mũi tên, đường thẳng) làm hình chính. Không dùng emoji.
- **Chủ thể:**
  - Mỗi bộ phận nằm trong một `<g data-layer>`, theo thứ tự: fill → bóng clip trong silhouette → viền ink `#2B1D1A` (5/128).
  - 2–3 tông phẳng của nguyên tố, một lớp bóng phủ bán trong suốt ở phía dưới-phải, một điểm sáng trắng.
  - Thêm 1–3 tia/hạt nhỏ có viền (sao 4 cánh, chấm) để có chuyển động.
- **Plate** (`assets/svg/icons/plates/`):
  - Nền tối theo nguyên tố, có vòm sáng 3 vòng sau chủ thể.
  - Bóng cel ở góc dưới-phải, viền sáng mảnh ở góc trên-trái, viền ink 4.
- **Hình ô theo loại:** Q/E/F/R vuông bo góc, Passive tròn, Basic vát góc.
- **Pet có trong icon** (dash): dùng đúng bảng màu của pet, ví dụ mặt nạ kem và mắt ngọc lam của cáo, đốm và vạch nước mắt của báo.
- **Bảng màu icon theo nguyên tố:** khai báo trong `tools/gen_skill_icons.py` (ICE, WATER, EARTH, BOLT, VENOM); Fire nằm trong các file SVG của Red Fox.
- **Grayscale test:** khi tắt màu vẫn phân biệt được cả 30 icon (Graphics Preview trang 6, phím G).
- **Skill HUD:**
  - Khung bezel 2 tông có viền ink.
  - Cooldown là lớp tối quét theo chiều kim đồng hồ; icon chỉ khử màu một phần nên vẫn nhận ra.
  - Kỹ năng chưa học hiện màu xám.
  - Khi đang ngắm, viền chuyển vàng.

## 9c. VFX (cập nhật Vòng 4, 2026-11-27: hai nhóm)

Chủ dự án duyệt việc chia VFX làm **hai nhóm**, cả hai đều theo phong cách 2D Cartoon Vector (thay quy tắc cũ "mọi thứ đều có viền ink"):
- **Năng lượng và chất lỏng** (lửa, sét, nước, sương độc, sương băng, glow):
  - 2–3 tông phẳng + glow additive có kiểm soát; **không viền ink**.
  - Nếu cần tách khỏi nền cỏ, dùng một viền tối pha màu nguyên tố (ví dụ đỏ sẫm cho lửa).
  - Không lạm dụng neon hay bloom.
- **Vật rắn** (đá, cột đá, tinh thể băng, mảnh vỡ): cel shading + viền ink `#2B1D1A`, giống pet và icon.
- Khói và sương dùng alpha, không viền.
- **Độc (Cobra, D4):** chất lỏng 3 tông xanh chanh `#6FA82A` → `#A6E04A` → `#C8F070`, viền tím đậm `#4E2488` (tách khỏi cỏ, hợp màu Cobra), bọt tím `#7A3FC0`, một điểm sáng trắng. Sương độc là làn dẹt hai lớp (tím thấp, xanh chanh trên), alpha. Glow xanh chanh rất nhẹ. Đá Petrify thuộc nhóm vật rắn: cel shading + ink, sáng trên-trái như đá môi trường. Sprite: `assets/svg/vfx/poison/`, `assets/svg/vfx/stone/`.
- Hiệu ứng phải thể hiện đúng **chất liệu**: lửa ra lửa, băng ra tinh thể, nước ra chất lỏng chuyển động, đất ra đá và bụi, độc ra chất nhầy và khí. Không dùng đốm tròn đơn giản làm hình chính.
- Công cụ: sprite SVG trong atlas VFX (`assets/svg/vfx/`), animated texture, animation procedural, particle v2, shader khi phù hợp, 4 lớp vẽ (Ground / Under / Over / Top).
- Hình nở bằng easeOutBack và tan bằng thu nhỏ + mờ.
- Mỗi kỹ năng có một khoảnh khắc "đỉnh" ngắn, không che gameplay.
- Ngôn ngữ từng nguyên tố (hình khối, chuyển động, bảng màu): `docs/VISUAL_OVERHAUL_PLAN.md` §3.5.
- **Rung màn hình** chỉ cho chiêu nổ/chấn động, có tùy chọn tắt trong Settings (§3.6 của kế hoạch).

## 10. Pipeline asset

- Art được vẽ procedural bằng vector (Bézier/Chaikin, elip, polygon) trong `src/gfx/` và **bake một lần** lúc khởi động thành texture (supersample 2–4×, mipmap, lọc trilinear) qua `AssetManager`. Không load asset trong game loop.
- Thay thế bằng file: đặt PNG nền trong suốt cùng id vào `assets/` (xem README §5). Nếu sau này dùng SVG, giữ file `.svg` nguồn cạnh PNG đã rasterize.
- Kiểm tra mọi asset trong **Graphics Preview**: `ELYMON.exe --gallery` (xem CLAUDE.md).

- **Quy ước file SVG** (đọc bằng `gfx/SvgLite`):
  - Không dùng `<rect>`, cung `A`, gradient, hay hình có lỗ (even-odd).
  - Bóng đặt trong `<g clip-path>` để được cắt gọn trong silhouette.
  - Viền silhouette vẽ cuối cùng.
  - Mở file trong trình duyệt để xem nhanh; kết quả cuối phải kiểm tra trong Graphics Preview.

## 10b. Pet vẽ bằng SVG (Phase 3.5H-B / Vòng 2)

- Pet thế hệ mới vẽ tay bằng SVG trong `assets/svg/pets/<pet>/<biến thể>/`. Mỗi bộ phận là một file riêng: thân, đầu, tai, đuôi, chân, ngọn lửa trên trán, mắt (4 biểu cảm).
- Mỗi bộ phận gồm:
  1. Silhouette Bézier, một màu nền.
  2. Các lớp bóng clip trong silhouette:
     - sườn tối;
     - vùng tối sâu ở mép;
     - sống lưng/đỉnh đầu sáng (ánh sáng chính từ trên xuống);
     - một vệt sáng nhỏ;
     - bóng che khuất ở chỗ nối (cổ, gốc đuôi).
  3. Viền ink stroke 12–13 đơn vị SVG (≈ 3 art unit). Nét lông bên trong mảnh (3.5–4) và **cùng tông** màu lông, không đen.
- Mắt: viền ink → iris 2 tông → con ngươi → 2 điểm sáng trắng.
- Biểu cảm là sprite mắt riêng, không vẽ đè lên đầu.
- Dấu hiệu nguyên tố của mỗi pet phải đọc được ở zoom 1× (ví dụ ngọn lửa trên trán, đuôi lửa).

## 10c. "Spirit series" — phong cách pet đã duyệt (Red Fox C)

Mỗi pet là một **linh thú nguyên tố** với cấu trúc cơ thể riêng (không dùng chung khung rồi đổi màu), nhưng chung các quy ước sau:

1. **Mặt nạ hoặc vùng mặt sáng** để mắt nổi bật: mặt nạ kem (cáo, rái cá, báo), đĩa mặt (cú), mặt nhạt (tê tê).
2. **Vạch dấu nguyên tố không viền**, vẽ như hoa văn trên lông: vạch má/đốm lửa (Fire), chevron sương (Ice), vạch sóng và giọt nước (Water), khe phát sáng và rêu (Earth), vệt điện (Lightning), chevron và hoa văn "kính" (Poison).
3. **Một điểm phát sáng** đặc trưng: tai trong phát sáng, tinh thể băng, giọt nước trên trán, khe vảy hổ phách, tia sét trên trán, mắt và hoa văn mang vàng chanh.
4. **Mắt màu tương phản** với lông: ngọc lam / vàng / mật ong / ngọc bích / xanh điện / vàng chanh. Luôn có 2 điểm sáng trắng.
5. **Đầu tai, đầu đuôi nhuốm màu nguyên tố** khi phù hợp với loài.
6. Chuyển động theo tính cách loài:
   - cú xoay đầu rộng và vỗ cánh;
   - tê tê nặng, chậm;
   - báo nhanh, đuôi quất;
   - rắn uốn mình, thè lưỡi;
   - rái cá nảy tưng;
   - cáo tinh nghịch, ngó quanh.

## 11. Checklist chất lượng (trước khi coi một asset là xong)

### Ghi nhận D5-A — Ice (2026-11-28, chủ dự án đã duyệt hướng hình)

Phản hồi mới nhất: F Owl và R Fox đã được duyệt; chỉ R Owl cần lấp khoảng trống
tới vòng phạm vi. Renderer thêm24 cọc tinh thể mảnh nhiều mặt bao quanh hoa băng,
đầu nhọn tại radius-1px, bung/tan cùng pha R, hiện cả Low. Không phóng hitbox hoặc
đổi hình F. Ảnh đã xem: `Claude outputs/d5a-fracture/r_rim.png`. Âm Q/E/R sửa riêng;
giới hạn video tham chiếu tại báo cáo D5 §6.

Revision theo phản hồi: giữ nét băng mảnh/sắc đã được khen, dời hoa tinh thể về quanh
chính cú, mở bán kính180/200/220 và khoảng trống ở tâm để thấy pet. R cáo đổi thành
cầu lửa lớn có đuôi và các cung lửa xoay, vụ nổ dùng ngôn ngữ VFX Fire đã duyệt;
lửa bám đất, vật cản7s. Icon Inferno vẽ lại thành cầu lửa chéo có đuôi (SVG nguyên
bản viết tay); các icon khác giữ nguyên. Hai R chỉnh sửa chờ review trong game.

Ảnh tham chiếu #1 của chủ dự án: vụ nổ tinh thể nhiều mặt, cyan/teal, rìa tối,
highlight trắng, mảnh văng và sương lạnh. Chuyển thành SVG 2D nguyên bản, không nhúng
ảnh nguồn. Ice tách vật rắn (mặt phẳng cel + viền xanh đậm) và sương/gió (không ink,
alpha nhẹ). Basic=lông băng nhỏ; Q=mũi xuyên; E=dải gió nhiều lớp; F=mặt băng thấp,
trung tâm thoáng; R=hoa tinh thể hai vành lớn, 8+6 cánh. Vỏ Freeze trong suốt vẫn thấy
mục tiêu. Giữ nguyên pet rigs và icon cũ; chỉ thêm icon Glacial Bloom cùng chủ đề.

Ảnh #2 dành cho Water (sóng cuộn, bọt trắng), #3 Lightning (phân nhánh, lõi trắng,
glow xanh ngắn), #4 Earth (cột đá trồi theo vòng, khe nứt/bụi; chuyển sang 2D).
Ba hệ này mới kiểm kê, chưa triển khai. Xem `D5_REMAINING_PETS_AUDIT.md`.

Silhouette nhận ra được khi tô đen? Đẹp khi đứng yên? Viền đều và đúng màu ink? Bảng màu hài hòa? Có ≥2 tông tạo khối? Các bộ phận nối tự nhiên? Animation mượt? Rõ ở kích thước thật (zoom 1×)? Cùng phong cách với phần còn lại? Không clipping/viền răng cưa/halo?
