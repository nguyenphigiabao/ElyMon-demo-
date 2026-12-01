# PHASE_4_PLAN.md — World Expansion, Survival, Building & Pet Taming

Ngày lập: 2026-11-29. Trạng thái: **kế hoạch đã được chủ dự án duyệt "theo đề xuất" (2026-11-29)**;
quyết định ghi ở §10. **4A-1 đã được chủ dự án duyệt** (báo cáo §12). **4A-2 đã triển khai, chờ duyệt** (báo cáo §13). **Quyết định bổ sung Q3/Q8/Biome Rotation: §14; phân tích §15 (R1–R8 đã duyệt theo đề xuất); nền tảng rotation đã được duyệt: §16.** 4A-2 trở đi chưa bắt đầu.

Nguồn yêu cầu: prompt "PHASE 4 — WORLD EXPANSION, SURVIVAL, BUILDING & PET TAMING" của chủ dự án (chat
2026-11-29, §1–38). Trong tài liệu này gọi tắt là **"prompt P4"**; số mục `P4 §n` trỏ tới prompt đó.
Roadmap cũ: `GAME_DESIGN.md` §30 + Design Update 1 §9.

Mọi con số trong tài liệu này là **đề xuất**, chưa phải giá trị chính thức. Mục nào ghi "cần duyệt"
thì không triển khai trước khi chủ dự án trả lời.

---

## 0. Tóm tắt cho chủ dự án

- Nền tảng hiện có đủ tốt để mở rộng mà không viết lại: world sinh theo seed, spatial grid, culling,
  SVG rig + bake lúc khởi động, VFX v2, mixer âm thanh, `Unit` đã có chỗ cho quái/boss, `Pet` đã giữ
  level/EXP/rank/cooldown riêng, shader đã dùng được (OpenGL 3.3, `ui/SkillSlot`).
- Những phần **chưa có** và phải xây: biome thật (hiện cả bản đồ 6000×6000 là một màu nền + decal),
  nước/sông/bờ, item system dữ liệu hoá (hiện `Inventory` là 6 biến số nguyên cố định, hotbar 6 ô cố
  định), quái thật + AI, player gây damage lên mục tiêu, Kill/Assist EXP, Player death, save game,
  building, shop, taming, Pet Collection nhiều instance.
- Prompt P4 **gộp và thay** các Phase cũ 4 (Combat & Bosses), 6 (Pet Collection/Switch), 7 (World
  Expansion) và một phần 8 (Save/Load), đồng thời **mở** hai thứ mà Master Prompt §4 từng loại trừ
  (Base Building, bán vật phẩm). Danh sách khác biệt ở §2 — cần chủ dự án xác nhận.
- Đề xuất Phase 4A bắt đầu bằng **4A-1: hạ tầng world v2 + Verdant Forest mẫu**, dừng duyệt, rồi
  mới làm 5 biome còn lại (§9).
- Trang wiki tham chiếu `tamingio.fandom.com/wiki/Biomes` **không truy cập được** (HTTP 402 khi
  fetch). Thiết kế biome dưới đây dựa hoàn toàn vào prompt P4 và tài liệu dự án.

---

## 1. Hiện trạng đã kiểm chứng (2026-11-29)

| Hạng mục | Kết quả |
|---|---|
| Git | Nhánh `phase-3.5h-d-complete-skill-vfx-sfx`, HEAD `6f462b9` (D6+D7), working tree sạch trước khi tạo file này. `master` = `ca6c3f6`. Không remote |
| Build | `cmake --build --preset release` và `debug`: `ninja: no work to do` (incremental, không clean rebuild) |
| Test | `ctest --preset release` và `debug`: 1 target `elymon_tests`, đạt (719 checks theo D7) |
| Ảnh | `Claude outputs/p4_audit/forest_now.png` (quickstart Red Fox, frame 240), đã xem: 143 FPS |
| Tài liệu | `MASTER_PROMPT.md` và `ROADMAP.md` không tồn tại; nội dung nằm trong `GAME_DESIGN.md` (§1–32 + Design Update 1) |

### 1.1 Audit hệ thống liên quan Phase 4

| Hệ thống | Hiện có (file) | Tái sử dụng được | Thiếu cho Phase 4 |
|---|---|---|---|
| World gen | `world/World.cpp`: seed `mt19937`, đặt prop ngẫu nhiên đều trên 6000×6000, kiểm tra chồng lấn bằng `solidGrid_`, vùng spawn trống + 5 khúc gỗ, Training Ground | Deterministic, chống chồng lấn, 3 spatial grid, `QueryVisible`/`QueryColliders` | Trường biome, nước, sông, bờ, độ dày rừng theo vùng; luật đặt prop theo biome; `BiomeAt()` luôn trả Green Forest |
| Biome | `world/Biome.h`: enum 7 biome theo thiết kế cũ (Green Forest, Stone Highlands, Azure Coast, Frozen Peaks, Thunder Plains, Toxic Swamp, Volcanic Lands) | Chỗ cắm sẵn | Phải thay bằng 6 biome của prompt P4 |
| Render nền | `WorldRenderer::Render`: một `DrawRectangleRec` màu `#4B7C35` + GroundPatch/LeafDecal/cỏ/hoa/sỏi | Lớp vẽ, canopy fade, culling | Không có địa hình, nước, chuyển tiếp. Ảnh audit: nền phẳng một màu, rừng rải đều, thiếu điểm nhấn → cần nâng cấp trước khi coi Forest là mẫu |
| Prop | `PropKind` cố định 9 loại (Tree, Rock, Log, Bush, decal...), 2–3 biến thể vẽ procedural (`gfx/ProceduralArt`) | Painter + bake, ánh sáng trên-trái, gió | Bảng prop theo biome dữ liệu hoá; prop mới (thông, cây cọ, xương rồng, nấm lớn, san hô, đá núi lửa...) |
| Tài nguyên | `ResourceSystem`: node gắn prop (tree/log/rock), durability, respawn, `goldOnDeplete` 4/2/6 | Cơ chế node + respawn + shake | Loại tài nguyên mới; hiện `ResourceType` chỉ có Wood/Stone |
| Item / inventory | `GameTypes.h`: `struct Inventory { wood, stone, gold, elementalShards, bossCores, apples }`; `HeldItem` 6 giá trị cố định | Logic Apple, Feeder, tool tier tự động | Item ID, định nghĩa dữ liệu, ô chứa, stack, kéo thả, hotbar tham chiếu inventory |
| Trang bị | `EquipmentSystem`: Sword/Axe/Pickaxe sở hữu bool + tier theo level; crafting phím C | Giữ nguyên quy tắc tier | Bow, công cụ là item trong inventory |
| Player | `Player::TakeDamage` giữ HP ≥ 1 ("Death and Respawn arrive in Phase 8"); `PerformImpact` chỉ đánh resource node | Swing/impact, status | **Player chưa gây damage lên mục tiêu**; chưa có death |
| Mục tiêu | `UnitSystem`: `Unit` (TrainingDummy/MovingTarget/SparringDummy), `isBoss`, status, knockback, damage formula | Toàn bộ combat của pet đã nhắm `Unit` → quái mới vào cùng danh sách là dùng được mọi skill | Loài, AI, spawn/territory, reward, culling AI theo khoảng cách |
| Pet | `entities/Pet`: một pet active (`GameSession::pet_`), level/EXP/rank/cooldown/respawn riêng trong object | Toàn bộ progression đã duyệt | Nhiều instance, lưu pet không active, swap |
| EXP | Feeding EXP có. **Kill/Assist EXP chưa có** (Design Update §9 xếp vào Phase 4 cũ) | — | Theo dõi đóng góp sát thương/khống chế/hỗ trợ |
| Save | Chỉ `saves/settings.json` (`GameSettings`). Không có save tiến trình | Đọc/ghi JSON, chống ghi đè từ lượt `--shot` | Save game có version, migration, ghi atomic + backup |
| UI | State stack `MainMenu/StarterSelect/Playing/Paused/Settings/Crafting`; HUD hotbar 6 ô; phím đã khai báo nhưng chưa dùng: `P` Pet Collection, `M` World Map | `ui/UI` toolkit, `SkillSlot`, theme | Inventory, Chest, Shop, Build, Pet Collection, Map, Boss bar |
| Audio | Mixer 16 one-shot + 8 loop, attenuation, SFX synth recipes, file override | Ambient loop theo biome dùng chung loop | Recipe mới cho môi trường/mob/UI |
| Hiệu năng | D7: 140–144 FPS capped, 0,9–1,2 ms/frame uncapped, ~4 000 prop | Công cụ `--bench-*` | Đo lại với bản đồ lớn |

### 1.2 Phím hiện tại và xung đột với prompt P4

| Phím | Hiện tại | Prompt P4 | Xung đột / đề xuất |
|---|---|---|---|
| Tab | **Giữ** để xem Statistics | Inventory | Xung đột. Đề xuất: Tab bật/tắt Inventory; Statistics thành một trang trong cửa sổ Inventory (Character) — **cần duyệt** |
| ` (KEY_GRAVE) | Trống | Pet Collection | Không xung đột. Đề xuất giữ `P` làm phím phụ (đang khai báo sẵn cho Pet Collection) |
| B | Trống | Building Menu | Không xung đột |
| M | Khai báo WorldMap, chưa dùng (VFX Lab dùng M = mute, chỉ trong lab) | World Map | Không xung đột trong gameplay |
| 1–9 | 1–6 chọn Sword/Axe/Pickaxe/Hands/Apple/Feeder | Hotbar 9 ô | Mở rộng; bố cục mặc định giữ đúng vị trí 1–6 cũ (§6.3) |
| C | Crafting | — | Giữ |
| E | Pet skill E | — | **Không dùng E để tương tác** (chest/shop) |
| Tương tác | Chưa có | Chest, Shop, Taming | Đề xuất phím **G** (trống) cho mở chest/shop/xem thông tin thú; cho ăn thuần hoá dùng chuột trái khi cầm thức ăn (giống Apple/Feeder) — **cần duyệt** |
| Esc | Pause / MenuBack | Đóng menu | Esc đóng menu trên cùng trước, chỉ mở Pause khi không có menu nào |
| Space | Recall pet, MenuConfirm | — | Giữ |

---

## 2. Đối chiếu roadmap cũ với prompt P4 (cần chủ dự án xác nhận)

| # | Roadmap/thiết kế cũ | Prompt P4 | Đề xuất cách hiểu |
|---|---|---|---|
| D1 | Phase 4 cũ = Combat & Bosses (quái, reward, 5 boss, Kill/Assist EXP, KnockedOut trong combat) | Phase 4 mới = world + wildlife + item + building + economy + taming + collection + boss + save | Prompt P4 thay roadmap cũ từ Phase 4 tới phần Save của Phase 8. Phase 5 (Mythical) giữ nguyên, chưa mở |
| D2 | Master Prompt §4 **loại trừ** Base Building và Trading System | Building System, Spike, Windmill, Chest; Shop có Sell | Prompt P4 mở hai tính năng này. Quest/NPC/Hunger/multiplayer vẫn loại trừ. Shop không phải NPC (menu) — xem D8 |
| D3 | §5: 7 vùng (Green Forest, Stone Highlands, Azure Coast, Frozen Peaks, Thunder Plains, Toxic Swamp, Volcanic Lands), bản đồ 6000×6000 | 6 biome: Verdant Forest, Frozen Tundra, Shadow Woods, Golden Dunes, Azure Coast, Inferno Highlands | Dùng 6 biome mới; enum `Biome` đổi tên. Bản đồ lớn hơn (§4.1) |
| D4 | §22: 6 quái (Green Slime → Elemental Drake), §23: 5 boss (King Slime → Elemental Overlord, boss cuối, Victory Screen) | Động vật hoang dã theo biome, 1 boss/biome | Bỏ danh sách cũ. **Hỏi:** có cần một boss cuối / Victory Screen trong Phase 4 không? Đề xuất: không, để sau |
| D5 | §19/Phase 6: Pet Shop bán 18 pet mới (3500/5000/7000 Gold), Elemental Nexus mở nguyên tố | Thuần hoá là chính, chỉ 6 loài đã có; Shop chỉ bổ trợ | 18 pet cũ và Elemental Nexus **hoãn** (không thuộc Phase 4). Shop Phase 4 không bán pet nguyên tố (đề xuất §7.5) |
| D6 | §21: đổi pet có **Pet Switch Cooldown 15 s**; pet KnockedOut không được chọn | Swap bằng backtick, chống khai thác, "không thêm giới hạn quá phức tạp" | Giữ đúng quy tắc §21 cũ (đơn giản, đã có trong thiết kế) — chi tiết §7.7 |
| D7 | §24 Death: Player về Level 1, mất Sword/Axe/Pickaxe, Wood, Stone, Apple; giữ Gold và pet | Prompt P4 không nói về Player death, nhưng có mob aggressive và boss | **Bắt buộc phải quyết** trước 4B: Player chết thế nào khi có inventory/building/chest? Xem câu hỏi Q3 (§10) |
| D8 | §19: Pet Shop nằm trong Pause Menu | Shop có UI riêng | Đề xuất: Shop mở từ Pause Menu và từ công trình "Trading Post" nếu chủ dự án muốn sau này. Phase 4 chỉ cần mở từ Pause Menu/phím — **cần duyệt** |
| D9 | §8: Tab = Statistics, P = Pet Collection | Tab = Inventory, ` = Pet Collection | Xem §1.2 |
| D10 | "Awakened" = giai đoạn tiến hóa Lv 20 (Phase 5) | "Elemental Awakening" = thú hoang thành pet nguyên tố khi thuần hoá | Trùng chữ. Đề xuất tên UI cho sự kiện thuần hoá: **"Elemental Bond"** (hiệu ứng vẫn là thức tỉnh nguyên tố), để chữ "Awakened" chỉ dùng cho tiến hóa — **cần duyệt** |
| D11 | Save System nằm ở Phase 8 | Save/load trong 4H; nhưng 4C/4D yêu cầu "không mất item khi save/load", building persistence | Kỹ thuật: để kiểm chứng được 4C/4D cần một khung save tối thiểu sớm hơn 4H. Chủ dự án chọn: đưa khung save vào 4C, hay chấp nhận kiểm chứng save ở 4H — câu hỏi Q8 |
| D12 | Gold có sẵn từ khai thác (cây 4, khúc gỗ 2, đá 6 khi khai thác hết node) | Gold economy chính thức | Giữ các số này làm mốc; bảng kinh tế §7.4 |

