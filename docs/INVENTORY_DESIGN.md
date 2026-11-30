# INVENTORY_DESIGN.md — Vật phẩm, túi đồ, hotbar, cung tên (Phase 4C-1)

Cập nhật: 2026-11-30. Code: `core/Inventory` (bảng vật phẩm + túi đồ 33 ô), `core/GameSession` (hotbar, ăn, cung tên, túi rơi, chế tạo),
`ui/InventoryScreen`, `ui/ItemIcon`, `ui/HUD` (hotbar 9 ô), `ui/CraftingMenu` (5 thẻ), `gfx/ItemArt` (icon mới + túi đồ trên đất),
`render/WorldRenderer.cpp` / `CombatRenderer.cpp` (cầm cung, cầm thịt, tên bay, túi đồ). Dữ liệu: `data/items.json` (tên, mô tả, stack),
`data/balance.json` → `items` (thịt, cung, tên, túi), `data/wildlife.json` → `drops`.

**Số liệu là số thử, chờ chủ dự án duyệt.**

## 1. Vật phẩm

| Vật phẩm | Nhóm | Stack | Có từ | Dùng |
|---|---|---|---|---|
| Wood, Stone | Resource | 999 | chặt cây/khúc gỗ, đào đá | chế tạo |
| Apple | Food | 999 (`appleMaxStack`) | 20% mỗi nhát chặt cây | ăn hồi 15 HP / bắn cho pet |
| Meat | Food | 50 | thú (thỏ, hươu, lợn, gấu...) | ăn hồi **30 HP** (chung cooldown với táo); sau này làm mồi thuần hoá (4E) |
| Hide, Fang, Feather, Silk, Chitin, Shell, Ember | Material | 99 | thú (bảng §5) | vật liệu chế tạo / bán ở Shop (4D) |
| Elemental Shard, Boss Core | Special | 99 | thú hiếm / boss (4G) | như trước |
| Sword, Axe, Pickaxe | Weapon / Tool | 1 | chế tạo (C) | như trước, tự lên tier theo level |
| Apple Crossbow | Tool | 1 | đồ khởi đầu | như trước |
| Bow | Weapon | 1 | chế tạo, **Lv 5, 40 Wood + 15 Stone** | §4 |
| Arrow | Weapon | 99 | chế tạo **10 Wood + 2 Stone → 10 Arrow** | đạn của Bow |

Code quyết định vật phẩm nào tồn tại (`ItemId`); `data/items.json` chỉ đổi tên, mô tả, stack. Icon mới vẽ cùng ngôn ngữ với icon tài
nguyên (mảng màu phẳng, mặt sáng, một viền mực), xem Graphics Preview trang 3 "Items & Icons".

## 2. Túi đồ (một vùng chứa 33 ô)

- Ô 0–8 = **hotbar** (phím 1–9, cũng là hotbar dưới màn hình), ô 9–32 = **ba lô** (3 × 8). Một dữ liệu duy nhất, không có hai bản sao. Gold là
  số dư riêng.
- Vật phẩm nhận vào: (1) dồn vào stack sẵn có, (2) ô "nhà" nếu trống — Sword phím 1, Axe 2, Pickaxe 3, Apple 5, Apple Crossbow 6, Bow 7 —,
  (3) ô trống: công cụ/vũ khí/đồ ăn ưu tiên hotbar (phím 8, 9, 4 trước để giữ chỗ cho ô nhà), vật liệu ưu tiên ba lô.
- **Q7 (đã duyệt)**: phím 1–3 của công cụ chưa chế tạo là ô khoá có gợi ý ("craft it with N Wood (C)"); chọn ô đó báo cách chế tạo.
  Ô trống = tay không. Ô táo luôn hiện số đếm (0 màu đỏ) như trước.
- **Q6 (đã duyệt)**: đầy túi → phần dư rơi thành **túi đồ trên đất** (gộp với túi gần đó trong 90 u), thông báo "Inventory full: dropped a bag"
  (không lặp liên tục). Đi qua túi khi có chỗ → nhặt lại (nhặt được bao nhiêu lấy bấy nhiêu). Túi tự mất sau **10 phút** (`bagLifetime`), mờ dần
  10 giây cuối. Chưa lưu vào save (4C-3).

