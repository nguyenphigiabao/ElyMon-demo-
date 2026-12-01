# SAVE_SYSTEM.md — Hệ thống Save/Load cho bản demo (Phase 4C-3, 2026-12-01)

Bản tối thiểu cho playable demo: **một save slot**. Thực hiện đúng hướng Save Foundation đã chốt ở
`docs/PHASE_4_PLAN.md` §14.2 (định dạng có version, ghi an toàn file tạm → thay thế, giữ `.bak`, file không
tương thích đổi tên chứ không xoá). Trước lượt này dự án chưa có SaveManager nào (chỉ có `saves/settings.json`),
nên `core/SaveManager` là module mới, dùng lại nlohmann JSON và cách ghi tạm của `GameSettings`.

## 1. Vị trí file

- `%LOCALAPPDATA%\ELYMON\slot1.json` (Windows; đọc biến môi trường bằng API Unicode nên tên user có dấu vẫn
  chạy). Không có `LOCALAPPDATA` → `<thư mục game>/saves/`.
- `slot1.json.bak` — save hợp lệ gần nhất trước lần ghi cuối.
- `slot1.corrupt.json` / `slot1.incompatible.json` — file hỏng / của bản mới hơn, được dời sang bên, **không xoá**.
- `settings.json` giữ nguyên chỗ cũ (`saves/` cạnh game).

## 2. Định dạng

```json
{ "format": "elymon-save", "version": 1, "savedAt": "2026-12-01 11:38:02",
  "checksum": "<FNV-1a 64 của data>", "data": { ... } }
```

`data`:

| Khoá | Nội dung |
|---|---|
| `world` | `seed`, `rotationIndex`, `phase` (calm/warning/shifting), `secondsToShift`, `discovered` (bitmask biome), `explored` (sương mù World Map, run-length) |
| `player` | `name`, `level`, `experience`, `hp`, `x`, `y`, `gold`, `selectedSlot`, `deaths`, `dead` |
| `inventory` | `[ô, "item", số lượng]` cho 33 ô (hotbar 0–8 + ba lô 9–32). Công cụ nằm trong túi = trang bị |
| `pet` | `id`, `level`, `experience`, `hp`, `ranks` [Q,E,F,R], `knockedOutFor` (hoặc `null`) |
| `buildings` | `id`, `kind`, `x`, `y`, `hp`; Windmill thêm `millSeconds`; Chest thêm `contents` |
| `bags` | túi đồ trên đất: `x`, `y`, `life`, `items` |
| `death` | chỉ khi `dead`: báo cáo Death Screen (đồ đã mất — chỉ để hiển thị, không bao giờ trả lại) |

Skill Points không lưu riêng: = điểm theo level − rank đã nâng (tính lại khi load).

## 3. Quy tắc

- **Auto-save** mỗi 60 s thời gian chơi (chỉ khi đang ở Playing; Pause, menu, Death Screen dừng đồng hồ).
- **Pause Menu**: Resume Game, **Save Game**, Crafting, Settings, **Save & Return to Menu**.
- **Main Menu**: **Continue** bật khi có save hợp lệ (hoặc backup hợp lệ). **New Game** khi đã có save → hộp
  "Start a New Game?" (mặc định chọn Cancel). Vào game mới là ghi save mới ngay (save cũ thành `.bak`).
- **Death Screen**: nút **SAVE GAME & RETURN TO MENU** đã mở. Ngoài ra game **tự lưu ngay sau khi chết** (sau
  hình phạt): tắt game lúc đang ở Death Screen rồi Continue vẫn là Lv 1 / Gold 0 / chỉ còn nỏ táo, Death Screen
  hiện lại, chỉ còn Respawn.
- Đóng cửa sổ khi đang trong một lượt chơi cũng lưu (Continue bắt đầu đúng chỗ đó).
- Load không có thời gian trôi: Windmill giữ đúng tiến độ `millSeconds` (không có thu nhập khi game đóng),
  đồng hồ xoay biome tiếp tục từ thời gian còn lại.
- Lưu giữa lúc đang xoay biome: index đã tăng → load vào bố cục đích, trạng thái calm, đếm lại 12 phút. Lưu trong
  phút cảnh báo: load với thời gian còn lại, cảnh báo bật lại ngay frame đầu (bố cục chuẩn bị lại trên luồng phụ).
