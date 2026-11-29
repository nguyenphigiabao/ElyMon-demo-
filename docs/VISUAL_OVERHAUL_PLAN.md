# VISUAL_OVERHAUL_PLAN.md — Phase 3.5H

**Mới nhất 2026-11-29 — D7 Final QA & Optimization (chủ dự án duyệt và yêu cầu commit):** baseline A–F 60 lượt (capped 140–144 FPS mọi kịch bản; uncapped 815–1109 FPS ≈ 0,9–1,2 ms/frame; không có nút cổ chai), phiên dài 750 s không tăng RAM, UBSan + `_GLIBCXX_ASSERTIONS` sạch. Sửa 5 lỗi: thu nhỏ cửa sổ làm game đứng còn âm lặp vẫn kêu, SFX Volume chưa tác động âm đang phát/tạm dừng, voice tạm dừng bị giành, lượt `--shot`/`--bench` ghi đè `saves/settings.json`, chú thích Gallery. Tối ưu: tổng hợp âm đa luồng (643 → ~354 ms, giống từng sample). Không đổi gameplay/balance/VFX/recipe. Release/Debug **719 checks/bản, 0 failures**. Chưa chạy lại đủ A–F sau sửa (chủ dự án dừng để commit). Chi tiết: `docs/D7_QA_REPORT.md`, `docs/PERFORMANCE_BENCHMARK.md`. Không mở Phase 4/Mythical. Các dòng D6 "chờ review" bên dưới là lịch sử.


Kế hoạch cải tổ hình ảnh pet, icon kỹ năng, hiệu ứng kỹ năng (VFX) và ngôn ngữ hình ảnh nguyên tố.
Viết ở Vòng 1 (3.5H-A); cập nhật trạng thái khi bàn giao sau Vòng 2 (2026-11-27).
**Trạng thái các vòng: §0.3. Brief vòng tiếp theo (Vòng 3 — Skill Icon Overhaul): §8.**
Baseline: commit `ca6c3f6`. Vòng 2: commit `eac2b75` (nhánh `phase-3.5h-b-pet-soul`).

Ràng buộc giữ nguyên: không đổi gameplay, chỉ số, cooldown, EXP, AI, collision, balance. Không pixel art, không 3D, không sao chép asset Taming.io. ≥ 60 FPS.

---

## 0. Nguồn phân tích

- Tài liệu: `CLAUDE.md`, `docs/PROGRESS.md`, `docs/ART_DIRECTION.md`, `DEVELOPMENT.md`.
- Mã nguồn:
  - Pet: `gfx/PetArt.cpp`, `render/CombatRenderer.cpp::DrawPet`.
  - Icon: `gfx/PetArt.cpp::SkillIconArt`.
  - Đạn: `render/CombatRenderer.cpp::DrawProjectiles`, `systems/CombatSystem.cpp` (`SpawnTrail`, `Explode`).
  - Particle: `systems/EffectsSystem.*`, `render/WorldRenderer.cpp::DrawEffectsBelowCanopy`.
  - Chỗ gọi VFX: `systems/SkillSystem.cpp`.
- Hình ảnh:
  - 3 ảnh của chủ dự án (ELYMON hiện tại, Fireball trúng bia, Taming.io biome sa mạc với pet lửa), phân tích ở §0.1.
  - Ảnh tham khảo Taming.io ở yêu cầu trước.
  - `Claude outputs/p35_after_*.png`.

### 0.1 Phân tích 3 ảnh tham khảo (bổ sung 2026-11-27)

**Ảnh 1 — ELYMON hiện tại (đứng ở spawn):**
- Pet cáo đã đọc được hình dáng nhưng chỉ dài bằng khoảng 1 thân player, và các mảng màu bên trong quá nhỏ để thấy ở zoom 1×.
- Khúc gỗ nâu chiếm ưu thế bố cục: nhiều, tương phản mạnh, cùng hướng chéo. Chúng hút mắt hơn cả pet.
- Thanh máu ngay dưới chân player và pet là hai que màu phẳng, trông "debug".

**Ảnh 2 — Fireball trúng bia:**
- Lúc chụp, quả cầu lửa gần như vô hình. Vụ nổ chỉ còn một vòng sáng mờ màu đất và khoảng 15 chấm cam li ti, chìm vào nền cỏ.
- Không có khoảnh khắc "đỉnh": không chớp sáng, không quả cầu bung, không khói, không vết cháy.
- Số sát thương "39" là thứ nổi bật nhất trong khung hình.
- **Lỗi chiều sâu:** pet đang "Holding position" nằm chồng lên player, nhưng thứ tự vẽ cố định (pet trước, player sau) nên trông như dính vào lưng player. Cần sắp xếp theo trục Y (Y-sort) cho các thực thể. Chỉ là thứ tự vẽ, không đổi collision.

**Ảnh 3 — Taming.io (pet lửa "CACTO", biome sa mạc). Đây là phát hiện quan trọng nhất:**
- **Hiệu ứng nguyên tố của họ là hình vector có viền ink**, không phải đám particle phát sáng. Hào quang lửa là một silhouette lớn nhiều cánh lửa: viền nâu đậm dày, cam bão hòa, các giọt vàng có viền bên trong.
- **Particle cũng có viền.** Sao 4–5 cánh trắng viền ink, vòng tròn rỗng viền ink, mảnh vụn viền ink. Vì vậy hiệu ứng **cùng ngôn ngữ** với nhân vật và môi trường, đọc rõ trên mọi nền.
- Tông màu hiệu ứng tối đa 2–3 mảng phẳng (cam / vàng / vàng nhạt), không gradient, không blur.
- Môi trường: đá là khối tròn lớn sáng màu với mảng bóng nâu ở phần dưới. Mọi thứ cùng một độ dày viền, kể cả đạn và hạt.

