# WILDLIFE_DESIGN.md — Thú hoang, AI, phần thưởng, chết & hồi sinh (Phase 4B)

Cập nhật: 2026-11-29 (4B-1). Dữ liệu: `data/wildlife.json`. Code: `systems/WildlifeSystem`, `data/WildlifeDatabase`,
`systems/UnitSystem` (Unit loại `Wild`), `core/GameSession` (thưởng, chết/hồi sinh), `ui/DeathScreen`,
`render/CombatRenderer.cpp` (vẽ thú, telegraph), `systems/WildlifeAudio` (âm tổng hợp), art `assets/svg/pets/wild_*`
(sinh bởi `tools/gen_wildlife_svg.py`).

**Mọi con số trong file này là số thử để chơi thử, chờ chủ dự án duyệt** (§5).

## 1. Phạm vi 4B-1 (lượt này) và 4B-2

| | 4B-1 (đã làm) | 4B-2 (sau khi duyệt 4B-1) |
|---|---|---|
| Hệ thống | Toàn bộ: dữ liệu 24 loài, tổ theo vùng/biome, AI, LOD, đòn cắn/húc, thưởng, chết/hồi sinh, Death Screen, xoay biome | Đòn xa (spit/web), đòn đặc biệt (vả của gấu, bay của dơi) |
| Loài xuất hiện | 5 loài Verdant: Rabbit, Deer, Wild Fox, Wild Boar, Wolf | 19 loài còn lại (art SVG riêng từng loài) |
| Art | 5 rig SVG mới | 19 rig |

19 loài còn lại đã có trong `wildlife.json` với `enabled: false` và `art: ""` (chưa sinh ra ở thế giới). Khi một biome
chưa có loài nào được bật, vùng đó chưa có thú.

## 2. Thú hoang là gì trong code

- Mỗi con là một `Unit` loại `UnitKind::Wild`. Pet, skill, status (Burn, Freeze, Petrify...) đánh trúng chúng như mục tiêu
  bất kỳ: **không đổi gì ở combat/skill của pet**.
- Thú hoang **không** dùng Q/E/F/R, chỉ đòn cơ bản theo loài.
- Hình: rig SVG của hệ thống pet (`gfx/PetRig`) với bộ phận riêng từng loài; vẽ qua một `Pet` giả (proxy) mỗi slot,
  nguyên tố `Neutral` nên **không có aura nguyên tố**. Gạc hươu dùng `crestMode 2` (tĩnh, quay theo đầu).
- Nhãn trên đầu: thanh máu + tên chỉ hiện khi con vật bị thương hoặc đang đánh nhau; dấu "!" vàng khi giật mình,
  đỏ khi lao vào tấn công.

## 3. AI

| Trạng thái | Ý nghĩa |
|---|---|
| Idle / Wander / Rest | Đứng, đi lang thang trong lãnh thổ (tâm tổ + `territory`), nằm nghỉ (mắt nhắm; chỉ loài passive) |
| Flee | Chạy khỏi player/pet: nước rút 3,5 s ở `runSpeed`, sau đó chạy mệt (~62% `runSpeed`) — người chơi/pet đuổi kịp được |
| Chase | Đuổi mục tiêu (player hoặc pet) |
| Attack | Gồng đòn (telegraph) rồi ra đòn |
| Return | Bỏ cuộc, về tổ, hồi `returnHealPerSecond` × Max HP mỗi giây |
| Leaving | Biome của vùng đã đổi: đi xa khỏi player và mờ dần (1,6 s), tan thành làn khói nhẹ |

Hành vi theo nhóm:

- **Passive** (Rabbit, Deer, Wild Fox): bỏ chạy khi player đi tới gần (`detect`; player đứng yên thì chỉ ~55% tầm đó) hoặc
  pet tới gần (75%). Bị đánh thì chạy. **Wild Fox** có đòn cắn: khi bị dồn sát (< 150) có 50% cắn trả một lần rồi chạy.
- **Neutral** (Wild Boar): mặc kệ người chơi; bị player hoặc pet đánh (kể cả khống chế) thì quay lại đánh kẻ vừa đánh nó.
- **Aggressive** (Wolf): thấy player/pet trong `detect` thì đuổi; gọi cả bầy (cùng tổ, trong 900) đuổi theo.
  **Không bao giờ vào trại** (vùng an toàn `campSafeRadius` 900 quanh điểm spawn): không chọn mục tiêu trong trại, né trại
  khi di chuyển, bỏ cuộc khi player chạy vào trại. Bỏ qua player trong `respawnProtection` (5 s) sau khi hồi sinh.