---

## 3. Hệ thống tái sử dụng và hướng kiến trúc

Nguyên tắc: mở rộng module có sẵn, gameplay không vẽ, renderer chỉ đọc state, không load/bake trong
game loop, dữ liệu cân bằng nằm trong `data/*.json`.

| Mới | Cách làm | Dựa trên |
|---|---|---|
| `world/Terrain` (trường biome/địa hình) | Lưới thô (ô 32 đơn vị) sinh từ seed lúc khởi động: biome id + trọng số trộn, độ sâu nước, độ dày rừng, cờ sông/bờ/đường đi | `World::Generate`, seed |
| Ground renderer | **Shader nền** đọc lưới địa hình dạng texture nhỏ + texture noise; trộn bảng màu từng biome theo biên hữu cơ (domain-warp), vẽ bờ/bọt/nước động. Một draw call cho vùng nhìn thấy. Phương án dự phòng: bake chunk bằng RenderTexture có cache LRU quanh camera | Shader đã dùng ở `SkillSlot`; `LoadRenderTexture` ở AssetManager |
| `data/biomes.json` + bảng prop | Mỗi biome: bảng màu, luật mật độ prop, tài nguyên, mob, ambient SFX/VFX | `Config` hiện đọc `greenForest` |
| Prop dữ liệu hoá | `PropKind` cố định → `PropType` registry (art id, layer, collider, resource, biome) | `PropKind`, painter |
| `data/items.json` + `ItemDatabase` | Item ID, category, icon, stack, rarity, thuộc tính | Mẫu `PetDatabase` |
| `ItemContainer` | Một lớp chung cho Player Inventory, Hotbar và Chest (ô + stack + move/split/merge) | — |
| `data/wildlife.json` + `WildlifeSystem` | Loài, AI category, territory, spawn, reward; thực thể là `Unit` mở rộng | `UnitSystem`, `PetController` (pathing, sidestep) |
| `BuildingSystem` | Footprint, placement validation, HP, sở hữu, persistence | `World` collision grid, `CollisionSystem` |
| `EconomySystem` / `data/economy.json` | Gold, giá mua/bán, windmill, giao dịch kiểm tra trước | `Inventory.gold` |
| `PetRoster` | Danh sách pet instance; pet active vẫn là `Pet` trong session | `Pet` |
| `SaveGame` | `saves/slot_1.json`, version, migration, ghi file tạm → rename, giữ `.bak` | `GameSettings` I/O |
| Wild SVG variant | Dạng hoang dã của 6 pet = **biến thể rig mới** `assets/svg/pets/<pet>/wild/` cùng silhouette đã duyệt nhưng bỏ dấu nguyên tố/điểm phát sáng, màu lông tự nhiên → khi thuần hoá thấy rõ "chính con thú đó thức tỉnh" | `gfx/PetRig` variants |

---

## 4. Thiết kế 6 biome (đề xuất chính thức)

### 4.1 Bố cục bản đồ

- Kích thước đề xuất **14 400 × 14 400** (gấp 2,4 lần cạnh hiện tại; diện tích ×5,76). Player 280 u/s
  đi ngang bản đồ khoảng 51 s; từ spawn ra biên Verdant khoảng 10–12 s. Giá trị nằm trong
  `balance.json`, chỉnh được.
- Bố cục theo prompt P4 §6, biên bị bẻ cong bằng noise (không có cạnh thẳng):

```
                 [ Frozen Tundra ]            Bắc
     [ Shadow Woods ]  [ VERDANT ]  [ Golden Dunes ]
                       ( spawn )
   [ Inferno Highlands ]        [ Azure Coast ]  → biển mở ở góc Đông Nam
```

- Verdant ở trung tâm, chiếm khoảng 22% diện tích; mỗi biome ngoài 12–16%.
- **Đường tiếp cận:** mỗi biome ngoài có ít nhất 2 lối đi tự nhiên từ Verdant (thung lũng, cầu đá,
  bãi cạn). Vùng chuyển tiếp rộng 300–600 đơn vị: cỏ thưa dần thành tuyết, cát, đất tím...
- **Sông:** một con sông uốn cong chảy từ Tundra (hồ băng) qua Verdant ra Azure Coast; có 2–3 chỗ cạn/
  đá bước qua được. Hồ nhỏ trong Verdant; ốc đảo trong Dunes; đầm lầy nhỏ trong Shadow Woods; sông
  dung nham trong Inferno (không đi qua được, có cầu đá).
- **Biên thế giới:** thay khung chữ nhật hiện tại bằng biên tự nhiên — biển (Đông Nam, Nam), núi tuyết
  (Bắc), vách đá (Tây), cồn cát cao (Đông). Va chạm vẫn là biên chữ nhật bên trong.
- **Spawn an toàn:** giữ khoảng trống spawn + khúc gỗ hiện có, Training Ground gần spawn; bán kính
  không có mob aggressive quanh spawn (~1 500 u).
- **Độ khó tự nhiên:** Verdant dễ; Azure Coast và Shadow Woods trung bình; Golden Dunes và Frozen
  Tundra khá; Inferno Highlands khó nhất. Không khoá vùng theo level.

### 4.2 Sáu biome

| Biome | Bản sắc hình ảnh | Môi trường động | Tài nguyên (đề xuất) | Âm môi trường |
|---|---|---|---|---|
| **Verdant Forest** (khởi đầu) | Đồng cỏ xanh, rừng cụm dày xen bãi trống, hồ, suối, đường mòn đất; cây táo/hoa/sồi đã có + cây bạch dương mới, bụi berry, sậy, lá súng | Cỏ đung đưa, lá rơi gần camera, gợn nước, bướm (VFX) | Wood, Stone, Apple, **Berries** | Chim hót thưa, gió lá, nước chảy gần sông |
| **Frozen Tundra** (Bắc) | Tuyết trắng xanh, rừng thông phủ tuyết, hồ băng nứt, tinh thể băng, đá phủ tuyết | Tuyết rơi, gió tuyết thổi lệch hạt, hơi lạnh mặt đất | **Pine Wood**, Stone, **Ice Crystal**, **Frost Berry** | Gió hú nhẹ, băng kêu lách tách |
| **Shadow Woods** (Tây) | Đất tím than, cây cổ thụ rễ to, nấm khổng lồ, đầm nhỏ, sương tím; tông tối hơn nhưng nhân vật vẫn đọc rõ | Đom đóm, nấm phát sáng nhịp thở, sương trôi | **Dark Wood**, **Mushroom**, **Shadow Crystal** | Côn trùng đêm, giọt nước, gió trầm |
| **Golden Dunes** (Đông) | Cồn cát vàng có sọc gió, rìa đá khô/thảo nguyên vàng giáp Verdant, xương rồng, ốc đảo cây cọ | Cát bay sát đất, sóng nhiệt nhẹ (shader, chỉ hình) | Stone, **Gold Ore** (node), **Cactus**, **Desert Mineral** | Gió cát, côn trùng sa mạc |
| **Azure Coast** (Đông Nam) | Bãi cát trắng, nước nông xanh ngọc, san hô, đảo nhỏ nối bằng bãi cạn, đá ven biển | Sóng vỗ bờ, bọt nước, ánh sáng mặt nước, cá bơi (trang trí) | **Shell**, **Pearl**, **Coral**, **Coastal Stone**, **Fish** (điểm câu/đàn cá nông) | Sóng, mòng biển xa |
| **Inferno Highlands** (Tây Nam) | Đá bazan tối, vết nứt phát sáng cam, sông dung nham, tinh thể lửa, cây cháy trơ | Tro bay, tàn lửa bốc lên, dung nham chảy | **Volcanic Stone**, **Obsidian**, **Fire Crystal** | Dung nham sôi, lửa lách tách, gió nóng |

Ghi chú:
- Dung nham và nước sâu là vùng không đi vào (collision theo lưới địa hình); nước nông đi được và làm
  chậm nhẹ — **cần duyệt** vì đổi tốc độ di chuyển là gameplay.
- Mọi tài nguyên mới đều có công dụng (crafting/building/taming/shop) — bảng §7.2. Không thêm tài
  nguyên chỉ để lấp inventory.
- Chất lượng: mỗi prop mới là SVG/painter có cel shading + ink theo ART_DIRECTION §1–§8; Verdant là
  mẫu chuẩn; không tileset ô vuông.

---

## 5. Wildlife — danh sách 24 loài đề xuất

Kí hiệu AI: **P** passive (bỏ chạy), **N** neutral (tự vệ khi bị đánh), **A** aggressive (chủ động
khi trong tầm phát hiện). ★ = loài thuần hoá được (6 loài). Mỗi loài có SVG rig riêng; các loài dùng
chung **khung xương code** (bốn chân, chim, rắn, chân đốt) nhưng silhouette, tỉ lệ và bộ phận vẽ riêng
— không đổi màu một sprite.

| Biome | Loài | AI | Đòn cơ bản | Ghi chú silhouette |
|---|---|---|---|---|
| Verdant | Rabbit | P | — | Nhỏ, tai dài, nhảy |
| Verdant | Deer | P | — | Chân dài, gạc nhánh |
| Verdant | **Wild Fox ★** | P (nhút nhát) | Cắn nhẹ khi bị dồn | Dạng hoang của Red Fox |
| Verdant | Wild Boar | N | Húc lao thẳng | Thân thùng, nanh |
| Verdant | Wolf | A (bầy 2–3, xa spawn) | Cắn + vồ | Lưng thẳng, đuôi bông |
| Tundra | **Snow Owl ★** | P | — | Dạng hoang của Snowy Owl, đậu trên đá/cây thông |
| Tundra | Reindeer | P | — | Gạc rộng, lông cổ dày |
| Tundra | Snow Wolf | A | Cắn | Bờm cổ to, thân nặng hơn Wolf |
| Tundra | Polar Bear | A (elite) | Vả hai tay, đứng dậy | Khối lớn tròn |
| Shadow | **Wild Pangolin ★** | P (cuộn tròn khi sợ) | — | Dạng hoang của Pangolin |
| Shadow | Bat | A (đàn nhỏ, bay) | Lao cắn | Cánh màng, bay lượn |
| Shadow | Spider | A | Nhả tơ (chậm nhẹ) + cắn | 8 chân, thân hai đốt |
| Shadow | Wildcat | N | Vồ cào | Mèo rừng tai chóp lông |
| Dunes | **Wild Cobra ★** | N | Mổ | Dạng hoang của Cobra |
| Dunes | **Wild Cheetah ★** | P (chạy rất nhanh) | — | Dạng hoang của Cheetah, sống ở rìa thảo nguyên khô giáp Verdant |
| Dunes | Scorpion | A | Kẹp + chích | Đuôi cong |
| Dunes | Hyena | A (bầy) | Cắn | Lưng dốc, tai tròn |
| Coast | **Wild Otter ★** | P | — | Dạng hoang của Otter, bơi ở bãi cạn |
| Coast | Crab | N | Kẹp | Đi ngang |
| Coast | Sea Turtle | P | — | Mai lớn, chậm |
| Coast | Crocodile | A (elite, cửa sông) | Đớp | Thân dài thấp |
| Inferno | Salamander | N | Phun tàn lửa ngắn | Thằn lằn có đốm phát sáng |
| Inferno | Magma Beetle | A | Húc, vỏ cứng (DEF cao) | Bọ giáp, khe dung nham |
| Inferno | Cinder Toad | A | Nhổ cục than (đạn chậm) | Cóc to, lưng đá |

- Không loài hoang nào dùng Q/E/F/R. Đòn cơ bản có VFX/SFX riêng nhỏ gọn theo loài.
- Cá, chim mòng biển, bướm, đom đóm = **trang trí môi trường**, không phải mob.
- Bỏ khỏi danh sách concept để tránh trùng silhouette: Bear (Verdant, trùng Polar Bear), Arctic Fox và
  Desert Fox (trùng fox), Dark Wolf (trùng wolf thứ ba), Raven (trùng Bat bay), Lizard/Fire Lizard
  (trùng Salamander). Có thể thêm sau.
- Trạng thái AI dùng: Idle, Wander, Rest, Flee, Chase, BasicAttack, ReturnToTerritory, Taming, (Tamed =
  chuyển thành pet). Mỗi loài có territory tròn, giới hạn đuổi (leash), trở về hồi máu dần.
- Spawn: theo "ổ" (spawner) cố định trong biome, mỗi ổ có số lượng tối đa và respawn ngoài tầm nhìn
  camera, không sinh trong bán kính ~900 u quanh player.

### 5.1 Sáu loài thuần hoá — đối chiếu source