**Hệ quả cho kế hoạch:** điều chỉnh hướng VFX ở §3.4 thành **"Outlined Cartoon VFX"**.
- Lớp chính của mọi hiệu ứng là hình vector có viền ink, 2–3 tông phẳng.
- Glow additive chỉ là lớp phụ mỏng phía dưới để gợi độ nóng/sáng.
- Đây là ngôn ngữ thị giác, không sao chép: ELYMON dùng hình cánh lửa, tinh thể, giọt… tự thiết kế, không dùng silhouette hào quang 4 cánh của Taming.io.

### 0.2 Quyết định của chủ dự án

1. Đã nhận 3 ảnh tham khảo (phân tích ở §0.1).
2. **Rung màn hình:** có, cho các chiêu gây nổ hoặc chấn động. Phải có tùy chọn tắt trong Settings (§3.6).
3. **Icon kỹ năng:** hình **minimal**, riêng cho từng kỹ năng, chỉn chu và đẹp. Không minh họa chi tiết (§3.3).

### 0.3 Trạng thái các vòng (đánh số theo chủ dự án)

Chủ dự án tự công bố từng vòng và thứ tự. **Không đề xuất thứ tự.** Bảng §5 chỉ liệt kê hạng mục, không phải lịch trình.

| Vòng | Nội dung | Trạng thái |
|---|---|---|
| 1 | Visual Audit & Design Planning (tài liệu này) | 🟢 xong |
| 2 | Pet Soul Redesign: SVG rig, 3 biến thể Red Fox → chọn **C "Spirit Ember"**, áp dụng "Spirit series" cho cả 6 pet | 🟢 xong (chờ chủ dự án duyệt 5 pet còn lại) |
| 3 | Skill Icon Overhaul (3.5H-C): theo yêu cầu mới của chủ dự án, làm icon minh họa cartoon fantasy thay cho glyph minimal của §3.3. Gồm 30 icon SVG, plate theo nguyên tố, Skill HUD mới. Chi tiết: `PROGRESS.md` §3.4 | 🟢 xong (chờ chủ dự án duyệt) |
| — | VFX Foundation + Fireball, ngôn ngữ nguyên tố, rung màn hình + Settings, Y-sort, thanh HP, polish | ⚪ chưa xếp lịch |

## 1. Kiểm kê

### 1.1 Pet (6 starter)

| Pet | Nguyên tố | Basic | Passive | Q | E | F | Mythical (Phase 5) |
|---|---|---|---|---|---|---|---|
| Red Fox | Fire | Flame Shot | Burning Touch | Fireball | Flame Wave | Blazing Dash | Phoenix |
| Snowy Owl | Ice | Frost Feather | Chilling Touch | Ice Shard | Frost Wind | Frozen Field | Frost Dragon |
| Otter | Water | Water Bubble | Healing Spring | Aqua Shot | Healing Wave | Bubble Shield | Leviathan |
| Pangolin | Earth | Stone Toss | Stone Scales | Boulder Shot | Earth Armor | Seismic Pulse | Behemoth |
| Cheetah | Lightning | Electric Claw | Lightning Speed | Thunder Dash | Chain Lightning | Overcharge | Raiju |
| Cobra | Poison | Venom Shot | Toxic Touch | Poison Orb | Toxic Pool | Venom Curse | Hydra |

R (Ultimate) chưa có, luôn khóa đến Phase 5.

### 1.2 Kỹ năng (30) và hình ảnh hiện tại

| Behavior | Kỹ năng | Hình ảnh hiện tại |
|---|---|---|
| basicRanged | Flame Shot, Frost Feather, Water Bubble, Stone Toss, Venom Shot | Đạn `Orb/Feather/Bubble/Stone/Venom`. Fireball và Flame Shot dùng **cùng** kiểu `Orb` |
| basicMelee | Electric Claw | Hình nón chớp 0.18 s + 1 tia sét ngắn |
| passive | 6 kỹ năng | Không có VFX riêng, chỉ có chấm trạng thái trên mục tiêu |
| projectile | Fireball, Ice Shard, Aqua Shot, Boulder Shot, Poison Orb | Đạn theo nguyên tố + 1 particle vệt mỗi 2 frame + nổ = 1 vòng + 18 hạt |
| cone | Flame Wave, Frost Wind | 1 hình quạt phẳng mờ dần + 26 hạt |
| dash | Blazing Dash, Thunder Dash | 3 vòng tròn mờ sau pet, vệt lửa = vùng đất nhỏ |
| groundZone | Frozen Field, Toxic Pool | Vòng tròn mờ + 6 vết nứt thẳng / bong bóng vòng |
| selfPulse | Seismic Pulse | 2 vòng + hạt |
| healAllies / shieldAllies / selfBuff | Healing Wave, Bubble Shield, Earth Armor, Overcharge | Vòng + hạt cùng một kiểu |
| chainLightning / targetDebuff | Chain Lightning, Venom Curse | Polyline gấp khúc ngẫu nhiên 2 lớp / tia + vòng |

### 1.3 Nguyên tố