Bỏ cuộc (Chase → Return): mục tiêu chết / được bảo vệ / vào trại, mục tiêu bỏ xa hơn `max(2,5 × detect, 600)`, con vật
đi quá `leash` tính từ tổ, hoặc 8 s không áp sát được.

Đòn đánh (có telegraph trên mặt đất, màu đỏ):

| Đòn | Cách ra đòn | Telegraph |
|---|---|---|
| Bite (Wolf, Wild Fox) | Gồng 0,35 s, cắn nếu mục tiêu còn trong tầm × 1,5 | Hình quạt 84° trước miệng, đầy dần |
| Charge (Wild Boar) | Ở xa ≥ 150: cào đất 0,6 s (khoá hướng ở 0,2 s cuối) rồi lao thẳng 2,6 × `runSpeed`, trúng một lần; ở gần: húc ngắn như cắn | Làn chạy đỏ có mũi tên, đầy dần; bụi tung sau lưng khi lao |
| Swipe / Sting | Dùng chung luồng Bite (cho 4B-2) | như Bite |
| Spit / Web | Chưa có loài nào bật; làm ở 4B-2 | — |

Sát thương lên player qua `Player::TakeDamage(dmg, lethal = true)` (DEF + khiên như cũ); hình nộm sparring vẫn **không
thể** giết người chơi. Sát thương lên pet qua `Pet::TakeDamage` (có thể làm pet ngất, có thông báo).

## 4. Sinh và hồi sinh (tổ theo vùng — gắn với Dynamic Biome Rotation)

- Bản đồ có 6 vùng cố định; mỗi tổ thuộc một vùng và một loài, **chỉ tồn tại khi vùng đó đang hiển thị biome của loài**.
- Số tổ mỗi vùng = `perRegion` × (diện tích vùng / diện tích trung bình, kẹp 0,6–1,4); mỗi tổ giữ `pack` con
  (Wolf 2–3, Deer 1–3...). Layout đầu: **66 tổ, 107 con** ở Verdant.
- Vị trí tổ: trọng số vùng ≥ 0,85, đất trống (không nước/dung nham/biên), cách trại ≥ `campSafeRadius` + 120
  (loài aggressive ≥ `aggressiveCampDistance` 1700 + 120), cách Training Ground ≥ 650, cách tổ khác ≥ 380.
- Ván mới: mọi tổ đầy ngay. Con chết → tổ đợi `respawn` giây rồi sinh lại **ngoài tầm nhìn** (cách player ≥ 1250 và
  ≥ `spawnMinDistance` 1100). Slot của con chết giữ 3 s (đạn đuổi / mục tiêu pet không nhảy sang con mới).
- **Khi xoay biome** (cuối 6 s chuyển tiếp): tổ của biome đã rời vùng "nghỉ hưu" — con đang đánh nhau đánh nốt rồi mới đi;
  con ngoài tầm nhìn biến mất; con trong tầm nhìn đi xa và mờ dần (Leaving). Tổ của biome mới xuất hiện và sinh dần
  ngoài tầm nhìn trong 2–30 s. Vùng Coast (cố định) giữ tổ của nó. Công cụ dev nhảy layout (`--rotation-index`, F5)
  dựng lại toàn bộ tổ ngay.
- **LOD**: AI đầy đủ trong 2400 quanh player; 2400–4200 nghĩ 3 lần/giây; ngoài 4200 ngủ hẳn (không cập nhật, được hồi
  đầy máu, quên mục tiêu). Đo: AI ~0,02 ms/frame.

## 5. Phần thưởng (số thử, chờ duyệt)

| Loài | Nhóm | HP | DEF | Đòn | Sát thương | EXP | Gold | Elemental Shard | Tổ/vùng × con | Respawn |
|---|---|---|---|---|---|---|---|---|---|---|
| Rabbit | Passive | 40 | 0 | — | — | 15 | 1 | — | 18 × 1–2 | 45 s |
| Deer | Passive | 120 | 2 | — | — | 35 | 2 | — | 12 × 1–3 | 60 s |
| Wild Fox ★ | Passive (cắn khi bị dồn) | 90 | 4 | Bite | 8 | 30 | 2 | — | 5 × 1 | 90 s |
| Wild Boar | Neutral | 220 | 6 | Charge | 14 | 60 | 4 | — | 9 × 1–2 | 75 s |
| Wolf | Aggressive (bầy) | 260 | 5 | Bite | 16 | 90 | 5 | 8% | 3 × 2–3 | 120 s |