Source có đúng 6 pet: `red_fox` (Fire), `snowy_owl` (Ice), `otter` (Water), `pangolin` (Earth),
`cheetah` (Lightning), `cobra` (Poison) — `data/pets.json`, đều `starter: true`, `price: 0`.

| Pet | Dạng hoang | Biome | Lý do |
|---|---|---|---|
| Red Fox | Wild Fox | Verdant Forest | Prompt P4 nêu rõ |
| Snowy Owl | Snow Owl | Frozen Tundra | Prompt P4 có Snow Owl ở Tundra |
| Cobra | Wild Cobra | Golden Dunes | Prompt P4 nêu rõ |
| Otter | Wild Otter | Azure Coast (bãi cạn, cửa sông) | Nước |
| Pangolin | Wild Pangolin | Shadow Woods | Thiết kế "Grove Spirit" có rêu/hoa, hợp rừng cổ thụ; Shadow Woods không có loài khác thuần hoá được |
| Cheetah | Wild Cheetah | Rìa thảo nguyên của Golden Dunes | Cheetah sống ở đồng cỏ khô |

Inferno Highlands không có loài thuần hoá trong Phase 4 (vùng cuối: tài nguyên + boss). Phương án khác:
chuyển Pangolin sang Inferno — **câu hỏi Q5**.

---

## 6. Item, Inventory, Hotbar, Bow, Building

### 6.1 Item system
- `data/items.json`: `id`, `name`, `description`, `category` (Equipment, Tool, Consumable, Resource,
  BuildingMaterial, Taming, Special), `icon`, `stack`, `rarity`, thuộc tính (heal, damage, food-for...).
- Icon: SVG minh họa cùng ngôn ngữ icon kỹ năng (cel shading + ink, đọc rõ ở 48 px), qua pipeline
  `SkillIcons` có fallback.
- Tool tier tự động theo level giữ nguyên: item `sword` là một item duy nhất, tên/hình theo tier.

### 6.2 Inventory và hotbar
- Inventory 24 ô, hotbar 9 ô, **cùng một `ItemContainer` 33 ô** (hotbar = ô 0–8) → không có hai bản
  sao dữ liệu. Gold là số dư riêng.
- Tính năng theo P4 §12: stack, split (chuột phải kéo / Shift), merge, swap, sort, lọc category,
  tooltip, kéo thả, Shift-click chuyển nhanh inventory ↔ hotbar ↔ chest.
- Đầy inventory: không mất vật phẩm âm thầm. Đề xuất: vật phẩm khai thác/nhặt dư rơi thành **túi đồ
  trên đất** (lưu trong save, tự mất sau 10 phút) + thông báo "Inventory full" — **câu hỏi Q6**.
- Mở inventory tạm dừng thế giới hay không: đề xuất **không dừng** (game survival), nhưng chặn input
  gameplay (chuột không vung tool/không cast khi trỏ vào UI). Crafting hiện tạm dừng — giữ.

### 6.3 Chuyển đổi hotbar hiện tại (giữ starter items)
- Bố cục mặc định khi New Game: 1 Sword, 2 Axe, 3 Pickaxe, 4 trống (= Bare Hands), 5 Apple,
  6 Apple Crossbow, 7–9 trống. Chọn ô trống = tay không (giống ô Hands cũ).
- Sword/Axe/Pickaxe chưa chế tạo: đề xuất giữ ô khoá có gợi ý ở ô 1–3 như hiện nay cho tới khi chế
  tạo; phương án khác là bỏ ô khoá và để ô trống — **câu hỏi Q7**.
- Apple tiếp tục tự vào hotbar khi rơi (Design Update §1). Apple Crossbow cấp lại khi hồi sinh.

### 6.4 Bow (độc lập Apple Crossbow)
- Đề xuất: chế tạo ở Crafting, **40 Wood + 15 Stone**, mở khi Player Lv 5. Dùng **Arrow** (craft 10 Wood + 2 Stone = 10 Arrow; Shop cũng bán).
- Giữ chuột trái để kéo dây (0,6 s đầy lực), thả để bắn; damage 10 (thiếu lực) → 22 (đầy lực) + bonus
  level Player; tầm 700; cooldown 0,8 s. Không nâng tier. Số liệu cần duyệt ở 4C.
- Asset: icon, hình cầm tay, animation kéo/bắn, mũi tên + vệt, SFX kéo/bắn/trúng.

### 6.5 Building
- Phím B mở Build Menu; preview xanh/đỏ theo ô hợp lệ; chuột trái đặt, chuột phải/Esc huỷ.
  Không đặt chồng player/pet/mob/prop rắn/nước/dung nham/công trình khác; không đặt trong Training
  Ground và vùng boss.
- Công trình có HP, có thể bị mob aggressive/boss phá. Gỡ công trình (Build Menu → Remove) hoàn trả
  50% vật liệu.

| Công trình | Chi phí đề xuất | HP | Hành vi | Giới hạn |
|---|---|---|---|---|
| Spike Block | 20 Wood + 10 Stone | 300 | Mob chạm vùng gai nhận 20 damage, mỗi mob tối đa 1 lần/0,8 s; đẩy lùi nhẹ; không hại player/pet | 30 |
| Wooden Wall | 15 Wood | 400 | Chặn đường | 80 |
| Windmill | 60 Wood + 40 Stone + 20 Gold | 250 | Cánh quay; +6 Gold mỗi 60 s game time (không offline, không theo frame) | 4 |
| Storage Chest | 40 Wood + 10 Stone | 200 | 16 ô, ID riêng | 10 |

- Chest bị phá: vật phẩm rơi thành túi đồ trên đất tại chỗ (không biến mất) — cùng cơ chế §6.2.
- Windmill 4 cái × 6 Gold/phút = 24 Gold/phút tối đa. So sánh: chặt hết một cây (10 nhát) = 4 Gold.

---

## 7. Kinh tế, Shop, Taming, Pet Collection, Boss (đề xuất sơ bộ)

Các mục này **chỉ là phác thảo** để chủ dự án thấy hướng; bảng chi tiết làm và trình duyệt tại subphase
tương ứng (4B–4G).

### 7.1 Phần thưởng mob (bảng cân bằng đề xuất, chưa chốt)

Đường EXP hiện tại (`expBase 100`, `expExponent 1.5`): Lv1→2 cần 100 EXP, Lv10 → 3 162, Lv25 → 12 500,
Lv40 → 25 298. Kill EXP pet = 100%, Assist = 60%, không nhận cả hai từ một mục tiêu (giữ nguyên).

| Nhóm | Ví dụ | HP | EXP | Gold | Vật phẩm |
|---|---|---|---|---|---|
| Passive nhỏ | Rabbit | 40 | 15 | 1 | Hide (Rabbit/Deer), Meat |
| Passive lớn | Deer, Reindeer, Turtle | 120 | 35 | 2 | Hide, Meat |
| Neutral | Boar, Crab, Wildcat, Salamander | 180–260 | 60–90 | 3–5 | Meat, vật liệu biome |
| Aggressive | Wolf, Spider, Hyena, Scorpion | 220–420 | 80–180 | 4–8 | Fang/Silk/Chitin |
| Elite | Polar Bear, Crocodile, Magma Beetle | 900–1 400 | 350–500 | 15–25 | Vật liệu hiếm |
| Boss | 1 boss/biome | 6 000–30 000 | 1 500–5 000 | 200–800 | Boss Core + vật phẩm riêng |

Thú thuần hoá được khi đánh chết vẫn cho reward như passive, và bị **mất tiến độ thuần hoá**.

### 7.2 Tài nguyên mới và công dụng

| Tài nguyên | Dùng cho |
|---|---|
| Berries, Frost Berry, Fish, Meat, Cactus Fruit, Desert Egg, Glow Grub | Thức ăn thuần hoá, hồi máu nhỏ |
| Pine Wood, Dark Wood | Công trình nâng cấp sau này, Bow/Arrow, bán |
| Ice/Shadow/Fire Crystal, Pearl, Obsidian, Gold Ore, Desert Mineral | Bán Gold, chế vật phẩm hỗ trợ pet, nguyên liệu Elemental Shard |
| Hide, Fang, Silk, Chitin, Shell, Coral | Crafting (Arrow tốt, tấm chắn), bán |

Danh sách sẽ rút gọn ở 4C nếu một tài nguyên không có công thức dùng.

### 7.3 Gold
Số dư riêng, không âm, kiểm tra trước giao dịch, hiển thị HUD + Inventory, hiệu ứng/âm khi nhận,
save/load. Không có tiền thật.

### 7.4 Shop
Menu Shop (từ Pause Menu, và có thể từ một công trình sau này): Apple 5 Gold, thức ăn thuần hoá
15–40 Gold, Arrow 10 cái 12 Gold, vật liệu xây dựng, Healing Salve. Bán tài nguyên giá bằng 30–40% giá
mua. Không bán pet nguyên tố trong Phase 4; không bán Mythical item.

### 7.5 Taming (tiến trình rõ ràng, không quay xổ số)
1. Thú ★ hiện biểu tượng "bond" khi player ở gần và cầm đúng thức ăn.
2. Player tiến chậm (đi nhanh/đánh gần làm thú sợ, tiến độ giảm).
3. Cho ăn bằng chuột trái (ném như Apple Crossbow): mỗi lần +Trust theo bảng; giữa các lần có
   "thời gian nhai" 2 s.
4. Trust 100% → **Elemental Bond**: thú dừng lại, vòng ánh sáng nguyên tố, dạng hoang chuyển sang thiết
   kế Spirit đã duyệt, pet mới vào Pet Collection ở **Level 1**.
5. Bị tấn công / player bỏ đi xa / quá 60 s không cho ăn → Trust giảm dần về 0. Không tốn Gold bắt buộc.

| Loài | Thức ăn | Số lần (đề xuất) |
|---|---|---|
| Wild Fox | Berries | 6 |
| Wild Otter | Fish | 6 |
| Snow Owl | Frost Berry | 7 |
| Wild Pangolin | Glow Grub (từ khúc gỗ mục Shadow Woods) | 7 |
| Wild Cobra | Desert Egg / Cactus Fruit | 8 |
| Wild Cheetah | Meat | 8 |

Pet trùng loài: đề xuất Phase 4 **mỗi loài chỉ một instance**; thú hoang của loài đã sở hữu không hiện
biểu tượng bond — **câu hỏi Q9**. Starter pet giữ cơ chế chọn 1/6 hiện tại; 5 loài còn lại mở qua
thuần hoá. Gallery/Training Ground/VFX Lab vẫn xem được cả 6.

### 7.6 Pet Collection (` hoặc P)
Grid 6 thẻ: portrait rig đã duyệt, tên, nguyên tố, level/EXP/HP, skill + rank, trạng thái active,
KnockedOut, chưa khám phá (silhouette + biome gợi ý), nút **Equip Pet**. Mỗi instance lưu riêng
level, EXP, HP, skill points, ranks, cooldown, respawn timer, evolution, nguồn có được.

### 7.7 Pet Swap (quy tắc đề xuất)
- Chỉ pet đã sở hữu, không KnockedOut. Pet Switch Cooldown 15 s (thiết kế §21 cũ).
- Không swap khi pet đang tụ R/đang cast/đang dash; lệnh bị từ chối với thông báo.
- HP, cooldown, respawn timer **tiếp tục đếm** khi pet nằm trong collection; HP **không** tự hồi trong
  collection (tránh hồi máu bằng đổi pet) — **câu hỏi Q10**.
- Pet active bị KnockedOut: được swap sang pet khác nếu Switch Cooldown đã hồi.
- Hiệu ứng: pet cũ tan thành hạt nguyên tố bay về player, pet mới hiện ra từ vòng nguyên tố; SFX riêng;
  HUD/Skill HUD/tooltip cập nhật.

### 7.8 Boss (concept, trình bày chi tiết và duyệt từng con ở 4G)

| Biome | Boss | Bản sắc | Cơ chế chính (phác thảo) |
|---|---|---|---|
| Verdant | Ancient Treant | Cây cổ thụ đi bằng rễ, mặt gỗ, tán có tổ chim | Rễ trồi theo đường thẳng có cảnh báo, gọi mầm cây nhỏ, giáp vỏ cây giảm damage tới khi phá 3 nút nhựa |
| Tundra | Frostwing Dragon | Rồng mảnh, cánh tinh thể, bay lượn | Bay vòng rồi bổ nhào, thở băng hình quạt, mưa cột băng có vòng cảnh báo |
| Shadow | Mycelium King | Nấm khổng lồ có vương miện mũ nấm, thân sợi nấm | Đám bào tử độc, vòng nấm triệu hồi, chui đất dịch chuyển |
| Dunes | Thorn Colossus | Người khổng lồ xương rồng + đá cát | Bắn gai toả tròn, lao húc, cột cát trồi |
| Coast | Abyssal Kraken | Đầu trong nước sâu, xúc tu trồi lên quanh đảo | Xúc tu đập, mực che tầm nhìn, xoáy nước kéo vào |
| Inferno | Infernal Dragon | Rồng nặng bốn chân, giáp đá núi lửa | Thở lửa, thiên thạch, để lại vũng dung nham |

Hai rồng phải khác silhouette rõ (Frostwing mảnh, bay; Infernal nặng, chủ yếu trên mặt đất). Phương án
khác cho Inferno: Magma Colossus — **câu hỏi Q11**. Boss giảm 70% thời lượng hard CC (quy tắc cũ).

---

## 8. Hiệu năng và kỹ thuật

- Ước tính prop tăng từ ~4 000 lên ~20 000 (×5,76 diện tích, mật độ thay đổi theo biome). Culling bằng
  `visualGrid_` đã tỉ lệ theo vùng nhìn, không theo tổng → chi phí vẽ gần như không đổi.
  `ResourceSystem::Update` duyệt mọi node mỗi frame → sẽ đo; nếu cần chỉ cập nhật node đang hồi.