- 6 nguyên tố cơ bản đang dùng: Fire, Ice, Water, Earth, Lightning, Poison.
- 6 nguyên tố Mythical đã khai báo (Magma, Glacial, Tidal, Quake, Thunder, Blight) nhưng chưa dùng đến Phase 5.
- Mỗi nguyên tố hiện chỉ là **một cặp màu** (`CombatSystem::ElementColor/ElementAccent`), áp lên các hình giống hệt nhau.

## 2. Nguyên nhân đồ họa trông thiếu chuyên nghiệp

### 2.1 Pet: "như vẽ bằng Paint"

1. **Silhouette ghép từ hình học hoàn hảo.**
   - Mọi bộ phận là elip, hình tròn hoặc `MakeLeaf` đối xứng tuyệt đối. Không có đường cong vuốt nhọn, búi lông, độ bất đối xứng hay độ căng của nét.
   - Mắt người xem nhận ra ngay "hình tròn + hình elip", nên trông như clip-art.
2. **Nét viền đồng đều và "dán chồng".**
   - Mỗi bộ phận có viền ink riêng cùng độ dày, nên đầu, má, tai trông như **sticker xếp chồng**.
   - Vẽ vector chuyên nghiệp dùng viền ngoài dày, còn nét bên trong mảnh hơn và **cùng tông màu lông** (không đen). Nét cũng nên thuôn ở đầu mút.
3. **Shading không mô tả khối.**
   - "Dome shading" hiện tại là bản thu nhỏ đồng tâm của chính hình đó, đọc ra như một viền trong, không thấy khối.
   - Thiếu bóng che khuất (occlusion) nơi đầu chồng lên thân hoặc tai chồng lên đầu.
   - Thiếu mảng sáng có hình dạng (crescent) và rim light.
   - Nguyên nhân kỹ thuật: painter hiện không **cắt (clip) mảng bóng theo silhouette**, nên chỉ vẽ được các hình nằm gọn bên trong.
4. **Khuôn mặt chung một công thức.**
   - Cả 6 pet dùng chung `BigEye`, cùng vị trí highlight. Không có lông mày, miệng hay biểu cảm.
   - Mắt chiếm khoảng 10–15% chiều ngang đầu, trong khi creature của Taming.io chiếm 20–30%. Mặt nhỏ thì cá tính yếu.
5. **Animation chỉ biến đổi cả khối.**
   - Chỉ có thở, nảy và co giãn của cả sprite, cộng với đuôi xoay quanh gốc và chớp mắt.
   - Không có chuyển động phụ (tai giật, búi lông rung, đuôi nhiều đốt uốn lượn) và không có anticipation/follow-through khi đánh.
   - Không có hành vi idle mang cá tính, ví dụ cáo ngó quanh, cú nghiêng đầu, rái cá chải lông, rắn thè lưỡi.
   - Khuôn mặt không đổi theo trạng thái (tấn công, bị đánh, vui khi được cho ăn).

### 2.2 Icon kỹ năng Q/E/F/R

- 30 icon nhưng chỉ có khoảng **11 hình glyph khác nhau**, vì glyph chọn theo `behavior` chứ không theo kỹ năng:
  - Fireball, Ice Shard, Aqua Shot, Boulder Shot và Poison Orb là **cùng một hình kính lúp**, chỉ đổi màu.
  - Sáu passive đều là ngôi sao.
- Nền là ô bo góc phẳng với một dải sáng nửa trên. Glyph một màu kem, không viền tông, không khối, không minh họa chủ thể (lửa, băng, sóng…).
- Không có khung theo nguyên tố, nên không nhận ra kỹ năng khi chỉ nhìn liếc.

### 2.3 Fireball

- **Hình đạn:** quả cầu lửa = 1 sprite glow tròn (alpha 0.45) + 1 hình tròn viền + 1 hình tròn nhỏ bên trong.
  - Đứng yên, không xoay, không chập chờn, không có lưỡi lửa, không có lõi trắng nóng.
  - Giống hệt đạn thường Flame Shot, chỉ to hơn.
- **Vệt (`SpawnTrail`):** 1 hạt tròn phẳng mỗi 2 frame. Không có đuôi sao chổi liền mạch, không tàn lửa bay lên, không khói.
- **Nổ (`Explode`):** 1 vòng phẳng + 18 hạt tròn. Thiếu chớp sáng, quả cầu nổ bung, khói, tàn lửa và vết cháy trên đất.
- **Không có additive blending** ở bất kỳ đâu trong game (không có `BeginBlendMode`), nên lửa không thể "phát sáng".

### 2.4 Particle system

| Thiếu | Hệ quả |
|---|---|
| Chỉ 2 hình: tròn phẳng, vuông | Không có tia lửa, tàn, khói, bông tuyết, giọt nước, bụi |
| Màu cố định lúc sinh, alpha tuyến tính | Không có gradient theo vòng đời (trắng → vàng → cam → khói) |
| Không có blend mode | Không phát sáng, không chồng lớp sáng/tối |
| Không trọng lực, xoáy, nổi lên; drag cố định 3.5 | Mọi hạt chuyển động giống nhau: bung ra rồi dừng |
| Không kéo giãn theo vận tốc | Tia lửa/tốc độ trông như chấm |
| Chỉ có `Burst` một lần, không có emitter liên tục | Không có hào quang hoặc vệt bám theo vật thể |
| Một lớp vẽ, vẽ **trước** tán cây | Hiệu ứng bị tán cây che. Không có decal mặt đất, không có lớp trên cao |
| Code gameplay tự cấu hình màu/tốc độ hạt | VFX nằm rải rác trong `SkillSystem` và `CombatSystem`, khó nâng cấp đồng bộ |

