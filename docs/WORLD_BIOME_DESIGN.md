# WORLD_BIOME_DESIGN.md — Thế giới và biome (Phase 4A)

Tài liệu thiết kế + kỹ thuật cho Phase 4A. Kế hoạch tổng và các quyết định: `docs/PHASE_4_PLAN.md`
(§4 thiết kế 6 biome, §9 phạm vi 4A, §10 quyết định Q1–Q15). Tài liệu này mô tả **cái đã có trong code**
sau 4A-1 và quy ước để làm 4A-2.

Trạng thái 2026-11-29: **4A-1 đã được chủ dự án duyệt; 4A-2 đã triển khai, chờ duyệt (§8–§12)** (tiếng suối giảm 0,42 → 0,30 theo review). 4A-2 (5 biome còn lại,
World Map M) chưa bắt đầu.

---

## 1. Bố cục bản đồ (đã chốt Q4)

- Bản đồ **20 400 × 20 400** đơn vị từ 2026-11-30 (chủ dự án: diện tích ×2; trước đó 14 400 × 14 400) (`data/balance.json` →
  `world.width/height`). Spawn ở tâm (10 200, 10 200). Verdant bán kính 5230 (cũ 3700). `Terrain::MapScale()` = √diện tích / 14 400 ≈ 1,417:
  khoảng cách từ biên Verdant tới hồ/biển/landmark/nguồn sông nhân theo hệ số này; số hồ Verdant, hồ/ao vùng ngoài, đảo, kênh dung nham, chỗ lội
  nhân theo diện tích (×2); kích thước hồ, sông, đảo, đường mòn giữ nguyên. Số prop trong data là "cho bản đồ 14 400²", `World` nhân theo
  `AreaScale()` nên mật độ không đổi (351 cây, 301 đá, 145 khúc gỗ, 803 bụi, 10 422 scenery). Kênh dung nham rộng hơn (giữa ≥ 72) để luôn chặn đường.
- Verdant Forest là một vùng hữu cơ quanh spawn, bán kính trung bình **3 700** (`terrain.verdantRadius`),
  biên lệch ±14% theo noise vòng + domain warp → không có cạnh thẳng.
- Năm biome còn lại đã nằm sẵn trong trường biome (theo góc quanh spawn, ranh giới bị bẻ cong bằng noise):

| Biome | Hướng | Góc tâm |
|---|---|---|
| Frozen Tundra | Bắc | −90° |
| Golden Dunes | Đông | 0° |
| Azure Coast | Đông Nam | ≈ 50° |
| Inferno Highlands | Tây Nam | ≈ 140° |
| Shadow Woods | Tây | 180° |

- Trong 4A-1 chỉ Verdant đi được; ngoài biên là rừng rậm không đi qua (va chạm theo trường `Edge`).
  `World::BiomeAt` đã trả đúng biome theo vị trí (HUD hiện "Verdant Forest").

## 2. Dữ liệu địa hình (`world/Terrain`)

Lưới mẫu ở góc ô 32 đơn vị (451 × 451 mẫu), đọc bằng nội suy song tuyến → đường biên mượt.
Sinh **tất định** từ `world.seed` (cùng seed → cùng lưới, cùng prop; có test).

| Trường | Ý nghĩa |
|---|---|
| `Water` | Độ sâu nước nhìn thấy (> 0 trong nước, ≈ khoảng cách tới bờ) |
| `Edge` | > 0 trong rừng chơi được, ≈ khoảng cách tới biên |
| `Path` | < 0 trên đường mòn đất |
| `Forest` | 0 đồng cỏ … 1 rừng cụm dày |
| `Free` | Va chạm: > 0 đi được, = khoảng cách tới nước sâu / biên gần nhất |
| `RiverWater` | Nước của riêng sông (để phân biệt hồ) |

Thứ tự sinh: trường biome + biên Verdant → sông (spline Catmull-Rom qua 6 điểm điều khiển, uốn lượn bằng
noise, bề rộng 150 ±25%) → 5 đường mòn từ trại về 5 hướng biome + bãi trại (đường mòn vòng tránh Training
Ground) → 3 hồ (hai khối blob chồng nhau, hồ đầu tiên cách trại 1 350–2 000) + đường mòn tới hồ đầu →
chỗ lội (mỗi chỗ đường mòn cắt sông, bổ sung nếu thiếu; nước nông nhìn thấy + đĩa đi được kéo dài theo
hướng qua sông) → mật độ rừng (fBm, thưa quanh trại, dày dần ra biên) → `Free` → điểm trưng bày.