- Mob: cập nhật đầy đủ trong ~1,5 màn hình, cập nhật thưa (5 Hz) tới ~3 màn hình, ngoài đó ngủ (chỉ
  đếm respawn). Spatial grid riêng cho mob.
- Nền: shader một draw call; lưới địa hình 450×450 ô (≈810 KB nếu RGBA8). Minimap/World Map bake một
  ảnh nhỏ lúc khởi động.
- Đo trước/sau bằng `--bench-*` (lượt ngắn, theo ghi nhớ không chạy sweep dài). Mục tiêu ≥ 60 FPS, giữ
  ~140 FPS capped trên máy phát triển.
- Thời gian khởi động: thêm sinh địa hình + bake SVG mới; mục tiêu tổng < 3 s. Đo ở 4A.

---

## 9. Phạm vi Phase 4A đề xuất

Phase 4A chia hai bước duyệt.

### 4A-1 — Hạ tầng world v2 + Verdant Forest mẫu (bước đầu tiên, dừng duyệt)
1. `world/Terrain` + `data/biomes.json`: trường biome deterministic cho cả bản đồ 14 400², nhưng trong
   4A-1 **chỉ Verdant được dựng đầy đủ**; vùng ngoài Verdant tạm thời bị chặn bằng biên tự nhiên (rừng
   rậm/vách) để game vẫn liền mạch và không lộ vùng trống.
2. Ground shader: nền nhiều tông có biên hữu cơ, đường mòn đất, bờ hồ/suối, nước nông/sâu động, bọt
   bờ. Phương án bake chunk nếu shader không đạt.
3. Verdant: hồ, một đoạn sông có chỗ lội qua, rừng cụm dày xen đồng cỏ, prop mới (bạch dương, bụi
   berry — **chỉ trang trí ở 4A**, thành tài nguyên ở 4C —, sậy, lá súng, gốc cây, đá ven nước), cỏ
   đung đưa, lá rơi, bướm; ambient SFX (chim, gió, nước) theo vị trí.
4. Giữ nguyên gameplay: Wood/Stone/Apple, số lượng/độ bền/respawn/Gold của node, spawn clearing,
   khúc gỗ khởi đầu, Training Ground. Thay đổi duy nhất về "luật" là nước sâu không đi qua được.
5. Graphics Preview trang mới **"Biomes"**: prop, nền, nước, chuyển tiếp; flag `--biome-preview`.
   Minimap tạm (góc HUD) để xem bố cục — World Map đầy đủ (phím M) ở 4A-2.
6. Kiểm thử: test determinism (cùng seed → cùng lưới/prop), không prop rắn trong nước, spawn an toàn,
   có Wood/Stone trong bán kính khởi đầu, đường tới mọi biome tồn tại (flood-fill). Build Release/
   Debug, CTest, ảnh in-game + gallery, benchmark ngắn trước/sau.

### 4A-2 — Năm biome còn lại (sau khi Verdant được duyệt)
Tundra, Shadow Woods, Golden Dunes, Azure Coast, Inferno Highlands theo cùng chuẩn; chuyển tiếp biome,
biên thế giới tự nhiên, sông lớn, World Map (M) + chỉ báo biome, ambient VFX/SFX từng biome. Có thể tách
thêm điểm duyệt giữa chừng nếu chủ dự án muốn.

### Không làm trong 4A
Mob/boss, item/inventory, building, Gold economy, taming, collection, save game. Prop của biome mới chỉ
là môi trường; tài nguyên mới chỉ có hình, chưa khai thác được (trừ khi chủ dự án muốn khác).

### Git
Đề xuất tạo nhánh `phase-4a-world-biomes` từ `6f462b9` khi bắt đầu 4A. Không merge/push. Commit checkpoint
chỉ khi chủ dự án yêu cầu. File kế hoạch này hiện chưa commit.

### Tài liệu
Prompt P4 §36 liệt kê 8 tài liệu thiết kế. Đề xuất: tài liệu này là kế hoạch tổng; mỗi tài liệu chuyên
đề (`WORLD_BIOME_DESIGN.md`, `WILDLIFE_DESIGN.md`, `ITEM_BUILDING_DESIGN.md`, `ECONOMY_DESIGN.md`,
`PET_TAMING_DESIGN.md`, `PET_COLLECTION_DESIGN.md`, `BOSS_DESIGN.md`) được tạo khi subphase tương ứng
bắt đầu, tách từ mục tương ứng ở đây, để không có hai bản dữ liệu lệch nhau. `ROADMAP.md` chưa tồn
tại; đề xuất ghi roadmap Phase 4 vào `GAME_DESIGN.md` (Design Change Log + một mục mới) thay vì tạo file
trùng — **câu hỏi Q12**.

---

## 10. Câu hỏi và quyết định

**Quyết định 2026-11-29:** chủ dự án trả lời "Duyệt theo đề xuất". Mọi câu có đề xuất được chốt theo cột
"Đề xuất". Q3 (Player death) và Q8 (khung save sớm) không có đề xuất cụ thể nên **vẫn mở**; cả hai không
ảnh hưởng 4A và phải được trả lời trước 4B (Q3) / 4C (Q8). Q15: chặn nước sâu/dung nham đã chốt; làm chậm
nước nông chưa duyệt nên chưa làm.