### 2.5 Ngôn ngữ nguyên tố

Cùng một hình dạng (vòng, hạt tròn, hình quạt) cho mọi nguyên tố, chỉ khác màu. Một nguyên tố cần riêng **hình khối, chuyển động, chất liệu và âm hưởng thị giác**, chứ không chỉ màu.

## 3. Hướng cải tổ từng hệ thống

### 3.1 Nền tảng kỹ thuật vẽ vector (dùng chung cho pet, icon, VFX)

1. **Clip-to-shape shading.**
   - Trong render texture lúc bake, dùng blend factor tùy chỉnh của rlgl (`rlSetBlendFactors` + `BLEND_CUSTOM`, tương đương "source-atop") để mảng bóng/sáng chỉ hiện ở nơi đã có màu của bộ phận.
   - Từ đó vẽ được crescent shadow, occlusion và rim light đúng chuẩn cel shading.
2. **Đường path kiểu SVG.**
   - Thêm bộ đọc chuỗi path (`M L C Q Z`), làm phẳng đường Bézier thành polygon.
   - Có thể phác hình trong Inkscape rồi dán dữ liệu `d=` vào code. Vẫn là art gốc, vẫn bake procedural, giữ được chuỗi path làm "SVG source".
3. **Nét thuôn (tapered stroke).** Hàm vẽ polyline có độ dày thay đổi, dùng cho nét trong, râu, vân lông, vệt lửa và tia sét.
4. **Gradient.** Gradient tuyến tính và radial nướng vào texture, dùng cho nền icon, glow và lõi phép.

### 3.2 Pet: "rig" bộ phận + nghệ thuật lượt 2 — 🟢 đã thực hiện ở Vòng 2

> Đã làm bằng SVG tự thiết kế + `gfx/SvgLite` (clip shading source-atop) + `gfx/PetRig` + `render/PetRenderer.cpp`.
> Đã có: lò xo cho tai và đuôi, đuôi uốn, 4 biểu cảm mắt, ngó quanh khi đứng yên, cánh cú, rắn uốn mình/thè lưỡi.
> Chưa làm: miệng/lông mày theo trạng thái, hành động idle riêng phức tạp (chải lông, cuộn người), hit-flash, anticipation trước đòn đánh.
> Phong cách đã duyệt: "Spirit series" (`ART_DIRECTION.md` §10c).

- **Rig dữ liệu (`PetRig`, mở rộng `PetLook`):**
  - Mỗi pet gồm các bộ phận bake riêng, mỗi bộ phận có pivot: thân, đầu, tai trái/phải, má hoặc búi lông, đuôi nhiều đốt, chân, cánh, mào.
  - **Spring dynamics** (lò xo giảm chấn) cho tai, búi lông và chuỗi đốt đuôi. Chuyển động phụ tự sinh khi pet quay, tăng tốc hoặc dừng.
- **Biểu cảm:**
  - Trạng thái mắt: mở, chớp, vui (^ ^), tập trung (mí hạ khi tấn công), đau (> <, kèm hit-flash), ngủ gà khi đứng yên lâu.
  - Miệng nhỏ, lông mày.
  - Chỉ đọc các trạng thái sẵn có (`attackAnim`, `castAnim`, `levelUpGlow`, thời gian đứng yên…), **không đổi logic**.
- **Idle cá tính** (sau 3–6 s đứng yên):

| Pet | Idle |
|---|---|
| Red Fox | Ngó trái phải, đuôi quét vòng |
| Snowy Owl | Nghiêng đầu, xù lông |
| Otter | Chải râu, xoay vòng nhỏ |
| Pangolin | Cuộn nửa người, thở chậm |
| Cheetah | Duỗi người, tia điện lóe dọc sống lưng |
| Cobra | Thè lưỡi, lắc mang |

- **Nghệ thuật lượt 2:**
  - Silhouette vẽ bằng path Bézier có búi lông và đầu nhọn.
  - Đầu to hơn (≈ 55–60% chiều dài thân), mắt 20–25% chiều ngang đầu và có iris theo nguyên tố.
  - Viền ngoài 3.6, nét trong 1.4–1.8 cùng tông lông.
  - Bóng clip theo hình, occlusion dưới đầu, rim light theo màu nguyên tố.
- **Cử chỉ chiến đấu:** anticipation (lùi nhẹ 60 ms), strike (vươn), follow-through (lắc đuôi). Mỗi nguyên tố có "tell" riêng, ví dụ cáo phồng đuôi lửa, cú dang cánh.

### 3.3 Icon kỹ năng: glyph minimal riêng cho từng kỹ năng (đã chốt)

Phong cách: **một biểu tượng duy nhất, rõ ở 48 px, có chủ đích**.

- **Glyph:**
  - Silhouette đơn giản vẽ bằng path, viền ink 2.5.
  - Tối đa 2 tông: kem + một tông sáng của nguyên tố, cộng 1 điểm nhấn trắng nhỏ.
  - Glyph chiếm khoảng 62% ô, căn giữa quang học (không căn giữa hình học).