**Nước sâu:** sâu hơn 46 đơn vị (`kDeepLine`, chỉ va chạm) thì chặn. Mép nước nông đi vào được
(nhân vật lội sát bờ). Không có làm chậm (Q15: chờ duyệt riêng).

## 3. Đặt prop theo địa hình (`World::TerrainWeight`)

- Prop rắn (cây, đá, khúc gỗ, bụi, bụi berry): không trong nước/bờ ướt, cách biên, để chừa lối ≥ 96
  đơn vị giữa collider và nước/biên, không đặt thân/đá/gỗ lên đường mòn, và hai collider hoặc chạm nhau
  hoặc cách nhau ≥ 80 (không có khe hẹp làm kẹt player/pet — `LeavesPassage`).
- Mật độ theo trường `Forest`: cây tập trung thành rừng cụm, đồng cỏ thoáng; hoa mọc thành vạt; lá rụng
  dưới rừng; sỏi dọc đường mòn và bờ; đá thích gần nước.
- Sậy ở mép nước (không trên chỗ lội), lá súng chỉ trên hồ, đá kê lội qua ở mỗi chỗ lội, tán rừng rậm
  (`WallTree`, không collider, không phải tài nguyên) phủ dải 560 đơn vị ngoài biên.
- **Gameplay giữ nguyên:** 175 cây, 150 đá, 70 + 5 khúc gỗ, độ bền/hồi sinh/Gold/EXP/Apple như cũ
  (test kiểm tra ≥ 90%; thực tế đặt đủ 175/150/75 với seed mặc định). Bụi berry chỉ là trang trí tới 4C.
  Cây bạch dương là biến thể cây thường (vẫn cho Wood và có thể rơi Apple như mọi cây).

## 4. Hình ảnh

- **Nền:** `render/TerrainRenderer` — một shader GLSL 330 vẽ toàn bộ nền nhìn thấy từ lưới địa hình
  (texture float RGBA32F 3,1 MB, tải một lần). Mọi ranh giới là bước khử răng cưa trên trường khoảng cách
  → mảng màu phẳng mép mềm kiểu vector, không gradient nhoè, không tile. Lớp: vạt cỏ sáng/tối, nền rừng cụm,
  đường mòn (viền tối, lõi sáng, đốm nhỏ), bờ cát/bùn (vệt ướt), nước 3 tông theo độ sâu + vệt sáng trôi,
  gợn sóng loang ra từ bờ, đường bọt, viền teal tối (chất lỏng: viền tông màu, không ink), nền tối và tán
  rừng hoạt hoạ ngoài biên. Không có shader → vẽ màu nền phẳng cũ.
- **Prop mới** (painter vector, ánh sáng trên-trái, ink theo vật liệu): cây bạch dương + gốc bạch dương,
  bụi berry đỏ/xanh, sậy 3 biến thể, lá súng 2 biến thể (một có hoa), lá rơi, bướm (cánh vỗ = co giãn).
- **Môi trường động** (chỉ hình ảnh, RNG riêng của renderer): lá rơi từ tán cây trên màn hình, bướm bay trên
  đồng cỏ (tránh nước/biên), lá súng trôi, sậy đung đưa, nước gợn/bọt theo thời gian.
- **Minimap tạm** (`render/Minimap`, góc phải dưới nhãn vùng): ảnh địa hình bake một lần 900 × 900 + chấm cây,
  đánh dấu trại, Training Ground, pet, mũi tên player. World Map (M) để 4A-2.
- **Graphics Preview** trang 7 "Biomes - Verdant Forest" (`--gallery --gallery-page 6`): 4 khung nền thật
  (bờ hồ, chỗ lội, bờ sông, biên rừng) + các prop mới.

## 5. Âm thanh môi trường (`systems/AmbientAudio`)