| # | Câu hỏi | Đề xuất của kế hoạch |
|---|---|---|
| Q1 | Xác nhận prompt P4 thay roadmap cũ Phase 4/6/7 + Save của Phase 8, và mở Base Building/Sell (§2 D1–D2)? | Có |
| Q2 | Bỏ danh sách quái/boss cũ (Slime, Golem, Elemental Overlord, Victory Screen) trong Phase 4? | Có, boss cuối để sau |
| Q3 | Player death khi có mob/boss: giữ quy tắc §24 cũ (về Lv 1, mất tool/Wood/Stone/Apple), hay nhẹ hơn (giữ level, rơi một phần vật phẩm thành túi đồ tại chỗ chết)? | Cần chủ dự án chọn; ảnh hưởng thiết kế inventory/chest/building |
| Q4 | Bản đồ 14 400 × 14 400 có phù hợp? | Có |
| Q5 | Pangolin hoang ở Shadow Woods (Inferno không có loài thuần hoá), hay chuyển sang Inferno? | Shadow Woods |
| Q6 | Inventory đầy: rơi túi đồ trên đất (10 phút) hay từ chối nhận? | Túi đồ |
| Q7 | Tool chưa chế tạo: bỏ ô khoá trên hotbar hay giữ ô khoá có gợi ý như hiện nay? | Giữ ô khoá gợi ý cho Sword/Axe/Pickaxe ở ô 1–3 tới khi chế tạo |
| Q8 | Khung save tối thiểu đưa vào 4C (để kiểm chứng item/chest/building), hay để toàn bộ ở 4H? | Chủ dự án chọn |
| Q9 | Mỗi loài pet chỉ một instance trong Phase 4? | Có |
| Q10 | Pet trong collection không tự hồi HP; cooldown/respawn vẫn đếm? Giữ Switch Cooldown 15 s? | Có |
| Q11 | Boss Inferno: Infernal Dragon hay Magma Colossus? | Infernal Dragon (silhouette khác Frostwing) |
| Q12 | Không tạo `ROADMAP.md`/`MASTER_PROMPT.md` riêng; ghi vào `GAME_DESIGN.md`? Tài liệu chuyên đề tạo theo subphase? | Có |
| Q13 | Phím: Tab = Inventory (Statistics vào trong Inventory), G = tương tác, ` + P = Pet Collection? | Có |
| Q14 | Tên sự kiện thuần hoá "Elemental Bond" để tránh trùng "Awakened"? | Có |
| Q15 | Nước nông làm chậm player/pet (ví dụ −25%), nước sâu/dung nham chặn? | Chặn nước sâu/dung nham; làm chậm nước nông chờ duyệt |

---

## 11. Rủi ro và giới hạn

- **Khối lượng art lớn:** 24 loài wild + 6 dạng hoang pet + ~60 prop mới + 6 boss + ~50 icon item, mỗi
  thứ theo chuẩn Spirit series. Đây là phần tốn thời gian nhất; làm theo từng biome/loài, dừng duyệt.
- **Claude không nghe được âm thanh** và không tự chơi thử cảm giác điều khiển; số liệu cân bằng cần chủ
  dự án chơi thử.
- Shader nền: phụ thuộc OpenGL 3.3 (đã dùng ở `SkillSlot`); phải giữ đường dự phòng.
- Kích thước bản đồ lớn tăng thời gian sinh/bake lúc khởi động — đo ở 4A-1.
- Kill/Assist EXP chưa có: là việc bắt buộc của 4B, chỉ áp dụng đúng quy tắc Design Update §3, không
  đổi số.
- Wiki Taming.io không truy cập được (HTTP 402).

---

## 12. Báo cáo 4A-1 — hạ tầng world v2 + Verdant Forest mẫu (2026-11-29, đã duyệt)

**Review chủ dự án 2026-11-29:** "Ok tôi duyệt phần này, map đẹp" + yêu cầu tiếng sông/suối nhỏ xuống một chút.
Đã giảm âm lượng bed suối 0,42 → 0,30 (≈ −3 dB, `AmbientAudio.cpp`); recipe, gió, chim không đổi. Build Release/Debug
+ CTest 762 checks/bản đạt. Âm lượng mới chưa được nghe lại (Claude không nghe được).

Nhánh `phase-4a-world-biomes` (tạo từ `6f462b9`). **Chưa commit.** Thiết kế chi tiết: `docs/WORLD_BIOME_DESIGN.md`.

### Đã làm
- Bản đồ 14 400 × 14 400, spawn ở tâm; `world/Terrain` sinh từ seed: biên Verdant hữu cơ (bán kính ~3 700),
  trường 6 biome đúng bố cục §4.1, 3 hồ (hồ đầu cách trại ~1,4–2 km), một sông uốn lượn có 3 chỗ lội có đá kê,
  5 đường mòn từ bãi trại về 5 hướng biome (vòng tránh Training Ground) + đường mòn tới hồ, rừng cụm/đồng cỏ.
- Va chạm: nước sâu và biên rừng đẩy player/pet/đơn vị ra như thân cây (`CollisionSystem::PushOutOfTerrain`);
  `Overlaps` coi nước sâu là vật cản (pet teleport/respawn không rơi vào hồ).
- Đặt prop theo địa hình; giữ đúng 175 cây, 150 đá, 70 + 5 khúc gỗ (seed mặc định), không prop rắn trong nước
  hay trên đường mòn, không khe hẹp giữa hai collider.
- Shader nền (`render/TerrainRenderer`), prop mới (bạch dương, bụi berry, sậy, lá súng, đá kê, rừng rậm biên),
  lá rơi + bướm, minimap tạm, Graphics Preview trang 7 "Biomes", cờ `--view`.
- Âm môi trường: gió/suối/chim (3 recipe tổng hợp), pool loop riêng trong mixer cho âm môi trường
  (`SoundPriority::Ambient`), thêm `SetLoopVolume`/`LoopActive`.

### Không đổi
Damage, cooldown, EXP, AI, hitbox, độ bền/hồi sinh/Gold của node, Apple drop, Training Ground, kỹ năng, VFX/SFX
pet. Luật mới duy nhất: không đi qua nước sâu và biên rừng (đã duyệt Q15). Bụi berry chỉ là trang trí.
Nhãn HUD đổi "Green Forest" → "Verdant Forest".

### Kiểm chứng
- Build Release + Debug: 0 lỗi, 0 cảnh báo. CTest Release và Debug: **762 checks/bản, 0 failures**
  (+43: `TestTerrain`, `TestEnvironmentAudio`). Flood-fill: 100% ô đi được nối với trại.
- Ảnh đã xem (`Claude outputs/p4a/`): `v1_lake`, `v2_spawn`, `v2_ford`, `v2_grove`, `v4_edge`, `v4_menu`,
  `v4_river`, `v3_lake` (minimap), `gallery_biomes`.
- Hiệu năng (Release, 10 s, cùng máy D7): đi vòng capped 142,5 FPS (D7 142,5); uncapped **914 FPS / 1,09 ms**
  (D7 1 109 FPS / 0,90 ms → shader nền + ambient tốn ~0,19 ms/frame), 1% low 365 FPS; biên rừng uncapped
  945 FPS. RAM working set ~171 MB (D7 ~155 MB: lưới địa hình + texture 3,1 MB + minimap). Khởi động ~1,6 s (D7 ~1,3 s).

### Giới hạn / chưa làm
- **Chưa nghe** âm môi trường (Claude không nghe được). Chưa chơi thử cảm giác lội/đi dọc bờ.
- Ngoài biên Verdant hiện là rừng rậm không đi được; 5 biome còn lại, World Map (M), chuyển tiếp biome: 4A-2.
- Minimap là bản tạm; marker nhỏ ở cửa sổ 1651 px.
- Nhãn "Training Ground" vẫn có thể bị bảng tài nguyên che (lỗi cũ, D7 §1).
- Bộ test chạy với seed mặc định; seed khác chỉ được kiểm tra "khác layout".

---

## 13. Báo cáo 4A-2 — năm biome còn lại + World Map (2026-11-29, chờ duyệt)

Chủ dự án duyệt 4A-1 và yêu cầu "bắt đầu phần tiếp theo". Cùng nhánh `phase-4a-world-biomes`; **4A-1 và 4A-2 đều chưa commit.**
Thiết kế chi tiết: `docs/WORLD_BIOME_DESIGN.md` §8–§12.

### Đã làm
- **Terrain v2:** giữ nguyên cách sinh Verdant đã duyệt (cùng seed, cùng thứ tự; Verdant vẫn 175 cây/150 đá/75 khúc gỗ),
  thêm trọng số 6 biome (chuyển tiếp mềm ~560 đơn vị giữa Verdant và vùng ngoài, ~340 giữa hai biome ngoài), biên thế giới
  tự nhiên (dải 340–940 đơn vị quanh mép bản đồ), sông kéo dài từ hồ băng ở Tundra tới cửa biển ở Coast, 5 đường mòn kéo tới
  landmark mỗi biome (có chỗ lội khi cắt sông ở hạ lưu).
- **Nước theo biome:** Tundra 3 hồ băng (đi được trên băng), Shadow Woods 6 đầm lầy, Golden Dunes 2 ốc đảo, Inferno 5 hồ dung nham
  + 2 kênh dung nham (chặn gần sát mép), Azure Coast biển + 4 đảo nối bờ bằng bãi cạn đi được.
- **Shader nền 6 biome** + chuyển tiếp, đường mòn/bờ/chất lỏng/biên theo biome (§9 thiết kế).
- **26 loại scenery** (bảng dữ liệu `world/Scenery.cpp`, art vector `src/gfx/BiomeArt.inc`, 59 sprite mới): Tundra (thông phủ tuyết,
  đá tuyết, tinh thể băng, bụi sương, gò tuyết), Shadow (cây cổ thụ, nấm khổng lồ, nấm phát sáng, tinh thể bóng tối, dương xỉ),
  Dunes (3 kiểu xương rồng, cọ ốc đảo, sa thạch, bụi khô), Coast (cọ, đá ven biển, san hô, vỏ sò/sao biển, gỗ trôi, cỏ biển),
  Inferno (bazan khe lửa, obsidian, tinh thể lửa, cây cháy, miệng phun, tro than). Rừng biên Shadow Woods dùng tán tối.
- **Hiệu ứng môi trường:** tuyết rơi, đom đóm + bào tử, cát bay, tàn lửa bốc + tro rơi, hải âu bay ngang có bóng; vật phát sáng
  nhấp nháy; tông ánh sáng từng biome (Shadow tím tối, Inferno ấm đỏ, Tundra lạnh, Dunes nắng).
- **Âm thanh:** 5 bed nền mới chuyển mượt theo trọng số biome (bão tuyết, đêm rừng tối, gió cát, sóng biển, dung nham) + tiếng
  điểm xuyết (hải âu, băng nứt, côn trùng đêm, bọt dung nham) + tiếng "Discovered". Suối chỉ cho sông/hồ/đầm (âm lượng 0,30).
- **World Map (M):** trạng thái riêng (tạm dừng như Crafting, Esc/M đóng), cả bản đồ + sương mù vùng chưa đi, tên biome đã khám phá
  ("???" nếu chưa), trại, pet, người chơi. Lần đầu vào biome hiện "Discovered: <tên>". Minimap + nhãn vùng đổi màu theo biome.
- Graphics Preview trang 7 "Biomes (Phase 4A)": 10 khung nền thật + toàn bộ prop mới. `--view` thêm 9 điểm, `--open-map`.

### Quyết định mình tự chọn, cần chủ dự án xác nhận
1. **Nước đóng băng ở Tundra đi được** (hồ băng + thượng nguồn sông) — trông như băng nên mình cho đi trên được.
2. **Scenery ở 5 biome chỉ là vật cản/trang trí**, chưa khai thác được; Wood/Stone/Apple vẫn chỉ ở Verdant cho tới 4C
   (đúng kế hoạch §9 "tài nguyên mới chỉ có hình").
3. **World Map tạm dừng game** (giống Crafting); sương mù khám phá **đặt lại mỗi lần New Game** (chưa có save tới 4H).
4. Đảo nối bờ bằng bãi cạn đi được; biển sâu, dung nham, đầm lầy sâu chặn đường (Q15).

### Không đổi
Toàn bộ Verdant và số liệu gameplay (damage, cooldown, EXP, AI, hitbox, node, Gold, Apple, Training Ground, kỹ năng, VFX/SFX pet).

### Kiểm chứng
- Build Release + Debug: 0 lỗi, 0 cảnh báo. CTest Release/Debug: **832 checks/bản, 0 failures** (+57 cho 4A-2: trọng số, landmark,
  nước theo biome, đảo, biên, scenery đúng biome/không trong nước, khám phá + thông báo). Flood-fill: 100% ô đi được nối với trại
  (gồm cả đảo).
- Ảnh đã xem (`Claude outputs/p4a/`): `b1_tundra/shadow/dunes/coast/inferno`, `b2_map`, `b3_gallery`, `b4_transition`, `b4_island`, `b4_edge`.
- Hiệu năng (Release, 8–10 s mỗi lượt, cửa sổ 1920×1080 lần đo này): uncapped Verdant đi vòng 1 064 FPS, Shadow 895, Coast 1 051,
  Inferno 951, chuyển tiếp 1 063; capped Inferno 140,5 FPS (1% low 127). RAM working set ~190 MB (4A-1 ~171), texture 108,8 MB
  (+59 sprite), khởi động ~1,9 s.

### Giới hạn
- Claude **không nghe được** âm mới; chưa chơi thử cảm giác đi trên băng / bãi cạn.
- Vài prop ven biển đặt được ít hơn số mục tiêu (dải bờ hẹp) — log WORLD ghi rõ, không ảnh hưởng gameplay.
- Kích thước cửa sổ khác giữa các lượt chụp (1766×993 trước, 1920×1080 lần này) nên số FPS không so trực tiếp được với 4A-1.

---

## 14. Quyết định bổ sung 2026-11-29 (Q3, Q8, Dynamic Biome Rotation)

Nguồn: prompt "PHASE 4 — ADDITIONAL DESIGN DECISIONS & DYNAMIC BIOME ROTATION" của chủ dự án. Các quyết định dưới đây
**thay thế** những chỗ mâu thuẫn trong kế hoạch cũ.

### 14.1 Q3 — Player Death & Respawn (chốt, làm ở 4B)

| Mất khi chết | Giữ lại |
|---|---|
| Player Level → 1, Player EXP → 0 | Pet Collection, Pet Level/EXP/Skill Points/Skill Levels, tiến hóa pet |
| Toàn bộ Inventory + Hotbar | Công trình, Windmill, Storage Chest và đồ trong Chest |
| Toàn bộ trang bị (Sword/Axe/Pickaxe đã chế tạo) | World Progress, Biome Rotation Timer, Settings |
| Gold → 0 | |

- Hồi sinh: cấp lại starter items theo hệ thống hiện có (tay không + Apple Crossbow miễn phí); HP đầy; tại trại (spawn, vùng
  được bảo vệ). Hình phạt chỉ áp dụng **một lần** cho mỗi lần chết (cờ "dead/penalty applied" lưu trong save từ 4C).
- Death Screen: "YOU DIED", làm tối cảnh, tóm tắt thứ bị mất / được giữ, nút **RESPAWN** và **SAVE GAME & RETURN TO MENU**.
  Trước 4C nút lưu hiển thị nhưng **khoá** ("Save system arrives with the Save Foundation"), không giả lập lưu.
- Đối chiếu source: Player Level/EXP **đã có** (`Player::Level/AddExperience/SetLevel`, đường EXP `balance.json`), Gold
  nằm trong `Inventory::gold`, trang bị = cờ sở hữu trong `EquipmentSystem`. Chưa có death: `Player::TakeDamage` giữ HP ≥ 1
  ("Death and Respawn arrive in Phase 8"). Không cần thêm hệ level mới.
- Khác thiết kế cũ (`GAME_DESIGN.md` §24): cũ **giữ Gold**, mới **reset Gold về 0**; cũ mất Wood/Stone/Apple, mới mất toàn
  bộ Inventory/Hotbar. Quyết định mới được áp dụng.
- Đề xuất (cần xác nhận, không chặn): pet đang hoạt động đi theo người chơi về trại, **giữ HP và trạng thái KnockedOut/hồi
  sinh hiện tại** (không hồi máu miễn phí khi người chơi chết).

### 14.2 Q8 — Save Foundation trong 4C (chốt)

4C: `SaveManager`, định dạng có version, serialize Player/Inventory/Hotbar, nền world state + building, lưu trạng thái chết,
kiểm tra hợp lệ, backup, ghi an toàn (file tạm → đổi tên, giữ `.bak`). Mỗi subphase sau mở rộng save cùng tính năng:
4D Gold/Shop, 4E Taming, 4F Pet Collection, 4G Boss/World Progression, 4H migration + regression + validation.
Không xoá/ghi đè save cũ không tương thích (đổi tên sang `.incompatible` và báo người chơi).

### 14.3 Dynamic Biome Rotation (chốt hướng, chi tiết kỹ thuật cần thống nhất — §15)

- 6 biome luôn cùng tồn tại; mỗi chu kỳ vị trí biome được xáo trộn. Không bao giờ chỉ còn một biome.
- Mặc định: chu kỳ **12 phút**, cảnh báo **60 s** trước, chuyển đổi **5–8 s** (mình đề xuất 6 s). Cấu hình trong `balance.json`.
- Timer theo thời gian thế giới: không đếm khi game đóng, ở Main Menu, hoặc khi thế giới thật sự dừng (Pause, Settings,
  Crafting, World Map, cửa sổ thu nhỏ). Lưu thời gian còn lại + chỉ số chu kỳ vào save từ 4C.
- **Thay đổi so với prompt Phase 4 gốc §5** ("Không sử dụng cơ chế thay đổi biome theo thời gian"): quyết định mới thay thế.

### 14.4 Phạm vi subphase cập nhật

| Subphase | Thêm vào |
|---|---|
| 4A | Nền tảng Biome Rotation: vùng cố định + gán biome theo seed/chu kỳ, timer, chuyển tiếp hình/âm, HUD đếm ngược, preview, chuẩn bị bảo vệ địa hình/căn cứ, công cụ dev |
| 4B | Wildlife theo biome hiện tại + chuyển tiếp an toàn khi xoay; Player Death & Respawn + Death Screen |
| 4C | Building Protection thật (vùng bảo vệ quanh công trình) + Save Foundation (gồm timer xoay, trạng thái chết) |
| 4D | Gold/Windmill khi xoay (Windmill không bị ảnh hưởng) |
| 4E | Bảo toàn tương tác thuần hoá đang diễn ra khi xoay |
| 4F | Pet Collection không bị ảnh hưởng |
| 4G | Boss encounter rotation (giữ encounter, khoá khu vực tới khi xong) |
| 4H | Tích hợp, persistence, test, tối ưu |

---

## 15. Phân tích khả thi Dynamic Biome Rotation (chờ thống nhất trước khi sửa code)

### 15.1 Kiến trúc hiện tại (sau 4A-2) và chỗ vướng

| Thành phần | Hiện tại | Vướng gì khi xoay |
|---|---|---|
| Vùng biome | 6 vùng cố định: tâm (Verdant) + 5 cung quanh; trọng số tính sẵn **theo biome** | Trọng số gắn chặt biome ↔ vị trí |
| Nước | Mỗi biome có thân nước riêng trong vùng của nó: hồ Verdant + sông, biển + đảo (Coast), hồ băng, đầm, ốc đảo, hồ/kênh dung nham | Nếu biome dời đi mà nước ở lại, nước phải đổi "kiểu" theo biome mới |
| Va chạm nước | Phụ thuộc biome: băng **đi được**, dung nham chặn sát mép (12) còn nước chặn ở 46 | Đổi biome làm đổi va chạm → người đang đứng trên băng có thể bị kẹt giữa hồ khi băng thành nước |
| Prop | Verdant: 175 cây/150 đá/75 khúc gỗ là **node tài nguyên**; 5 biome ngoài: scenery **không** khai thác được | Nếu Verdant dời khỏi trại, trại không còn gỗ/đá → người mới không chế tạo được gì |
| Shader/minimap | Đọc 2 texture trọng số biome cố định; minimap bake 1 lần (~vài chục ms) | Phải đổi được phân bố biome lúc chạy, có chuyển mượt |
| Sinh thế giới | Toàn bộ thế giới sinh lúc khởi động ~73 ms (terrain + prop + node) | Sinh lại sinh thái trong 1 frame sẽ gây giật 40–70 ms |

Kết luận: **khả thi mà không viết lại World System** nếu tách hai lớp — *địa hình cố định* (vùng, nước, sông, đường mòn,
trại, biên) và *lớp sinh thái theo biome* (màu nền, kiểu nước, prop, tài nguyên, hạt, âm, sau này mob/boss).

### 15.2 Thiết kế đề xuất

1. **Vùng cố định + bảng gán.** Giữ 6 vùng hiện có (tâm + 5 cung) làm *region*. Lưu trọng số **theo region** (thay cho theo
   biome). Bảng gán `assignment[region] = biome` sinh từ `(seed, rotationIndex)` bằng hoán vị có seed → luôn đủ 6 biome
   (hoán vị không thể làm mất biome). `BiomeWeight(p, b) = Σ regionWeight(p, r) · [assignment[r] == b]` — rẻ, không cần sinh lại lưới.
2. **Địa hình và va chạm không bao giờ đổi khi xoay.** Mọi thân nước giữ nguyên hình và **cùng một quy tắc va chạm** (đề xuất:
   bỏ "băng đi được" và gộp ngưỡng dung nham về cùng mức với nước sâu). Chỉ *cách vẽ* đổi theo biome hiện tại: hồ của vùng thành
   hồ băng, đầm lầy, ốc đảo hay hồ dung nham. Nhờ đó không ai bị kẹt vì nước/dung nham xuất hiện dưới chân, và không có nước/dung
   nham mới xuất hiện dưới công trình (công trình chỉ đặt được trên đất khô từ 4C).
3. **Lớp sinh thái sinh lại theo (seed, region, biome).** Mỗi lần xoay, sinh tập prop mới cho từng vùng từ địa hình cố định +
   bảng prop của biome mới (cùng luật đặt đang dùng). Làm **rải rác trong 60 s cảnh báo** (ngân sách ~2 ms/frame, hoặc luồng
   phụ cho phần tính toán thuần) → lúc chuyển chỉ bật/tắt, không giật.
4. **Chuyển tiếp 6 s "loang tự nhiên".** Shader nhận bảng gán cũ, bảng gán mới và tiến độ `t`; mỗi điểm chuyển khi
   `noise(p) < t` với mép mềm → tuyết/cát/tro **lan dần** trên mặt đất thay vì đổi màu cả màn hình. Prop cũ co/mờ đi và prop mới
   mọc lên theo cùng mặt nạ noise tại vị trí của chúng. Hạt, ánh sáng, âm nền crossfade theo trọng số cũ → mới. Hiệu ứng tính theo
   toạ độ thế giới (không phụ thuộc camera).
5. **An toàn khi bật prop mới.** Prop có collider chỉ xuất hiện nếu không đè lên player, pet, mob, công trình hay vùng bảo vệ;
   nếu đang có vật ở đó thì *chờ tới khi trống* (giống cách node tài nguyên đang hồi sinh). Vùng bảo vệ cố định: bãi trại,
   Training Ground, landmark; từ 4C thêm vùng quanh mỗi công trình.
6. **Tài nguyên.** Node đang bị khai thác hoặc ở gần người chơi giữ nguyên tới khi cạn/ra khỏi màn hình rồi mới chuyển. Node
   mới sinh ra ở trạng thái bình thường; vì node hồi sinh 30–60 s còn chu kỳ là 12 phút nên xoay biome không tạo thêm nguồn
   tài nguyên đáng kể. Trạng thái cạn của node trong layout hiện tại được lưu theo id ổn định `(region, biome, index)` từ 4C.
7. **HUD:** nhãn vùng hiện có + icon biome + "Next Biome Shift: mm:ss"; còn 60 s: banner "The world is about to shift!" + âm cảnh
   báo; xong: "Entering <biome nơi người chơi đứng>". Không lộ biome kế tiếp. Minimap/World Map được bake lại cho bảng gán mới trong
   thời gian cảnh báo và đổi cùng lúc chuyển.
8. **Âm thanh:** các bed theo biome đã có sẵn và đã trộn theo trọng số → tự crossfade khi trọng số đổi.
9. **Timer:** `BiomeRotation` trong `GameSession`, chạy bằng dt của thế giới (đứng yên khi pause/menu/thu nhỏ).
10. **Công cụ dev** (chỉ build `ELYMON_DEV_TOOLS` + cờ dòng lệnh): ép xoay ngay, đặt lại timer, dừng timer, chọn bảng gán thử,
    overlay debug (F3) hiện bảng gán region→biome, đồng hồ, vùng bảo vệ. Cờ `--rotation-interval S`, `--rotate-at-frame N`.
    Graphics Preview: trang xem trước chuyển tiếp từng cặp biome.
11. **Hiệu năng ước tính:** shader thêm 1 phép trộn hai bảng gán (rẻ); bộ nhớ giữ hai tập prop trong 6 s (~+7 000 prop);
    sinh lại sinh thái + bake minimap được chia nhỏ trong 60 s. Mục tiêu: không frame nào > 16,7 ms do xoay.
12. **Save (4C):** seed, rotationIndex, thời gian còn lại, pha (bình thường/cảnh báo/chuyển), trạng thái node; sinh thái tái tạo
    tất định từ (seed, index) khi load.

### 15.3 Vấn đề cần chủ dự án chốt trước khi mình sửa code

| # | Vấn đề | Lựa chọn | Đề xuất |
|---|---|---|---|
| R1 | **Azure Coast và biển** — biển + đảo là địa hình cố định ở vùng Đông Nam | A) Coast **cố định** ở vùng có biển, 5 biome còn lại xoay giữa 5 vùng (gồm vùng trung tâm). B) Cả 6 biome xoay; biển giữ nguyên hình nhưng đổi kiểu theo biome mới (biển băng trôi, đầm tối, "biển dung nham"...), còn Coast ở vùng khác chỉ có bãi cát + đầm phá từ các hồ của vùng đó | **A** — giữ bản sắc bãi biển, không có biển dung nham khổng lồ; vẫn đủ yêu cầu "Verdant có thể thành Tundra"… |
| R2 | **Va chạm nước khi xoay** | A) Mọi chất lỏng chặn như nhau, không đổi khi xoay (bỏ băng đi được). B) Giữ băng đi được → phải đẩy người chơi ra khỏi hồ trước khi băng tan, dễ kẹt | **A** (an toàn, đơn giản; băng vẫn có hình băng) |
| R3 | **Tài nguyên ngoài Verdant** — trại có thể nằm ở Tundra/Inferno sau khi xoay | A) Ngay trong 4A: cây/đá chính của mỗi biome là node Wood/Stone với **đúng số liệu node hiện tại** (độ bền, hồi sinh, Gold, EXP); Apple chỉ rơi từ cây Verdant. B) Chờ 4C mới có tài nguyên biome | **A** (nếu không, người chơi mới ở trại không phải Verdant sẽ không có gỗ để chế tạo) |
| R4 | Mỗi lần xoay mọi vùng đều phải đổi biome? | A) Có (hoán vị không điểm cố định, trừ Coast nếu R1=A). B) Cho phép vài vùng giữ nguyên | **A** — thấy rõ "thế giới đã đổi" |
| R5 | Trại / Training Ground / landmark luôn là vùng bảo vệ (không prop rắn, không mob tấn công trong bán kính trại từ 4B) dù biome là gì | — | Có |
| R6 | Thông báo "Discovered" khi biome đổi vị trí | A) Giữ "Discovered" cho lần đầu thấy biome, thêm "Entering <biome>" sau mỗi lần xoay. B) Bỏ discovery | **A** |
| R7 | Ba điểm 4A-2 bạn chưa trả lời: World Map tạm dừng game; sương mù khám phá đặt lại khi New Game (lưu từ 4C); đảo nối bãi cạn | — | Giữ như đã làm |
| R8 | Đồng hồ "Next Biome Shift" cũng dừng khi mở World Map (vì World Map đang tạm dừng game) | — | Có, nhất quán với "pause thật" |

### 15.4 Những gì đã làm ở 4A-2 sẽ đổi khi triển khai rotation

- `Terrain`: trọng số theo region thay vì theo biome; hồ/đầm/ốc đảo/hồ dung nham trở thành "hồ của vùng" (giữ hình, đổi kiểu);
  bỏ băng đi được (nếu R2=A); thêm bảng gán + 2 texture trọng số region cho shader.
- `World`: prop chia thành *địa hình cố định* (đá kê, trại...) và *sinh thái theo vùng* (sinh lại được); node tài nguyên theo
  biome (nếu R3=A).
- Shader: nhận hai bảng gán + `t`. Minimap/World Map: bake lại theo bảng gán.
- Không viết lại `World`/`Terrain`/`CollisionSystem`; giữ toàn bộ art, shader từng biome, âm, scenery.

---

## 16. Báo cáo — nền tảng Dynamic Biome Rotation (2026-11-29, đã duyệt)

**Review chủ dự án 2026-11-29:** "Duyệt rotation".

Chủ dự án trả lời "Duyệt theo đề xuất" cho R1–R8. Cùng nhánh `phase-4a-world-biomes`, **chưa commit**.

### Đã làm
- **Vùng cố định + bố cục.** `Terrain` lưu 6 vùng (số vùng = biome ban đầu; vùng 4 = Đông Nam có biển). `World::AssignmentFor(k)`:
  bố cục 0 = bản đồ gốc; mỗi bố cục sau là hoán vị theo seed, Coast luôn ở vùng biển (R1), 5 biome còn lại đều đổi vùng (R4).
- **Địa hình và va chạm không đổi** (R2): mọi chất lỏng chặn ở cùng ngưỡng; băng chỉ còn là hình (không đi được), dung nham chặn như
  nước sâu. Hồ/đầm/ốc đảo/hồ dung nham là "hồ của vùng", đổi kiểu theo biome đang ở đó.
- **Sinh thái theo vùng:** `World::BuildEcology` (thuần, an toàn đa luồng) dựng prop cho từng vùng theo biome được gán: Verdant dùng luật
  4A-1 (số lượng theo diện tích vùng; bố cục 0 vẫn 175 cây/150 đá/70 khúc gỗ), biome khác dùng bảng scenery (thêm `resource`). Prop tĩnh:
  5 khúc gỗ ở trại, đá kê chỗ lội.
- **Tài nguyên mọi biome** (R3): thông tuyết, cây cổ thụ, cọ, cây cháy → Wood (số liệu node cây); gỗ trôi → Wood (khúc gỗ); đá tuyết,
  sa thạch, đá ven biển, bazan → Stone (số liệu node đá). Táo chỉ rơi từ cây Verdant. Cây/đá biome rung khi chặt, để lại gốc/biến mất và
  mọc lại như node Verdant.
- **Đồng hồ** (`balance.json → world.biomeRotation`: 720 s, cảnh báo 60 s, chuyển 6 s): chỉ chạy bằng thời gian thế giới (dừng ở menu, Pause,
  Settings, Crafting, World Map, cửa sổ thu nhỏ). Khi bắt đầu cảnh báo: bố cục kế tiếp được dựng trên luồng phụ, ảnh minimap cũng bake trên
  luồng phụ.
- **Chuyển tiếp 6 s:** shader trộn bố cục cũ → mới theo một mặt trước noise (cùng mặt trước cho prop): tuyết/cát/tro lan dần, có dải lấp lánh
  dọc mặt trước; prop cũ co/mờ, prop mới mọc lên; hạt, tông ánh sáng, âm nền đổi theo trọng số; âm cảnh báo + âm "shift".
- **An toàn:** prop mới có collider chỉ hiện khi chỗ trống (player, pet, mục tiêu); node đang chặt gần người chơi được giữ tới khi xong hoặc
  rời xa; vùng bảo vệ (trại, Training Ground, 5 landmark) không bao giờ có vật cản mới (R5). Chưa có công trình (4C sẽ thêm vùng bảo vệ quanh công trình).
- **HUD:** "Next Biome Shift mm:ss" dưới nhãn vùng (biểu tượng xoáy, nhấp nháy cam trong 60 s cuối, thanh tiến độ khi đang xoay); banner
  "The world is about to shift!" và "Entering <biome>" (R6, không lộ biome kế tiếp). Minimap/World Map cập nhật khi xoay xong; tên biome trên
  World Map theo bố cục hiện tại.
- **Công cụ dev:** build `ELYMON_DEV_TOOLS` F1 xoay ngay, F2 đặt lại đồng hồ, F4 dừng/chạy đồng hồ, F5 nhảy bố cục kế; F3 hiện số bố cục, pha,
  vùng→biome và vòng vùng bảo vệ; cờ `--rotation-interval S`, `--rotation-index K`, `--rotate-at-frame N`, `--rotation-freeze T`.
  Graphics Preview trang 7: hàng "Biome rotation preview" (khu trại dưới 5 bố cục đầu).

### Thay đổi so với 4A-2 (theo R2/R3)
- Hồ băng/thượng nguồn đóng băng **không còn đi lên được**; dung nham chặn như nước sâu (ngưỡng chung).
- Cây/đá chính của 5 biome **khai thác được** (Wood/Stone, số liệu node cũ). Verdant không đổi.

### Kiểm chứng
- Build Release + Debug 0 lỗi/0 cảnh báo; CTest **870 checks/bản, 0 failures** (+38: bố cục luôn đủ 6 biome, Coast cố định, mọi biome đổi vùng,
  tất định; sinh thái đúng biome, vùng bảo vệ trống, không vật cản trong nước, có Wood/Stone gần trại ở mọi bố cục; va chạm không đổi sau xoay;
  node đang chặt được giữ rồi bỏ; không vật cản mọc lên người chơi; đồng hồ chỉ chạy theo thời gian thế giới; chu kỳ calm→warning→shifting→calm;
  node tài nguyên dựng lại đủ; banner; New Game quay về bố cục 0).
- Ảnh đã xem: `r1_mid` (đang xoay, trại Verdant → Inferno, HUD "The world is shifting..."), `r1_after` (sau xoay, "Discovered: Inferno Highlands",
  đồng hồ 11:59), `r2_preview` (hàng xem trước bố cục).
- Hiệu năng (Release, đi vòng, chu kỳ ép 20 s để lần xoay nằm trong 28 s đo): lần 2 capped **142,3 FPS, frame dài nhất 8,1 ms, 0 frame > 16,7 ms**;
  uncapped 867 FPS, frame dài nhất 13,6 ms. Lần 1 capped có 3 lần khựng cửa sổ > 100 ms (tổng 1,3 s), không lặp lại ở lần 2 và lượt uncapped —
  cùng loại khựng ở bước swap/poll cửa sổ D7 đã ghi, nhưng chưa loại trừ hẳn. Khởi động ~2,2 s (dựng sinh thái bố cục 0).

### Giới hạn
- Chưa nghe âm cảnh báo/xoay mới. Chưa chơi thử một chu kỳ 12 phút thật.
- Mob (4B), công trình (4C), save đồng hồ xoay (4C), boss (4G) chưa có — chỉ chuẩn bị điểm nối (vùng bảo vệ, `ClearCircle`, remap prop).
- Bố cục xoay quanh 5 vùng nên Verdant có thể quay lại trại sau 2 lần xoay (hoán vị ngẫu nhiên theo seed).

---

## 17. Báo cáo 4B-1 — hệ thống Wildlife + 5 loài Verdant + Player Death & Respawn (2026-11-29, chờ duyệt)

Chủ dự án duyệt và yêu cầu commit 4A (`32adebb`), rồi yêu cầu "làm luôn 4B". 4B được chia: **4B-1** (toàn bộ hệ thống, 5 loài
mẫu ở Verdant, chết/hồi sinh, Death Screen) — lượt này; **4B-2** (19 loài còn lại, đòn xa) — chỉ khi chủ dự án yêu cầu.
Thiết kế đầy đủ, bảng số và câu hỏi mở: `docs/WILDLIFE_DESIGN.md`.

### Đã làm
- **Dữ liệu** `data/wildlife.json` + `data/WildlifeDatabase`: 24 loài theo §5 (HP, DEF, đòn, sát thương, tốc độ, tầm phát hiện,
  leash, lãnh thổ, EXP, Gold, tỉ lệ Shard, số tổ, bầy, respawn, cao độ giọng, loài pet thuần hoá thành). 5 loài Verdant bật.
- **Thú hoang = `Unit` loại `Wild`**: pet, skill, status đánh trúng như mục tiêu thường (không đổi combat/skill của pet).
  `UnitSystem::Damage` ghi nguồn (pet / player); status do pet gây cũng tính là pet chạm; danh sách chết trả về cho GameSession.
- **`systems/WildlifeSystem`**: tổ theo vùng, chỉ tồn tại khi vùng hiển thị biome của loài (layout đầu 66 tổ / 107 con); AI 8 trạng thái;
  passive bỏ chạy (nước rút rồi mệt), Wild Fox cắn trả khi bị dồn, neutral đánh trả kẻ đánh nó, aggressive săn và gọi bầy; trại an toàn 900
  (aggressive không chọn mục tiêu trong trại, né trại, bỏ cuộc khi player vào trại; tổ sói ≥ 1700 từ trại); leash/bỏ cuộc + hồi máu khi về;
  đòn Bite và Charge có telegraph; LOD (đầy đủ 2400, thưa 2400–4200, ngủ > 4200); sinh lại ngoài tầm nhìn; **xoay biome**: tổ của biome
  đã rời vùng nghỉ hưu, con đang đánh đánh nốt, con khác rời đi (mờ dần) hoặc biến mất ngoài tầm nhìn, tổ biome mới sinh dần trong 2–30 s.
- **Player đánh thú**: cú vung tay/công cụ trúng thú trước tài nguyên; sát thương = công cụ + Attack Bonus; đẩy lùi nhẹ.
- **Thưởng**: player nhận EXP + Gold của loài (+ Shard theo tỉ lệ) cho mọi con đội hạ; pet kill 100% EXP, assist 60% (pet gây sát thương /
  status, hoặc đang hồi máu/khiên/buff player trong 10 s), không bao giờ cả hai; chữ nổi "+X EXP", "+X ASSIST EXP", "+X Gold".
- **Player Death (Q3)**: đòn thú gây sát thương "lethal" (`Player::TakeDamage(dmg, true)`), hình nộm sparring vẫn không giết được;
  `GameSession::Die()` áp phạt **một lần** (Lv 1, EXP 0, Inventory + Gold 0, mất công cụ), thế giới dừng; `GameState::Dead`;
  `ui/DeathScreen` (YOU DIED, Defeated by …, LOST/KEPT, RESPAWN, SAVE GAME & RETURN TO MENU khoá + tooltip 4C); **Respawn** ở trại,
  HP đầy, pet về cạnh (giữ máu/trạng thái ngất), 5 s bảo vệ, thú đang săn bỏ cuộc.
- **Hình**: 5 rig SVG mới (`tools/gen_wildlife_svg.py` → `assets/svg/pets/wild_*/a/`): Wild Fox (dáng Red Fox C, lông tự nhiên, không
  lửa), Rabbit, Deer (gạc tĩnh `crestMode 2`), Wild Boar (thân thùng, bờm, nanh), Wolf (xám, bờm cổ). Vẽ qua proxy `Pet` mỗi slot, không aura
  nguyên tố; mờ/thu nhỏ khi xuất hiện/rời đi; tư thế gồng khi telegraph; mắt nhắm khi nằm nghỉ; thanh máu + tên chỉ khi bị thương/đánh nhau;
  dấu "!" khi giật mình/lao vào; khói nhẹ khi bị hạ; bụi khi lợn lao.
- **Âm**: 11 recipe tổng hợp (`systems/WildlifeAudio`), mỗi loài một cao độ (`SoundParams::pitch`, `SoundCue::pitch` mới).
- **Dev**: `--spawn-wild id,id…`, `--die-at-frame N` (nhân vật mẫu Lv 8 bị Wolf hạ); Graphics Preview trang 8 "Wildlife (Phase 4B)".

### Không đổi
- Combat/skill/status/AI của pet, số liệu pet, công cụ, tài nguyên, rotation, sparring dummy (không gây chết). Bài test cũ không bật wildlife
  (`SetWildlife` không gọi → không có thú), nên giữ nguyên kết quả.

### Kiểm chứng
- Build Release + Debug 0 lỗi / 0 cảnh báo; CTest **917 checks/bản, 0 failures** (+47 `TestWildlife`: dữ liệu 24 loài, art, âm; tổ đúng
  vùng/biome, xa trại, không trong nước; LOD ngủ; thỏ chạy và bỏ xa; lợn mặc kệ rồi đánh trả có telegraph, gây sát thương, bỏ cuộc và hồi máu;
  sói săn ngoài trại, không vào trại; thưởng kill/assist/không góp sức, Gold, EXP player; sát thương không lethal không giết; chết → phạt đúng,
  một lần, thế giới đứng; hồi sinh ở trại, đầy máu, bảo vệ 5 s; sau xoay biome tổ khớp biome mới, thú cũ rời đi rồi biến mất, chỗ mới có ≥ 30 con).
- Ảnh đã xem (`Claude outputs/4b/`): `wild_ring2` + `wild_crop` (5 loài trong game), `bite_150` (telegraph quạt cắn của sói), `bite_175`
  (-16 trúng player), `hunt` (sói đuổi, "!" đỏ, thanh máu + tên), `death2` (Death Screen đầy đủ), `gallery_wild` (trang Wildlife).
- Hiệu năng Release, đi vòng trong rừng 15 s: uncapped **938 FPS** (p99 1,68 ms, update 0,024 ms), capped **142,4 FPS**, 0 frame > 16,7 ms,
  RAM ~200 MB như trước. Lượt ép xoay biome bằng `--rotate-at-frame`: 140,4 FPS, 2 frame > 16,7 ms (dài nhất 69 ms ở frame kết thúc xoay, phần
  render: minimap vẽ lại đồng bộ vì đường ép xoay của dev bỏ qua 60 s cảnh báo nên không có bản vẽ minimap chuẩn bị sẵn — có từ 4A, xoay tự
  nhiên chuẩn bị trên luồng phụ). Cập nhật AI thú trong frame đó 0,9 ms.

### Giới hạn / chưa làm
- 19 loài còn lại (4B-2), đòn xa Spit/Web. Âm thú/chết/hồi sinh **chưa ai nghe**. Chưa chơi thử dài để cân bằng (mọi số liệu là số thử).
- Pet không tự đánh trả thú đang tấn công (giữ AI pet hiện có) — câu hỏi mở.
- Thú hoang chưa lưu vào save (4C/4H); nút lưu ở Death Screen khoá tới 4C.
- Nhãn "Training Ground" đè panel tài nguyên ở một số góc camera (lỗi cũ, chưa sửa).

---

## 18. Review 4B-1 lượt 2 (2026-11-30, chờ duyệt)

Chủ dự án yêu cầu commit tạm 4B-1 (`24a36e6`), rồi yêu cầu bốn thay đổi. Hai điểm mơ hồ đã hỏi và chủ dự án chọn: bản đồ **diện tích ×2**
(không phải mỗi cạnh ×2), **gấu và hổ ở Verdant, sư tử ở Golden Dunes**.

### Đã làm
1. **Thú passive không chạy khi thấy người** — Rabbit, Deer, Wild Fox đứng yên / đi lang thang kể cả khi player hoặc pet ở sát bên; chỉ chạy khi
   bị tấn công (sát thương hoặc status/khống chế của player hay pet). Cáo hoang vẫn có 50% cắn trả khi bị dồn.
2. **Thú lớn cấp cao** — `bear`, `tiger` (Verdant), `lion` (Golden Dunes) trong `data/wildlife.json`, `elite: true`:
   HP 850–1100, DEF 9–14, sát thương 26–30, EXP 360–420, Gold 16–20, Shard 30–35%; 1 tổ mỗi vùng chuẩn (sói 3, lợn 9), respawn 300 s,
   tổ cách trại ≥ 3000 (`rules.eliteCampDistance`). Gấu vả (Swipe), sư tử cắn, hổ **vồ** (`WildAttack::Pounce`: gồng 0,45 s, lao 3,2 × runSpeed,
   làn cảnh báo). Tên vàng, thanh máu to, luôn hiện. 3 rig SVG mới trong `tools/gen_wildlife_svg.py` (gấu thân tròn bướu vai, móng sáng; hổ cam
   sọc chữ V, đuôi khoanh; sư tử bờm lớn, đuôi chùm), mỗi con một chuyển động.
3. **EXP pet** — kill 100% → **150%**, assist 60% → **90%** EXP của con thú; vẫn không nhận cả hai. Chỉnh được ở `rules.petKillExp/petAssistExp`.
4. **Bản đồ diện tích ×2** — 14 400² → **20 400²**; Verdant bán kính 3700 → 5230. `Terrain::MapScale()` (≈ 1,417) nhân khoảng cách vùng ngoài (biển,
   ao/hồ, landmark, nguồn/cửa sông, đảo, kênh dung nham); số hồ Verdant, ao vùng ngoài, đảo, kênh dung nham, chỗ lội ×2; kích thước giữ nguyên.
   Số prop trong data là "cho 14 400²", `World` nhân theo diện tích nên mật độ không đổi: 351 cây, 301 đá, 145 khúc gỗ, 803 bụi, 10 422 scenery,
   38 hồ/ao, 6 đảo, 6 chỗ lội, 23 762 prop. Tổ thú cũng theo diện tích: 118 tổ / 189 con.
- **Lỗi cũ sửa kèm**: giữa kênh dung nham chỉ sâu 36–42 (< ngưỡng chặn 46) nên đi xuyên được, trái R2; kênh nay rộng hơn (bán rộng 26–72) và chặn đúng.
  Test cũ không bắt được vì đo ở điểm lệch khỏi kênh.

### Không đổi
- AI/combat/skill pet, công cụ, tài nguyên (số mỗi node), rotation (12 phút / 60 s / 6 s), luật chết/hồi sinh.

### Kiểm chứng
- Build Release + Debug 0 lỗi / 0 cảnh báo; CTest **949 checks/bản, 0 failures** (+32: thỏ/hươu không chạy khi player đi tới, chạy khi bị đánh;
  thú lớn hiếm hơn lợn/sói, mạnh hơn, tổ xa trại, hổ vồ; EXP 150%/90%; bản đồ 20 400², lưới 639², diện tích ×2, hồ Verdant ×2, mật độ cây/đá
  giữ nguyên; test đảo và dung nham chặt hơn).
- Ảnh đã xem (`Claude outputs/4b/`): `gallery_wild2` (8 loài, cận cảnh), `beasts` (gấu/hổ/sư tử trong game, làn vồ của hổ, tên vàng),
  `pounce_120`, `map_big` (World Map 20 400²: bố cục như cũ, rộng hơn).
- Hiệu năng Release, đi vòng 15 s: uncapped **965 FPS** (p99 1,51 ms), capped **141,9 FPS**, 0 frame > 16,7 ms; khởi động ~2,4 s; RAM ~217 MB
  (trước ~200 MB).

### Giới hạn
- Số liệu thú lớn là số thử; chưa chơi thử. Âm thú vẫn chưa ai nghe (gấu/hổ/sư tử dùng chung recipe, cao độ trầm hơn).
- Lần xoay biome dựng sinh thái gấp đôi prop trên luồng phụ trong 60 s cảnh báo — chưa đo một lần xoay tự nhiên trên bản đồ mới.
- Sư tử là loài duy nhất ở Golden Dunes cho tới 4B-2.

---

## 19. Phase 4B-2 + tăng EXP (2026-11-30, chờ duyệt)

Chủ dự án duyệt §18 và yêu cầu: tăng EXP cho player và pet (chặt cây, đào đá, hạ thú) vì nhịp độ game hơi lâu, rồi "qua phần tiếp theo" = 4B-2.

### Đã làm
- **EXP** (`data/balance.json`, `data/wildlife.json` rules):

  | Nguồn | Cũ | Mới |
  |---|---|---|
  | Chặt cây / khúc gỗ (mỗi Wood) | 3 | **6** |
  | Đào đá (mỗi Stone) | 5 | **10** |
  | Cho pet ăn (Apple Crossbow) | 25 | **40** |
  | Hạ thú — player | 100% EXP loài | **200%** (`playerKillExp`) |
  | Hạ thú — pet hạ đòn cuối | 150% | **250%** (`petKillExp`) |
  | Hạ thú — pet assist | 90% | **150%** (`petAssistExp`) |

  Ví dụ: một con sói (90) cho player 180 EXP (Lv 1→2 cần 100), pet 225 nếu tự hạ. Đường cong EXP theo cấp không đổi.
- **19 loài còn lại** bật trong `data/wildlife.json` (đủ 27 loài, mọi biome có thú) với rig SVG riêng — chi tiết `docs/WILDLIFE_DESIGN.md` §10.
- **Đòn xa** Spit / Web (`WildlifeSystem::Shot`): gồng có vạch ngắm, đạn bay vẽ riêng (than: lõi nóng viền tối, vệt khói; tơ: đĩa trắng xoay có sợi), tơ làm chậm,
  âm tổng hợp mới `wild/spit`, `wild/web`; thú bắn xa giữ khoảng cách.
- **Elite vùng ngoài** hiếm như gấu/hổ/sư tử; Magma Beetle thành elite thật. Dơi to hơn (bán kính 16 → 20) để cánh đọc được.
- **Tổ thú hung dữ tránh landmark** cuối đường mòn.
- **Graphics Preview trang 8** thành lưới 27 loài (ô lẻ đang đi để xem dáng đi/đuôi).

### Kiểm chứng
- Build Release + Debug 0 lỗi / 0 cảnh báo; CTest **955 checks/bản, 0 failures** (cập nhật: 27 loài bật, mỗi biome ≥ 3 loài, 6 dạng hoang có mặt, art đủ phần bắt
  buộc, 250–700 con; mới: cóc phun than từ xa và giữ khoảng cách, tơ nhện làm chậm; EXP player 200% / pet 250% / assist 150%; cho ăn 40).
- Ảnh đã xem (`Claude outputs/4b/`): `gallery_all` + `zoom_r2a/r2b/r3a/r3b` (27 loài, cận cảnh 2×), `ranged` (cóc phun trúng −16, nhện), `biome_tundra`
  (tuần lộc, gấu Bắc Cực).
- Hiệu năng Release đi vòng 15 s (474 con trên bản đồ): uncapped **795 FPS** (p99 1,95 ms, update 0,046 ms), capped **141,9 FPS**, 0 frame > 16,7 ms; khởi động
  ~2,8–3,1 s (490 sprite); RAM ~218 MB.

### Giới hạn
- Âm thú/phun/tơ chưa ai nghe. Số liệu 19 loài là số thử, chưa chơi thử.
- Chân của nhện/bọ cạp/cua/bọ hung vẽ cố định trong thân (không bước riêng). Dơi bay nhưng va chạm như thú đi bộ (không bay qua nước).
- Thú vùng Inferno (Salamander, Magma Beetle) tối màu trên nền bazan tối — dễ lẫn hơn các biome khác; có thể tăng viền sáng nếu chủ dự án thấy khó nhìn.
- Dạng hoang chưa thuần hoá được (4E).

---

## 20. Phase 4C-1 — vật phẩm, túi đồ, hotbar, cung tên (2026-11-30, chờ duyệt)

Chủ dự án yêu cầu commit 4B-2 (`2169bf8`) rồi "qua nốt phần tiếp theo" = 4C, kèm yêu cầu chạy game test ở màn hình laptop (màn hình mở rộng).
4C lớn nên chia: **4C-1** vật phẩm / túi đồ / hotbar / cung tên (lượt này); **4C-2** công trình (Build Menu B, Spike, Wooden Wall, Windmill,
Storage Chest, vùng bảo vệ công trình khi xoay biome, thú phá công trình); **4C-3** Save Foundation (§14.2). Mỗi phần dừng duyệt.

### Đã làm
- **Màn hình laptop**: cờ `--monitor laptop|primary|N` (laptop = màn hình vật lý nhỏ nhất, ở đây 1920×1200, 344 mm); mọi lượt test/chụp/đo đều dùng.
- **Vật phẩm** (`core/Inventory`, `data/items.json`): 19 vật phẩm, nhóm, stack, ô nhà, mô tả.
- **Túi đồ 33 ô** = hotbar 0–8 + ba lô 9–32 (một vùng chứa); Gold riêng. Công cụ là vật phẩm; quyền sở hữu suy ra từ túi đồ.
- **Hotbar 9 ô** (phím 1–9, click chuột): ô khoá gợi ý (Q7), ô trống = tay không, số đếm, hồi chiêu, thanh lực kéo cung + số tên.
- **Màn hình túi đồ (Tab)** không dừng thế giới: kéo thả / gộp / đổi chỗ, Shift-click, chuột phải chia đôi, Sort, lọc, tooltip, Gold, tab Statistics.
- **Túi đồ trên đất** (Q6): phần dư khi đầy, gộp túi gần, nhặt khi đi qua, mất sau 10 phút.
- **Meat** ăn hồi 30 HP. **Bow** + **Arrow**: chế tạo (Crafting 5 thẻ), kéo/bắn/tên bay/cắm, âm tổng hợp, sát thương tính là đòn của player.
- **Vật phẩm rơi từ thú**: bảng `drops` cho đủ 27 loài (`docs/INVENTORY_DESIGN.md` §5).
- **Chết**: mất mọi vật phẩm, trả lại Apple Crossbow; Death Screen liệt kê vật phẩm mất.
- **Graphics Preview** trang 3: 10 icon mới + túi đồ.

### Không đổi
- Số liệu công cụ, tài nguyên (mỗi nhát), táo, nỏ táo, pet, thú, rotation; phím cũ 1–6 vẫn đúng chỗ (Sword/Axe/Pickaxe/tay không/Apple/Feeder).

### Kiểm chứng
- Build Release + Debug 0 lỗi / 0 cảnh báo; CTest **992 checks/bản, 0 failures** (+37 `TestInventory`: ô nhà, stack 999, gỡ, kéo thả gộp/đổi, Shift-click,
  chia đôi, Sort, đầy túi; ván mới / ô khoá / công cụ vừa chế tạo vào tay / phím 9; ăn thịt; túi đồ rơi, nhặt, hết hạn; cung cần Lv 5, giá, chỉ một,
  tên theo bó, phím 7, kéo đầy, thả bắn đúng một tên, tên trúng thú, hết tên không kéo; hươu rơi thịt, mọi loài có bảng rơi hợp lệ; chết mất đồ giữ nỏ táo).
  Toàn bộ 955 check cũ vẫn đạt sau khi chuyển túi đồ.
- Ảnh đã xem (`Claude outputs/4c/`): `inventory` (túi đồ + hotbar), `crafting` (5 thẻ), `bow_draw2` (kéo cung, tên lắp), `bow_shot` (tên bay),
  `gallery_items` (icon mới).
- Hiệu năng Release đi vòng 15 s: uncapped **779 FPS**, capped **141,7 FPS**, 0 frame > 16,7 ms, RAM ~219 MB.

### Giới hạn
- Âm cung chưa ai nghe. Số liệu (giá cung/tên, sát thương, thịt hồi 30, bảng rơi) là số thử.
- Bảng túi đồ nằm giữa màn hình nên che nhân vật khi mở (thế giới vẫn chạy).
- Vật liệu thú chưa có công thức dùng ngoài thịt — dành cho Shop (4D), thuần hoá (4E), chế tạo sau này.
- Túi đồ trên đất và túi đồ chưa lưu (4C-3). Chưa có nút vứt vật phẩm.

## 21. Phase 4C-2 — Công trình và cài đặt FPS (2026-12-01)

**B** mở Build. Chọn một thẻ rồi di chuột để xem vị trí đặt. Vòng xanh báo có thể xây, vòng đỏ kèm lý do. Chuột trái đặt liên tiếp, chuột phải hoặc Esc kết thúc. Remove cho phép nhấp lên hình công trình để tháo và hoàn 50% chi phí, làm tròn xuống từng loại.

| Công trình | Khi chơi |
|---|---|
| Spike Block | Thú giẫm gai nhận 20 sát thương cơ bản và bị đẩy nhẹ. Mỗi con chịu tối đa một lần trong 0,8 giây trên cả cụm gai. Player và pet đi qua được. |
| Wooden Wall | Chặn di chuyển. Thú hung dữ tiếp xúc có thể cắn sau khi báo đòn. Công trình hết HP sẽ vỡ. |
| Windmill | Cánh quay và tạo 6 Gold mỗi 60 giây trong thế giới, tối đa 4 cối. Thời gian lẻ được chuyển sang chu kỳ kế tiếp. |
| Storage Chest | G mở rương gần nhất trong tầm 112. Nhấp một chồng vật phẩm để gửi hoặc rút. Khi hết chỗ, phần còn dư ở ô nguồn. Khi tháo hoặc phá rương, đồ đang cất rơi vào túi tại chân rương. |

- Dùng tầm xây/tháo 390 và lưới căn 8 đơn vị. Bảng giá, HP, giới hạn, vùng chọn và kích thước nằm trong `data/buildings.json`. Vị trí xây cần nằm trên đất khô và chừa chỗ cho thực thể, tài nguyên, điểm hồi sinh, sân tập và landmark.
- Công trình, HP, đồng hồ cối và vật phẩm trong rương thuộc thế giới hiện tại. Khi xoay biome, vùng sinh cây đá chừa khoảng trống quanh công trình, kể cả công trình vừa đặt trong thời gian cảnh báo. Lưu thế giới xuống đĩa là phần 4C-3.
- Settings → General → Unlock FPS có hiệu lực ngay khi nhấn. Bật sẽ gỡ giới hạn khung hình và VSync của game. Tắt sẽ khôi phục cấu hình cửa sổ. Tệp settings cũ dùng mặc định Off.
- Mã chính nằm ở `src/core/BuildingActions.cpp`, `src/ui/BuildMenu.cpp`, `src/render/BuildingArt.cpp`, các hệ thống va chạm, thú hoang và xoay biome. Cờ xem thử với `--quickstart otter --monitor laptop` gồm `--open-build`, `--sample-buildings` và `--open-chest`.
- Release và Debug đạt 1.015 kiểm tra mỗi bản. Các trường hợp mới gồm tính phí xây, va chạm, rương đầy, gửi/rút, đồ rơi, tử vong, xoay biome, chu kỳ Gold, hồi chiêu gai, đòn cắn công trình và đọc/ghi cài đặt. Trên màn hình Settings của laptop, bộ đếm hiển thị 141 FPS khi khóa và 644 FPS khi mở. Đây là số đọc tại thời điểm chụp.

## 22. Phase 4C-3 — Save/Load cho bản demo (2026-12-01, chờ chơi thử)

Chủ dự án yêu cầu hệ thống Save/Load tối thiểu để phát hành playable demo. Kiểm tra trước: Save Foundation chỉ có
trong kế hoạch (§14.2), code chưa có SaveManager (chỉ `saves/settings.json`) → viết `core/SaveManager` mới, dùng lại
nlohmann JSON và cách ghi tạm của Settings. Chi tiết định dạng, quy tắc và hạn chế: `docs/SAVE_SYSTEM.md`.

- Lưu: Player Level/EXP/HP/vị trí/tên, 33 ô túi (hotbar + ba lô = trang bị), Gold, ô đang cầm, pet (loài, Level,
  EXP, HP, rank Q/E/F/R → Skill Points tính lại, KO), seed, bố cục + index xoay + thời gian còn lại, công trình (vị
  trí, HP), rương, tiến độ cối xay, túi đồ trên đất, sương mù World Map + biome đã khám phá, số lần chết, trạng thái
  chết + báo cáo Death Screen.
- Auto-save 60 s thời gian chơi; Pause: Save Game, Save & Return to Menu; Main Menu: Continue, New Game có cảnh báo;
  Death Screen: nút lưu đã mở + tự lưu ngay sau hình phạt; đóng cửa sổ khi đang chơi cũng lưu.
- `%LOCALAPPDATA%\ELYMON\slot1.json`, version 1 + checksum, ghi nguyên tử (tmp → đọc lại → thay thế), `.bak` là
  save hợp lệ gần nhất, file hỏng/không tương thích dời sang `slot1.corrupt.json` / `slot1.incompatible.json`.
- Không thời gian trôi khi đóng game: cối xay giữ `millSeconds`, đồng hồ xoay giữ thời gian còn lại.
- Lượt dev không ghi save thật trừ khi có `--save-dir`. Cờ mới: `--save-dir`, `--continue`, `--save-at-frame`,
  `--autosave-seconds`, `--open-pause`, `--confirm-new-game`.

Kiểm chứng: Release/Debug **1062 checks/bản, 0 failures** (+70 `TestSaveSystem`: vỏ file, backup, file hỏng/không
tương thích, chụp → ghi → đọc → khôi phục → chụp lại bằng nhau, tổng item không đổi, load lặp không nhân đôi, save lỗi
không nạp nửa vời, save giữa lúc xoay, save khi chết). Chạy game thật (`--monitor laptop`, thư mục save tạm): lưu ở
frame 150 → thoát → `--continue` cho cùng Lv 6, 920 Gold, hotbar, cối xay/rương/gai, đồng hồ 11:59; chết → tự lưu →
Continue mở lại Death Screen với Lv 1/Gold 0; sửa Gold trong file → checksum bắt, nạp backup; file hỏng không backup
→ thông báo ở Main Menu, Continue khoá. Thư mục save thật không bị lượt test nào ghi. Ảnh: `Claude outputs/save/`.
Chưa đo thời gian ghi/Continue riêng; chưa chơi tay phiên dài với auto-save.