- **Nền:**
  - Ô bo góc màu nguyên tố, chỉ 2 mảng phẳng: nửa trên sáng hơn 8%.
  - Viền trong mảnh tông tối và viền ink ngoài.
  - Không dùng gradient nhiều màu, không khung trang trí.
- **Phân biệt loại:**
  - Q/E/F: ô vuông bo góc.
  - Passive: ô tròn.
  - Basic: ô vuông nhỏ hơn có góc vát.
- **Kỹ thuật:**
  - Bake 128 px có mipmap. Giữ id sprite `icons/skills/<id>` và hành vi HUD (cooldown, rank, phím).
  - Kiểm tra bằng **grayscale test**: tắt màu vẫn phân biệt được 30 icon.
- Bảng dưới là **chủ thể của glyph**, vẽ ở mức tối giản.

| Kỹ năng | Glyph minimal |
|---|---|
| Fireball | Cầu lửa có đuôi sao chổi chéo |
| Flame Wave | Quạt 3 lưỡi lửa |
| Blazing Dash | Bóng cáo lao kèm vệt lửa |
| Ice Shard | Mũi băng 3 mặt |
| Frost Wind | Luồng gió xoắn có bông tuyết |
| Frozen Field | Mặt băng nứt hình lục giác |
| Aqua Shot | Giọt nước tốc độ |
| Healing Wave | Sóng + dấu cộng |
| Bubble Shield | Khiên bong bóng |
| Boulder Shot | Tảng đá bay có vệt bụi |
| Earth Armor | Giáp vảy đá |
| Seismic Pulse | Mặt đất nứt tỏa vòng |
| Thunder Dash | Bóng báo + tia |
| Chain Lightning | Tia nối 3 điểm |
| Overcharge | Pin/lõi điện tràn |
| Poison Orb | Cầu độc nhỏ giọt |
| Toxic Pool | Vũng sủi bọt |
| Venom Curse | Con mắt rắn tím |

Passive và basic mỗi cái một minh họa nhỏ (móng, giọt, lông, vảy…).

### 3.4 VFX: hệ thống nhiều lớp, phong cách "Outlined Cartoon VFX"

Nguyên tắc (theo §0.1):

1. **Lớp chính:** hình vector có viền ink (cánh lửa, tinh thể, giọt, mảnh đá, tia, bọt), 2–3 tông phẳng, cùng độ dày viền với nhân vật.
2. **Lớp phụ:**
   - Glow additive mỏng dưới chân hiệu ứng để gợi nhiệt và ánh sáng.
   - Khói và sương dùng alpha, không viền.
3. **Hạt nhỏ** (sao, vòng, mảnh): có viền khi ≥ 6 px trên màn hình, không viền khi nhỏ hơn.
4. Hình nở bằng easeOutBack và tan bằng thu nhỏ + mờ. Không dùng blur.

- **Particle v2.** Hạt có:
  - Sprite hạt bake sẵn: soft dot, spark streak, ember, smoke puff, flame tongue, snowflake, crystal shard, droplet, bubble, dust, debris, leaf, star, ring.
  - Blend: alpha hoặc additive.
  - Gradient màu 3 điểm, đường cong size và alpha.
  - Trọng lực, nổi lên, drag và xoáy (turbulence) riêng.
  - Xoay, kéo giãn theo vận tốc, và lớp vẽ: decal mặt đất / dưới thực thể / trên thực thể / trên tán cây.
- **Emitter liên tục** gắn vào đạn, vùng đất, pet và trạng thái. Tốc độ sinh tính theo thời gian (frame-rate independent).
- **Ribbon trail:** lịch sử vị trí đạn vẽ thành dải thuôn có gradient, cho đuôi sao chổi và vệt dash.
- **Decal mặt đất có tuổi thọ:** vết cháy, sương băng, vũng nước, vết nứt, vệt độc.
- **Lớp tách gameplay ↔ VFX:**
  - `SkillSystem` và `CombatSystem` chỉ phát **sự kiện ngữ nghĩa**, ví dụ `Vfx::Cast{skill, element, pos, dir}`, `Vfx::Impact{…, radius}`, `Vfx::ZoneTick`, `Vfx::Heal`, `Vfx::LevelUp`.
  - `VfxDirector` (phía render) chọn preset theo nguyên tố/kỹ năng. Thay đúng các chỗ gọi `Burst/Ring/Cone/Bolt` hiện có, 1:1, không đụng logic. `ctest` sẽ chứng minh gameplay không đổi.
- **Hiệu năng:**
  - Pool cố định khoảng 2 000 hạt, cull ngoài màn hình.
  - Gom vẽ theo blend mode (≤ 6 lần đổi blend/frame), không cấp phát mỗi frame.
  - Giữ `SetDensity` cho Settings.

**Mẫu chuẩn Fireball** (vertical slice, làm đầu tiên):

| Lớp | Nội dung |
|---|---|
| 1. Glow dưới | Additive mỏng, chập chờn ±8%, bán kính ×2.2 (lớp phụ) |
| 2. Đuôi | Chuỗi 5–7 "cụm lửa" **có viền ink** nhỏ dần phía sau, cộng ribbon cam mảnh bên dưới |
| 3. Thân lửa | Cầu lửa có viền ink: 5–6 cánh lửa cong hướng ngược vận tốc, xoay lệch pha, co giãn. 3 tông: đỏ cam / cam / vàng |
| 4. Lõi | Giọt vàng nhạt có viền trong mảnh, highlight trắng nhỏ, nhấp nháy |
| 5. Tàn lửa | Cánh lửa nhỏ / sao 4 cánh có viền, bong ra, bay lên và chậm dần |
| 6. Khói | Cụm tròn xám ấm alpha, không viền, phình rồi tan |
| Lúc bắn | Cánh lửa bung nhỏ ở miệng cáo + 4–6 tàn lửa hình nón |
| Lúc nổ | Chớp trắng 60 ms → bông lửa có viền nở theo easeOutBack (8 cánh, 3 tông) → vòng xung kích có viền, thuôn dần → 12–18 tàn lửa có viền + 6 hạt nhỏ không viền → 4–6 cụm khói → vết cháy trên đất mờ dần trong 1.5 s → **rung màn hình** (§3.6) |