Ba recipe tổng hợp nguyên bản (`ambient/wind`, `ambient/stream`, `ambient/bird` ×4 biến thể), ghi trong
`docs/AUDIO_ASSET_MANIFEST.md`. Gió nền lớn hơn ở đồng cỏ, nhỏ dưới rừng; tiếng suối (âm lượng 0,30) đặt tại điểm nước gần
nhất (suy giảm theo khoảng cách); chim kêu mỗi 2,5–7,5 s từ phía cây quanh player. Chỉ chạy khi đang chơi
(dừng cùng menu/pause). Hai vòng lặp môi trường dùng pool riêng của mixer (tối đa 3), **không** chiếm voice
hay loop slot của kỹ năng.

## 6. Công cụ kiểm tra

- `--quickstart <pet> --view <spawn|lake|ford|river|grove|edge|X,Y>` mở game tại điểm trưng bày.
- `--gallery --gallery-page 6` trang Biomes.
- Test `TestTerrain` (tất định, spawn an toàn, bố cục 6 biome, hồ/sông/chỗ lội, prop đúng địa hình, gỗ/đá gần
  trại, flood-fill vùng đi được từ trại, va chạm hồ/biên) và `TestEnvironmentAudio`.

## 7. Quy ước cho 4A-2

- Mỗi biome thêm bảng màu nền riêng vào shader (theo trường biome, trộn ở dải chuyển tiếp 300–600) và luật đặt
  prop riêng trong `TerrainWeight`/dữ liệu biome; không đổi số liệu tài nguyên của Verdant.
- Biên rừng rậm được thay bằng chuyển tiếp tự nhiên; biên thế giới bên ngoài là biển/núi/vách.
- Đường mòn hiện dừng ở biên Verdant: nối tiếp vào từng biome.

---

## 8. 4A-2 — năm biome ngoài (đã triển khai, chờ duyệt)

- **Trọng số biome:** `Terrain::BiomeWeight(p, biome)`, 6 lưới, tổng = 1. Verdant ↔ vùng ngoài trộn trong ±280 đơn vị quanh đường
  biên Verdant; hai biome ngoài trộn trong 340 đơn vị quanh ranh giới cung (bị bẻ cong bằng noise). `BiomeAt` = trọng số lớn nhất.
- **Biên thế giới:** `Edge(p)` nay là khoảng cách tới dải biên quanh mép bản đồ (640 ± 300 đơn vị, noise). Verdant dùng `Verdant(p)`.
- **Landmark:** điểm cuối đường mòn của mỗi biome (R + 1 750, Coast R + 1 050 trên bãi biển), luôn khô và trống (không đặt scenery).

## 9. Nền và chất lỏng theo biome (shader)

| Biome | Nền | Đường mòn | Chất lỏng | Biên |
|---|---|---|---|---|
| Verdant | như 4A-1 | đất nâu | nước 3 tông + bọt | tán rừng |
| Frozen Tundra | tuyết 2 tông + vệt gió + lấp lánh, nền rừng thông xám xanh | tuyết nén xanh xám | **băng** (nứt trắng, loá sáng), đi được | sống núi đá phủ tuyết |
| Shadow Woods | đất tím than, vạt rêu, đốm phát quang nhấp nháy | đất tối | **đầm lầy** (rêu nổi, gợn chậm) | tán tối + cây biên tím |
| Golden Dunes | cát 3 tông theo sườn cồn, gợn gió, mảng đất nứt (ít) | cát nén | ốc đảo (nước thường) | vách sa thạch |
| Azure Coast | cát trắng, vạt cỏ biển | cát | **biển** 4 tông theo độ sâu, sóng vỗ vào bờ thành bọt | biển |
| Inferno Highlands | bazan, mảng tro, khe dung nham phát sáng theo vùng | tro | **dung nham** (vỏ nguội trôi trên lõi sáng), chặn | vách bazan |

Tông ánh sáng (overlay sau khi vẽ thế giới, theo trọng số tại tâm camera): Shadow tím 20%, Inferno đỏ cam 11%, Tundra lạnh 7%, Dunes nắng 6%.

## 10. Scenery (dữ liệu)