## 3. Màn hình túi đồ (Tab)

- **Không dừng thế giới** (game sinh tồn): vẫn đi lại, dùng kỹ năng pet, phím 1–9; chuột trên bảng không vung công cụ / không ra lệnh pet.
- Kéo thả: chuyển / gộp stack cùng loại / đổi chỗ. **Shift + click**: hotbar ↔ ba lô. **Chuột phải**: chia đôi stack. **Sort**: gộp và xếp ba lô
  theo nhóm. Lọc **All / Gear / Food / Materials** làm mờ vật phẩm khác nhóm. Tooltip: tên, số lượng, nhóm, mô tả. Gold ở góc phải.
- Tab **Statistics** = bảng chỉ số player/pet cũ (Q13: Tab = Inventory, Statistics nằm trong Inventory). Tab hoặc Esc đóng.

## 4. Cung (Bow) — độc lập với Apple Crossbow

- Giữ chuột trái để kéo dây (0,6 s đầy lực, tiếng kẹt gỗ khi bắt đầu), thả để bắn một mũi tên (tiếng "tưng" dây).
- Sát thương **10 → 22** theo lực kéo + Attack Bonus theo cấp; tầm **700** (60% khi kéo nhẹ), tốc độ tên 1150 u/s; hồi 0,8 s; không lên tier.
- Tên trúng thú / bia tập (tính là đòn của player cho thưởng/assist), đẩy lùi nhẹ; gặp cây/đá/biên thế giới thì cắm lại một lúc rồi mờ.
- Hết tên: không kéo được, thông báo cách chế tạo. Ô cung hiện số tên còn lại và thanh lực kéo.
- Hình: cung vector (thân gỗ, dây sáng) trước nhân vật, tay sau kéo dây theo lực, mũi tên lắp khi kéo; tên bay có vệt; âm `bow/draw`, `bow/shoot`,
  `bow/hit` tổng hợp (chưa ai nghe).

## 5. Vật phẩm rơi từ thú (`data/wildlife.json` → `drops`)

| Loài | Rơi |
|---|---|
| Rabbit | Meat 1; Hide 30% |
| Deer / Reindeer | Meat 1–2 / 2; Hide 60% / 70% |
| Wild Fox, Wild Otter, Wild Cheetah | Hide 50–60% |
| Wild Boar | Meat 2; Hide 50% |
| Wolf / Snow Wolf | Hide 1; Fang 60% |
| Bear / Polar Bear | Meat 3, Hide 2, Fang 1 |
| Tiger / Lion | Hide 2, Fang 1, Meat 1–2 |
| Crocodile | Hide 2, Fang 2, Meat 2 |
| Hyena / Wildcat | Hide 60%; Fang 60% / 30% |
| Bat | Hide 30%, Fang 30% |
| Snow Owl | Feather 1–2 |
| Spider | Silk 1–2 |
| Wild Pangolin / Scorpion / Magma Beetle | Chitin 60% / 1 / 2 (+ Ember 2 cho Magma Beetle) |
| Crab / Sea Turtle | Shell 1 (+ Meat 50%) / Shell 1–2 |
| Wild Cobra | Fang 50% |
| Salamander / Cinder Toad | Ember 1 / 80% |

Vật phẩm rơi vào thẳng túi đồ (chữ nổi "+2 Meat"), đầy thì thành túi đồ trên đất.

## 6. Chết

Mất toàn bộ túi đồ (kể cả Bow, Arrow, vật liệu) và Gold như Q3; Apple Crossbow (đồ khởi đầu) được trả lại ở phím 6; hồi sinh cầm tay không.
Death Screen liệt kê mọi vật phẩm bị mất.

## 7. Công cụ dev

`--sample-items` (Lv 6, ba công cụ, Bow, 34 Arrow, táo, thịt, vật liệu, 240 Gold), `--open-inventory`, `--open-crafting`,
`--hold-use FROM TO` (giữ chuột trái trong khoảng frame, ngắm sang phải: chụp kéo cung / tên bay).