### 3.5 Ngôn ngữ hình ảnh nguyên tố

| Nguyên tố | Hình khối | Chuyển động | Hạt đặc trưng | Bảng màu (lõi → chính → bóng → điểm nhấn) | Decal / trạng thái |
|---|---|---|---|---|---|
| Fire | Lưỡi lửa giọt nước, cong mềm | Bốc lên, chập chờn nhanh | Ember, flame tongue, khói | `#FFF6D0` → `#FFB23A` → `#E8501E` → khói `#5A3A34` | Vết cháy, lửa nhỏ nhảy trên mục tiêu |
| Ice | Góc cạnh, tinh thể, lục giác | Thẳng, sắc, rồi trôi chậm | Mảnh tinh thể, bông tuyết, sương | `#FFFFFF` → `#9EEBFF` → `#3C8FD8` → glint trắng | Mặt băng nứt, khối băng trong suốt có cạnh |
| Water | Tròn, dải sóng | Uốn lượn, có trọng lực | Giọt, bong bóng, gợn | `#E8FFFF` → `#5FD3F0` → `#2A6FD0` → bọt trắng | Vũng nước, gợn tròn lan |
| Earth | Khối đa giác thô, nặng | Rơi, nảy, rung | Mảnh đá, bụi, rêu | `#F2D9A6` → `#B98A52` → `#6E4A2C` → xanh rêu `#7DB64A` | Vết nứt, bụi bốc |
| Lightning | Zigzag có nhánh | Tức thời, nhấp nháy 30 ms, dư ảnh | Spark streak, hồ quang | `#FFFFFF` → `#FFE45C` → `#E0A020` → xanh điện `#8AE6FF` | Hồ quang nhảy trên mục tiêu |
| Poison | Giọt nhầy, bọt | Sủi, nhỏ giọt, trôi chậm | Bong bóng vỡ, giọt, sương độc | `#F4FFB0` → `#A6E04A` → `#7A3FC0` → tím đậm `#3E1F66` | Vũng sủi bọt, giọt nhỏ trên mục tiêu |

Quy tắc chung:

- Lõi luôn sáng nhất và dùng additive. Khói và bóng dùng alpha. Hạt nhỏ dần về cuối đời.
- Mỗi kỹ năng có 1 khoảnh khắc "đỉnh" rõ ràng (cast / impact) rồi tan nhanh, để không che màn hình.

### 3.6 Rung màn hình (đã chốt)

- **Áp dụng cho các chiêu gây nổ hoặc chấn động:**

| Kỹ năng | Lúc rung | Cường độ |
|---|---|---|
| Fireball | Nổ | Vừa |
| Poison Orb | Nổ | Nhẹ |
| Boulder Shot | Trúng (đẩy lùi) | Vừa |
| Seismic Pulse | Phát xung | Mạnh, cao nhất |
| Blazing Dash, Thunder Dash | Kết thúc lao | Nhẹ |
| Chain Lightning | Phóng | Rất nhẹ, ngắn |

Không rung cho đòn thường, buff, hồi máu, vùng đất kéo dài.

- **Kỹ thuật:**
  - "Trauma" 0–1 cộng dồn, có giới hạn trên. Độ lệch = trauma² × biên độ tối đa (khoảng 10 px offset, 0.6° xoay).
  - Nhiễu mượt theo thời gian (không random từng frame). Tắt dần theo `dt`.
  - Chỉ dịch **offset vẽ** của camera; vị trí camera, chuyển đổi chuột sang world và gameplay không đổi.
  - Bỏ qua khi nguồn nổ ở ngoài màn hình.
- **Settings:**
  - Thêm `GameSettings::screenShake` (mặc định bật) và một dòng **"Screen Shake: On/Off"** trong `SettingsMenu`, cạnh "Skill Casting".
  - Lưu vào file thuộc Phase 8 (Save System), giống các tùy chọn hiện có.

### 3.7 Chiều sâu thực thể

- Y-sort pet, player và các mục tiêu (sau này là quái) theo `position.y` trong một lớp vẽ chung. Sửa lỗi pet chồng lên player ở ảnh 2.
- Thanh HP trên đầu làm lại theo cùng ngôn ngữ: viền ink, bo tròn, có vạch ngăn và dải sáng mảnh phía trên.

## 4. Module cần sửa hoặc mở rộng