- Thú hoang, tài nguyên đang cạn, hạt/animation, cooldown skill, status không lưu: thú sinh lại mới theo bố cục.
- Lượt dev (`--quickstart`, `--vfx-lab`, `--shot`, `--bench-*`) **không bao giờ ghi save thật**; Save Game bị khoá
  với tooltip "Saving is off in this test run.". Muốn test save trong lượt dev: `--save-dir <thư mục>`.

## 4. An toàn dữ liệu

- Ghi nguyên tử: viết `slot1.json.tmp` → đọc lại so từng byte → file chính hiện tại (nếu còn hợp lệ) chép sang
  `.bak` → `MoveFileExW(REPLACE_EXISTING | WRITE_THROUGH)` thay file chính. Mất điện giữa chừng không bao giờ để
  lại file chính dở dang.
- Kiểm tra khi load: JSON hợp lệ, `format`, `version` (≤ 1; lớn hơn = Incompatible), checksum. Checksum sai (file
  hỏng hoặc bị sửa tay) → dời sang `slot1.corrupt.json`, nạp `.bak` + thông báo trong game. Không có backup hợp lệ
  → thông báo ở Main Menu, Continue khoá.
- Kiểm tra nội dung trước khi áp dụng (`GameSession::RestoreSave`): đọc hết vào biến tạm, chỉ áp dụng khi toàn bộ
  hợp lệ → save lỗi không bao giờ nạp nửa vời. Từ chối: item lạ, stack vượt giới hạn, hai stack chung một ô, id
  công trình lặp, vượt giới hạn số công trình, công trình ngoài bản đồ / đã vỡ, rương có ô ngoài 16, công trình
  không phải rương mà có đồ, pet lạ, level ngoài khoảng, seed khác thế giới. Rank pet được áp lại qua luật nâng
  cấp thường (save không thể chứa rank vượt level). Nếu nội dung file chính hỏng mà vỏ hợp lệ → thử `.bak`.
- Không nhân đôi: load thay **toàn bộ** lượt chơi (StartNewRun sạch rồi mới áp dụng) — load lại nhiều lần không
  làm tăng công trình, item, Gold. Đồ chỉ có ở một nơi: túi, rương, hoặc túi đồ trên đất.
- Seed khác thế giới hiện tại → game dựng lại thế giới theo seed của save rồi mới khôi phục.

## 5. Mã nguồn

- `include/core/SaveManager.h`, `src/core/SaveManager.cpp` — file, version, checksum, ghi nguyên tử, backup,
  dời file lỗi. Không biết gì về gameplay.
- `src/core/SessionSave.cpp` — `GameSession::CaptureSave / RestoreSave / SavedWorldSeed`.
- `Player::RestoreProgress`, `Pet::RestoreProgress` — khôi phục chính xác level/EXP/HP (và rank, KO).
- `src/core/Game.cpp` — `SavingAllowed`, `SaveGameNow`, `ContinueGame`, `ApplyLoadedSave`, `EnterLoadedRun`,
  auto-save, lưu khi chết và khi đóng cửa sổ.
- UI: `ui/PauseMenu` (5 nút), `ui/MainMenu` (hộp xác nhận New Game, dòng thông báo), `ui/DeathScreen` (mở nút lưu).
- Cờ dev: `--save-dir DIR`, `--continue`, `--save-at-frame N`, `--autosave-seconds S`, `--open-pause`,
  `--confirm-new-game`.

## 6. Hạn chế còn tồn tại

- Một slot, không có màn chọn slot / tên save / thời gian chơi.
- Không lưu: trạng thái từng con thú, node tài nguyên đang cạn/hồi, tên đang bay, cooldown skill pet, status,
  thời gian bảo vệ sau hồi sinh. Mỗi lần load thú hoang sinh lại đầy đủ (có thể "farm" tổ bằng cách load lại).
- Ghi save chạy trên main thread (file ~2–3 KB). Chưa đo riêng thời gian ghi và thời gian Continue; load khi có
  công trình hoặc bố cục ≠ 0 dựng lại sinh thái của bố cục đó (một lần BuildEcology đồng bộ, có thể khựng ngắn).
- Chưa có migration thật (v1 là bản đầu); 4D–4H mở rộng save theo §14.2 sẽ thêm khoá mới + tăng version.