`world/Scenery.cpp` — mỗi dòng: tên, sprite, biome, lớp (Ground/Object/Canopy), số biến thể, số lượng (× `world.sceneryDensity`),
bán kính, tỉ lệ collider, solid, độ thích rừng, quan hệ với nước (khô/bờ/nước nông/gần nước), animation (lắc/thở/nhấp nháy/nhấp nhô),
màu phát sáng, sprite thân (cây có tán), xoay hay không. Đặt bằng `World::PlaceScenery` (RNG riêng, sau Verdant): cần trọng số biome
≥ 0,45 (thưa dần ở chuyển tiếp), trong biên, đúng điều kiện nước, chừa lối đi giữa collider (≥ 80), tránh đường mòn và landmark.
Không vật nào là node tài nguyên trong 4A.

## 11. Hiệu ứng và âm thanh môi trường

- Hạt (renderer, RNG riêng): tuyết (Tundra), đom đóm + bào tử (Shadow), cát bay (Dunes), tàn lửa + tro (Inferno), hải âu (Coast);
  lá rơi + bướm chỉ ở Verdant.
- Âm: một bed cho mỗi biome, âm lượng = trọng số tại người nghe (gió Verdant 0,24, bão tuyết 0,26, đêm rừng 0,22, gió cát 0,20, sóng 0,30,
  dung nham 0,26); suối 0,30 chỉ cho sông/hồ/đầm; tiếng điểm xuyết theo biome tại điểm ngẫu nhiên quanh người chơi.

## 12. Khám phá và World Map

- `GameSession`: lưới khám phá 128 đơn vị/ô, mở bán kính 1 150 quanh người chơi; bitmask biome đã khám phá; lần đầu vào biome
  (trọng số > 0,7) → thông báo "Discovered: …" + âm `ui/discover`. Đặt lại khi New Game (lưu ở 4H).
- `GameState::WorldMap` (phím M; VFX Lab giữ M = tắt tiếng): bản đồ cả thế giới (ảnh bake 900×900 theo màu biome), sương mù
  (texture 113×113 cập nhật khi thay đổi), tên biome, trại, pet, mũi tên người chơi; game tạm dừng khi mở.

## 13. Dynamic Biome Rotation (R1–R8 đã duyệt; nền tảng đã duyệt 2026-11-29 — `docs/PHASE_4_PLAN.md` §16)

Chủ dự án đổi hướng: vị trí 6 biome được **xáo trộn mỗi 12 phút** (cảnh báo 60 s, chuyển 5–8 s), luôn đủ 6 biome. Điều này thay
cho câu "không đổi biome theo thời gian" của prompt Phase 4 gốc. Phân tích khả thi, thiết kế kỹ thuật (vùng cố định + bảng gán theo
seed/chu kỳ, địa hình và va chạm không đổi, lớp sinh thái sinh lại rải rác trong thời gian cảnh báo, chuyển tiếp loang theo noise,
vùng bảo vệ) và các điểm cần chốt R1–R8: `docs/PHASE_4_PLAN.md` §15. Chưa sửa code cho rotation.

### 13.1 Cách chạy (đã triển khai)

| Bước | Ở đâu |
|---|---|
| Vùng cố định (6) + trọng số vùng, mặt trước noise `wipe` | `Terrain::BuildRegionStats`, `RegionWeight`, `LocalShift` |
| Bố cục `k` (hoán vị theo seed, Coast cố định, mọi biome đổi vùng) | `World::AssignmentFor` |
| Dựng sinh thái cho bố cục (luồng phụ) | `World::BuildEcology` → `EcologyBuilder` |
| Đồng hồ, cảnh báo, chuyển, ổn định | `GameSession::UpdateRotation` |
| Prop mọc/tàn, giữ node đang chặt, chờ chỗ trống | `World::BeginShift/UpdateShift/EndShift/SettleShift` |
| Nền + mặt trước lấp lánh | shader `TerrainRenderer` (`assignOld/assignNew/shiftT`) |
| Minimap/World Map | `Minimap::Bake` (luồng phụ) + `Upload` |
| HUD | `HUD::DrawResources` (đồng hồ dưới nhãn vùng) |

Va chạm (`Free`) không phụ thuộc bố cục: không có trường hợp nước/dung nham xuất hiện dưới chân người chơi hay dưới công trình.