| Module | Thay đổi | Ảnh hưởng gameplay |
|---|---|---|
| `gfx/Shapes.*` | + path parser SVG, tapered stroke, gradient, helper clip-shading | Không |
| `core/AssetManager.*` | Bake hỗ trợ blend tùy chỉnh. Icon bake ở độ phân giải cao hơn | Không |
| `gfx/PetArt.cpp` | Tách: `gfx/PetArt.cpp` (pet + rig), **mới** `gfx/SkillIconArt.cpp`, **mới** `gfx/VfxArt.cpp` (sprite hạt, lưỡi lửa, tinh thể…) | Không |
| `include/gfx/PetArt.h` | `PetLook` → `PetRig` (bộ phận, spring, biểu cảm, idle) | Không |
| `systems/EffectsSystem.*` | Particle v2, emitter, ribbon, decal. Giữ API `Burst/Ring/Cone/Bolt` để tương thích | Không (RNG riêng) |
| **mới** `render/VfxDirector.*` | Bảng preset theo nguyên tố/kỹ năng, nhận sự kiện VFX | Không |
| `render/CombatRenderer.cpp` | Vẽ đạn nhiều lớp, ribbon, status visual mới, pet rig | Không |
| `render/WorldRenderer.cpp` | Thêm lớp: decal mặt đất, VFX dưới/trên thực thể, VFX trên tán cây. Gom theo blend mode | Không |
| `systems/SkillSystem.cpp`, `CombatSystem.cpp` | **Chỉ** thay các lời gọi `effects.*` bằng sự kiện VFX, đúng vị trí cũ | Không (có `ctest` bảo vệ) |
| `world/CameraController.*` | Rung màn hình thuần hình ảnh (offset render, trauma), §3.6 | Không |
| `core/GameSettings.h`, `ui/SettingsMenu.cpp` | + `screenShake` và dòng "Screen Shake: On/Off" | Không |
| `render/GalleryScene.*` | + trang **VFX Lab**: bắn thử từng kỹ năng / nguyên tố lên mục tiêu giả, quay chậm 0.25×, xem từng lớp | Không |
| `docs/ART_DIRECTION.md` | Thêm mục VFX và nguyên tố theo bảng §3.5 | — |

## 5. Hạng mục còn lại (thứ tự do chủ dự án quyết định)

| Hạng mục | Nội dung | Tiêu chí hoàn thành | Trạng thái |
|---|---|---|---|
| Pet lượt 2 | Rig SVG, lò xo, biểu cảm, Red Fox mẫu → 5 pet còn lại | Silhouette rõ, đứng yên vẫn "sống", không clipping | 🟢 Vòng 2 |
| Icon kỹ năng | 30 icon minh họa + plate theo nguyên tố + phân biệt Q/E/F, passive, basic + Skill HUD | Rõ ở 48 px, không trùng hình, qua grayscale test | 🟢 Vòng 3 |
| VFX Foundation + Fireball | Particle v2 (hình có viền + glow phụ), emitter, ribbon, decal, lớp vẽ, VfxDirector, VFX Lab, Fireball 6 lớp + cast + impact | Fireball đọc rõ trên nền cỏ; ≥ 60 FPS khi bắn liên tục; `ctest` đạt | ⚪ |
| Ngôn ngữ nguyên tố | Áp §3.5 cho 30 kỹ năng: đạn, nón, dash, vùng đất, buff/heal/shield, chain, debuff, status | Nhận ra nguyên tố khi tắt màu | ⚪ |
| Rung màn hình + Settings | §3.6 | Chỉ chiêu nổ/chấn động; tắt được trong Settings | ⚪ |
| Y-sort + thanh HP | §3.7 | Pet/player không chồng sai lớp | ⚪ |
| Polish | Hiệu năng, regression, tài liệu | 60+ FPS khi nhiều kỹ năng cùng lúc | ⚪ |

## 6. Rủi ro và cách kiểm soát

- **Additive trên nền cỏ sáng dễ cháy trắng:** giới hạn alpha lõi, dùng khói và viền tối làm nền tương phản.
- **Hiệu ứng che gameplay:** giữ thời gian đỉnh ngắn, alpha vùng đất ≤ 0.35, hạt nhỏ dần. Indicator kỹ năng luôn vẽ trên cùng.
- **Hiệu năng:** pool cố định, gom blend, cull, đo FPS trong VFX Lab với 10 kỹ năng đồng thời.
- **Lệch gameplay:** chỉ thay lời gọi VFX. Không đổi thứ tự, điều kiện hay giá trị gameplay. `ctest` + so sánh số sát thương trong Training Ground.
- **Bản quyền:** mọi hình dạng tự thiết kế. Taming.io chỉ là tham khảo về mức độ hoàn thiện (nhiều lớp, glow, chất liệu), không dùng hình dáng, màu chủ đạo hay asset của họ.

## 7. Câu hỏi cần chủ dự án xác nhận

1. ~~Gửi lại 3 ảnh tham khảo~~ → đã nhận (§0.1).
2. ~~Rung màn hình~~ → có, cho chiêu nổ/chấn động, có tùy chọn tắt (§3.6).
3. ~~Kiểu icon~~ → glyph minimal riêng từng kỹ năng (§3.3).
4. ~~Thứ tự vòng~~ → chủ dự án tự công bố từng vòng (Vòng 2 = Pet Soul Redesign, Vòng 3 = Skill Icon Overhaul).
5. ~~Phong cách pet~~ → Red Fox C "Spirit Ember", áp dụng "Spirit series" cho cả 6 pet.

## 8. Brief Vòng 3 — Skill Icon Overhaul (lưu lại để tham khảo)

Đã làm xong. Chủ dự án yêu cầu icon minh họa chi tiết hơn, thay cho hướng minimal của brief này. Kết quả: `PROGRESS.md` §3.4, quy tắc: `ART_DIRECTION.md` §9b.