★ = thuần hoá được ở 4E (Wild Fox → Red Fox). Bảng đủ 24 loài nằm trong `data/wildlife.json`.

Quy tắc EXP (giữ nguyên thiết kế cũ "kill 100% / assist 60%, không nhận cả hai"):

- **Player** nhận EXP của loài cho mọi con mà đội (player hoặc pet) hạ được, cộng Gold, và có thể rơi Elemental Shard.
- **Pet** hạ đòn cuối: +100% EXP ("+X EXP" trên đầu pet).
- **Player** hạ đòn cuối, pet có góp sức trong `assistWindow` 10 s (gây sát thương, gây status/khống chế, hoặc đang
  hồi máu/khiên/buff cho player): pet +60% ("+X ASSIST EXP").
- Không góp sức: pet không nhận gì. Pet đang ngất: không nhận gì.
- Đòn tay/công cụ của player lên thú: sát thương = sát thương công cụ + Attack Bonus theo cấp, đẩy lùi nhẹ.

## 6. Player Death & Respawn (Q3, PHASE_4_PLAN §14.1)

- HP về 0 vì đòn thú hoang → chết. Hình phạt áp **một lần** ngay lúc chết: Player Level 1, EXP 0, toàn bộ Inventory
  (Wood, Stone, Apple, Shard, Boss Core), Gold 0, mất công cụ đã chế tạo; tay không được chọn lại.
- Giữ: pet (level, EXP, skill, Skill Point, máu và trạng thái ngất hiện tại — không hồi máu miễn phí), Apple Crossbow
  (đồ khởi đầu), World Map / biome đã khám phá, timer xoay biome, Settings. (Công trình và Chest giữ lại khi có ở 4C.)
- Thế giới dừng hẳn dưới Death Screen (mô phỏng, timer xoay biome, âm thế giới).
- **Death Screen**: cảnh tối dần + viền đỏ, "YOU DIED", "Defeated by a Wolf", hai cột LOST / KEPT, nút **RESPAWN**
  và **SAVE GAME & RETURN TO MENU** (khoá, tooltip: lưu game có ở Save Foundation 4C — không giả lập lưu).
  Nút chỉ bấm được sau khi panel hiện xong (tránh bấm nhầm khi đang giữ chuột).
- **Respawn**: tại trại, HP đầy, status xoá, pet chạy về cạnh người chơi, 5 s được bảo vệ, mọi con đang săn người chơi
  bỏ cuộc về tổ.

## 7. Âm thanh (tổng hợp nguyên bản, mỗi loài một cao độ `pitch`)

`wild/call` (tiếng gọi khi rảnh, nhỏ, cách nhau 10–26 s), `wild/alert` (giật mình), `wild/growl` (gầm khi lao vào),
`wild/bite`, `wild/charge` (khịt + tiếng móng), `wild/hurt`, `wild/die` (rên nhẹ, không ghê), `wild/hit` (đòn của player
trúng lông), `ui/coin`, `ui/death` (nhạc chết trầm, giảm dần), `ui/respawn` (chuông đi lên). Claude không nghe được âm:
cần chủ dự án nghe duyệt.

## 8. Công cụ dev

- `--spawn-wild rabbit,deer,wild_fox,wild_boar,wolf` (cùng `--quickstart`): đặt các con này quanh người chơi.
- `--die-at-frame N`: chết ở frame N với một nhân vật mẫu (Lv 8, tài nguyên, 2 công cụ, bị Wolf hạ) để chụp Death Screen.
- Graphics Preview trang 8 "Wildlife (Phase 4B)": đứng, chạy, cận cảnh 2x, chỉ số từng loài.
- Test: `TestWildlife` (47 check: dữ liệu, tổ, LOD, AI từng nhóm, telegraph, leash, trại an toàn, thưởng/assist,
  chết/hồi sinh, xoay biome).

## 9. Câu hỏi mở cho chủ dự án

1. Bảng số §5 (HP, sát thương, EXP, Gold, mật độ 107 con ở Verdant) — chơi thử rồi chỉnh.
2. Pet **không** tự đánh trả thú đang tấn công player (giữ nguyên AI pet: chỉ đánh khi được ra lệnh chuột phải).
   Có muốn pet tự bảo vệ player/khỏi bị đánh không?
3. Wolf hạ người chơi Lv 1 tay không khá nhanh (16 sát thương/1,4 s; người chơi 100 HP). Tổ sói ở xa trại ≥ 1700, nhưng
   có muốn giảm thêm không?