### 8.1 Mục tiêu và ràng buộc
- Mỗi kỹ năng một glyph **minimal**, chỉn chu, rõ ở 48 px (quy tắc: `ART_DIRECTION.md` §9b, chi tiết §3.3 ở trên).
- **Không đổi** gameplay, id kỹ năng, dữ liệu `skills.json`, cooldown hay hành vi HUD (lớp phủ hồi chiêu, chấm rank, phím, nút +, ổ khóa R).
- Giữ id sprite `icons/skills/<skill_id>` để HUD, màn chọn pet, tooltip và Graphics Preview tự nhận icon mới.

### 8.2 Hiện trạng trong code
- Vẽ: `src/gfx/PetArt.cpp` → `SkillIconArt(canvas, SkillData)`.
  - Ô bo góc màu nguyên tố (`ElementBase`) + glyph chọn theo `SkillBehavior`, nên các kỹ năng cùng behavior trùng hình.
  - Đăng ký trong `RegisterPetArt` (cuối file): bán kính `sprites::kIconArtRadius` = 24, kích thước 2.2r, supersample 3.
- Hiển thị:
  - `src/ui/HUD.cpp` (`HUD::DrawSkillIcon`, gọi từ `DrawSkillBar` cho ô passive và Q/E/F/R);
  - `src/ui/StarterSelect.cpp` (khoảng dòng 254, danh sách kỹ năng ở bảng chi tiết, 24 px);
  - `src/render/GalleryScene.cpp` (trang 3 / `--gallery-page 2`: cả 30 icon).
- Dữ liệu: `data/skills.json` có `id`, `element`, `behavior`; `data/pets.json` cho biết pet nào dùng kỹ năng nào.

### 8.3 Hướng triển khai gợi ý (session mới quyết định, báo lại chủ dự án)
- Dùng lại pipeline SVG của Vòng 2: mỗi icon là `assets/svg/icons/skills/<skill_id>.svg` (giữ file nguồn để sửa), đọc bằng `gfx/SvgLite`, bake ở độ phân giải cao hơn (khoảng 128 px, có mipmap).
  - Ô nền dùng chung có thể sinh bằng code hoặc một SVG mẫu theo loại ô (Q/E/F, passive, basic).
- Nếu không có file SVG cho một kỹ năng, giữ `SkillIconArt` hiện tại làm fallback để game không bao giờ thiếu icon.
- SvgLite không có `<rect>`, cung `A`, gradient: ô bo góc vẽ bằng path cubic.
- Thêm vào Graphics Preview một cách xem icon ở 1× (48 px) cạnh 2×/3× và một chế độ grayscale nếu cần cho grayscale test.

### 8.4 Danh sách 30 kỹ năng và glyph gợi ý

| Pet (nguyên tố) | Basic | Passive | Q | E | F |
|---|---|---|---|---|---|
| Red Fox (Fire) | `flame_shot`: tia lửa nhỏ | `burning_touch`: móng vuốt có lửa | `fireball`: cầu lửa có đuôi sao chổi chéo | `flame_wave`: quạt 3 lưỡi lửa | `blazing_dash`: bóng cáo lao + vệt lửa |
| Snowy Owl (Ice) | `frost_feather`: lông vũ băng | `chilling_touch`: bông tuyết 6 cánh | `ice_shard`: mũi băng 3 mặt | `frost_wind`: luồng gió xoắn + bông tuyết | `frozen_field`: mặt băng nứt hình lục giác |
| Otter (Water) | `water_bubble`: bong bóng | `healing_spring`: giọt nước + dấu cộng nhỏ | `aqua_shot`: giọt nước tốc độ | `healing_wave`: sóng + dấu cộng | `bubble_shield`: khiên bong bóng |
| Pangolin (Earth) | `stone_toss`: viên đá | `stone_scales`: vảy đá xếp lớp | `boulder_shot`: tảng đá bay + vệt bụi | `earth_armor`: giáp vảy | `seismic_pulse`: mặt đất nứt tỏa vòng |
| Cheetah (Lightning) | `electric_claw`: 3 vết móng điện | `lightning_speed`: tia sét + vệt tốc độ | `thunder_dash`: bóng báo + tia | `chain_lightning`: tia nối 3 điểm | `overcharge`: lõi điện tràn |
| Cobra (Poison) | `venom_shot`: giọt nọc | `toxic_touch`: răng nanh nhỏ giọt | `poison_orb`: cầu độc nhỏ giọt | `toxic_pool`: vũng sủi bọt | `venom_curse`: con mắt rắn khe dọc |

R (Ultimate) chưa có kỹ năng (Phase 5). HUD vẽ ổ khóa, không cần icon.

### 8.5 Kiểm tra và bàn giao vòng
- Build release + debug, `ctest`.
- Graphics Preview `--gallery-page 2`: chụp cả 30 icon ở 1×, 2×, 3×.
- Trong game (`--quickstart <pet>`): thanh kỹ năng, trạng thái hồi chiêu, khóa, nút +. Màn chọn pet (`--starter-select`).
- Grayscale test.
- So sánh trước/sau trong `Claude outputs/`.
- Cập nhật `docs/PROGRESS.md`, `ART_DIRECTION.md` (nếu quy tắc thay đổi), `DEVELOPMENT.md` (nhật ký), §0.3 của tài liệu này.
- **Dừng lại để chủ dự án duyệt.**
