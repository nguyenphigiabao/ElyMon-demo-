# D7_QA_REPORT.md — Final QA & Optimization (Phase 3.5H-D7)

Ngày: 2026-11-29. Nhánh `phase-3.5h-d-complete-skill-vfx-sfx`, HEAD `a633f3c` + thay đổi D6 chưa commit + D7.
Số đo hiệu năng chi tiết: [PERFORMANCE_BENCHMARK.md](PERFORMANCE_BENCHMARK.md).

**Tóm tắt:** không tìm thấy crash, rò rỉ bộ nhớ hay lỗi gameplay. Đã sửa 5 lỗi thật (game đứng và âm lặp
vẫn kêu khi thu nhỏ cửa sổ, 2 lỗi mixer, 1 dev-tool ghi đè Settings, 1 chữ sai trong Graphics Preview) và
tối ưu thời gian tải âm thanh. Không đổi
damage, cooldown, phạm vi, hitbox, tiến trình, art direction hay recipe âm nào. Game chạy 140–144 FPS
(cap 144) ở mọi kịch bản; chi phí thật mỗi frame khoảng 1,0–1,2 ms (815–1109 FPS khi bỏ cap).

## 0. Điểm xuất phát

- D6 chưa commit (27 file). Trước khi sửa, toàn bộ diff D6 được lưu thành
  `Claude outputs/d7/d6_checkpoint.patch` (54 920 byte) để có thể đối chiếu/khôi phục. Không reset, không stash.
- `saves/settings.json` của chủ dự án được sao lưu `Claude outputs/d7/settings_before_d7.json` trước khi chạy đo.
- Build Release + Debug và CTest lúc nhận việc: **629 checks, 0 failures** mỗi bản.
- Tài liệu `MASTER_PROMPT.md` / `ROADMAP.md` không tồn tại; master prompt và roadmap nằm trong `GAME_DESIGN.md`.

## 1. Lỗi phát hiện và cách sửa

| # | Mức độ | Lỗi | Nguyên nhân | Sửa | Kiểm chứng |
|---|---|---|---|---|---|
| 1 | Trung bình | Kéo thanh **SFX Volume** không tác động lên âm one-shot đang phát hoặc đang tạm dừng dưới menu (chỉ âm kế tiếp mới đổi). Khi mở Settings giữa trận, toàn bộ âm đang tạm dừng sẽ phát tiếp ở mức cũ | `Active` không lưu gain gốc; `SetVolumes` chỉ đổi biến `sfx_` | `Active::baseGain`; khi SFX đổi, mọi voice đang theo dõi được đặt lại `baseGain × SFX` ngay. Loop vốn đã đổi theo `Gain()` mỗi frame | Đọc code; không nghe được (giới hạn môi trường) — cần kiểm tra tay §6 |
| 2 | Thấp | Khi thế giới đang tạm dừng, một âm mới có thể "giành" voice của âm đang tạm dừng (raylib báo voice đó là "không phát") và phát lại từ đầu. Xảy ra khi bấm cast trong VFX Lab lúc pause (P) | `PickVoice` chỉ xét `IsSoundPlaying` | Voice của one-shot đang tạm dừng được giữ cho đến khi resume | Đọc code |
| 3 | Trung bình (công cụ) | Các lượt chạy tự động `--shot` / `--bench-*` **vẫn ghi `saves/settings.json` khi thoát**. Trong D7 một lượt chụp Settings đã ghi `masterVolume` = 0 (một cú click lạc vào cửa sổ tự bật lên) | `SaveSettingsNow` chạy cho mọi kiểu khởi động | Lượt chụp/benchmark không lưu Settings. File của chủ dự án đã được khôi phục từ bản sao lưu (đối chiếu `diff`: giống hệt) | `diff` sau mọi lượt chụp/đo tiếp theo: không đổi |
| 4 | Trung bình | **Thu nhỏ cửa sổ (minimize) làm game đứng hẳn** suốt thời gian thu nhỏ (đo: thu nhỏ 15 s → đứng 15,0 s; phiên dài lần 1 đứng 44 s, 203 s, 161 s khi cửa sổ bị thu nhỏ trong lúc chủ dự án dùng máy). Trong lúc đó luồng audio vẫn phát tiếp âm lặp (vũng độc, đất cháy, nền băng) và một âm one-shot dở dang, dù thế giới đứng yên | Windows chặn bước swap/poll của GLFW khi cửa sổ thu nhỏ; vòng lặp game không biết trạng thái này. `GetFrameTime()` của raylib không tính phần chặn này nên số đo cũ không thấy | `Game::Run`: khi `IsWindowMinimized()` thì không vẽ, `SetWorldPaused(true)`, chỉ `PollInputEvents()` + chờ 50 ms; khôi phục thì chạy tiếp như đóng menu. Gameplay vẫn dừng như trước (không mô phỏng lúc thu nhỏ), chỉ âm khớp lại. Ẩn cửa sổ (SW_HIDE) và cửa sổ bị che không gây đứng nên không đổi | Script `Claude outputs/d7/minimize_test.ps1`: log `WINDOW: minimized, world paused` ngay khi thu nhỏ, `restored after 15.1 s`, frame đầu sau khi khôi phục 53 ms; không crash. Âm tạm dừng chưa nghe trực tiếp (§6) |
| 5 | Rất thấp | Graphics Preview trang Skill Icons ghi "R locked" trong khi ô R hiện Ultimate rank 1 | Chú thích từ trước D3 | Đổi thành "R rank 1" | Ảnh `gallery_icons_*` |
| 6 | Ghi chú code | Chú thích `SkillSystem::HasOwnEffects` chỉ kể 3 pet | Chưa cập nhật sau D5 | Sửa chú thích (6 nguyên tố; nguyên tố khác dùng hiệu ứng Phase 3) | — |

**Không phải lỗi (đã điều tra):**
- `fire/burn_tick` ×5 và `lightning/thunder_strike` ×6 trong cùng một frame khi trúng nhiều mục tiêu: cả hai có khoảng cách tối thiểu (0,3 s / 0,07 s), bộ trộn chỉ phát một bản. Test mới chỉ chặn trùng ở cue **không** có khoảng cách bảo vệ.
- Ba frame dài (285 ms, 736 ms, 2 678 ms) trong khoảng 70 lượt đo ngắn: không tái hiện trong 14 lượt lặp lại cùng kịch bản (0 frame > 33 ms). Log mới cho thấy kiểu chặn này nằm ở bước swap/poll cửa sổ (update gameplay = 0 ms), cùng cơ chế với lỗi #4; lần 285 ms trùng lúc đang build Debug. Không do code gameplay/VFX.
- A/B bản cũ (`ELYMON_baseline.exe`) và bản mới cùng kịch bản stress: FPS, 1% low, p99 như nhau.

**Vẫn mở từ trước (không tự quyết, cần chủ dự án):**
- Cobra R áp Poison một lần (1 stack, tối đa 3); bảng D1 ghi "Poison 3 stack". Chưa rõ là mô tả cũ hay ý định.
- Hướng quạt Cobra R được tính lại từ vị trí hiện tại của pet tới điểm đã khóa lúc tụ (điểm khóa, hướng có thể xoay nhẹ nếu bị đẩy). Telegraph và hitbox dùng cùng công thức nên vẫn khớp nhau.
- HUD vẫn ghi nhãn "Mythical" cho pet Lv 40 (nhãn giai đoạn theo level, chưa có tiến hóa thật — Phase 5).
- Chữ "Training Ground" của thế giới bị bảng tài nguyên che khi đứng gần spawn (có từ trước).

## 2. Tối ưu

Baseline cho thấy **không có nút cổ chai khi chạy**: update gameplay ≤ 0,017 ms/frame, GPU 30–40%, stress nặng nhất chỉ tốn thêm ~0,2 ms so với idle, VFX Quality Low→Ultra gần như không đổi chi phí. Vì vậy **không đụng tới renderer, particle hay chất lượng hình** (đúng yêu cầu "không tối ưu mù quáng").

Điểm đo được rõ duy nhất là **thời gian tải**: tổng hợp 73 âm (219 bản) chạy tuần tự, trung bình 643 ms trên 60 lần khởi động.
- Sửa: render sample trên tối đa 8 luồng (`AudioSystem::MakeSynthJobs/RenderRecipes`), tạo `Sound` raylib trên luồng chính theo đúng thứ tự cũ, cùng seed.
- Test chứng minh bank 8 luồng **giống từng sample** bản 1 luồng. Exe vốn đã dùng `libwinpthread-1.dll`, không thêm phụ thuộc.
- Kết quả trước/sau: [PERFORMANCE_BENCHMARK.md §5](PERFORMANCE_BENCHMARK.md#5-thời-gian-tải).

## 3. Kiểm thử tự động

| Bản | Kết quả |
|---|---|
| Release (`-O2`) | build 0 warning; CTest **719 checks, 0 failures** |
| Debug | build 0 warning; CTest **719 checks, 0 failures** |
| Debug + UBSan (trap) + `_GLIBCXX_ASSERTIONS`, thư mục riêng `build/qa` | test **718 checks, 0 failures** (trước khi thêm check bank đa luồng), không trap |
| Game bản UBSan | 6 pet × 20 s (B/Q/E/F/R + Petrify + Freeze, Ultra), 6 trang Gallery, Starter Select, Settings, Main Menu, đi bộ 15 s: mã thoát 0, không trap |

ASan không có cho MinGW trên Windows nên không chạy được; dùng UBSan trap + kiểm tra biên container của libstdc++ thay thế. Không đổi compiler hay dependency.

**Test mới D7 (`TestD7Regression`, +90 checks):**
- Cả 6 pet: R khóa ở Lv 9; rank 1 / 2 / 3 đúng ở Lv 10 / 25 / 40 bằng Skill Point kiếm được, ở dạng Base; dừng ở rank 3; 18 điểm vừa đủ Q5 + E5 + F5 + R3 ở Lv 50.
- Cả 6 pet: cùng chuỗi Q/E/F/R gây **cùng damage và cùng số cue âm** ở Low và Ultra; đổi VFX Quality **mỗi frame** trong lúc kỹ năng đang chạy cũng không đổi damage.
- Vòng đời VFX: particle chết đúng tuổi, pool cố định, decal/shockwave có trần và hết hạn, `Clear` dọn sạch, emitter liên tục cho cùng lượng hạt ở 30 và 240 FPS.
- Settings: lưu/khôi phục đủ trường; giá trị ngoài khoảng bị kẹp, sai kiểu bị bỏ qua; file hỏng giữ mặc định.
- Âm: mọi tên cue thực sự phát ra (6 pet × Basic/Q/E/F/R + Petrify + Freeze) đều có trong bank; không cue chưa có khoảng cách bảo vệ nào bị phát trùng trong một frame; bank đa luồng = bank một luồng.

Test cũ đã phủ: tụ lực 0,35 s, hủy do hard CC (CD 2 s) / KO (CD 0), hồi sinh sạch, lượt mới không còn zone/projectile/particle, Petrify cue, limiter, từng Q/E/F, các R và status.

## 4. Kiểm tra trong game

- **Baseline A–F** 60 lượt (capped + uncapped), quality sweep, A/B exe cũ/mới, 5 lượt đo pool particle: [PERFORMANCE_BENCHMARK.md](PERFORMANCE_BENCHMARK.md) §4–§7.
- **Phiên dài:** lần 1 lộ lỗi thu nhỏ cửa sổ (#4). Lần 2 (bản cuối) chạy 750 s, khoảng 59 lần đổi pet (mỗi lần một lượt mới), cast B/Q/E/F/R liên tục ở Ultra: RAM đi ngang (working set ~152 → ~155 MB, private 315,2 → 315,6 MB), particle và voice về gần 0 sau mỗi lần đổi pet, một lần thu nhỏ 10 s được tạm dừng đúng. Chủ dự án dừng ở 750 / 900 s để commit.
- **Khởi động / đóng game nhiều lần:** khoảng 110 lần trong D7 (đo, chụp, UBSan), mã thoát 0, `saves/settings.json` giữ nguyên sau khi sửa lỗi #3.
- **Chuyển cảnh:** về Main Menu, New Game, đổi pet trong Lab (`--lab-cycle`) đều gọi `SilenceWorld`/`StartNewRun`; test D6 xác nhận lượt mới không còn zone/projectile/particle; phiên dài không tích tụ.
- **Cả 6 pet:** dữ liệu R khớp các số đã duyệt (D4, D5 §5/§8–§10); mọi Basic/Q/E/F/R chạy trong Lab Release và UBSan; HUD tụ lực, tooltip, Starter Select đúng (ảnh §5).

## 5. Ảnh kiểm tra UI (`Claude outputs/d7/ui/`)

| Ảnh | Kết quả |
|---|---|
| `hud_demo_min.png`, `hud_min_crop.png` (1024×576) | Thanh kỹ năng, nút +, cooldown, chip Lv đủ; ô R sát mép nhưng không bị cắt |
| `tooltip_R_snowy_owl_min.png`, `tooltip_R_otter_min.png` | Tooltip R dài nhất nằm gọn trong màn; số khớp `skills.json` |
| `settings_min.png` / `_def` | Đủ dòng, không tràn chữ |
| `starter_min.png` / `_def` | 6 dòng kỹ năng đủ, mô tả R 2 dòng không tràn |
| `lab_owl_*`, `lab_cheetah_*` | Telegraph R, HUD casting, VFX đúng chỗ |
| `gallery_icons_*` | 36 icon + ô HUD; chú thích đã sửa |

Ảnh tĩnh không thay thế việc xem chuyển động liên tục.

## 6. Cần chủ dự án kiểm tra tay

Môi trường này **không nghe được âm** và chỉ xem được ảnh tĩnh. Checklist (mỗi mục ~1 phút):

1. **SFX Volume khi đang có âm:** VFX Lab Cobra, bấm E (vũng độc kêu liên tục) rồi R; ESC → Settings, kéo SFX Volume về 0 rồi lên lại: âm đang tạm dừng phải theo mức mới khi đóng menu.
2. **Pause/menu:** trong lúc vũng độc/đất cháy đang kêu, mở ESC, Crafting (C), Settings: âm phải dừng, đóng lại thì tiếp tục; về Main Menu thì im hẳn.
3. **Âm lượng tương đối** Basic < Q/E/F < R; status nhỏ; không chói khi R nhiều pet cùng lúc (Lab `--lab-cast BQEFR 150 --lab-period 0.6`).
4. **Thu nhỏ cửa sổ** khi đang có vũng độc/đất cháy: âm phải im ngay, khôi phục thì kêu tiếp, game chạy tiếp mượt. **Alt-tab** (không thu nhỏ): game vẫn chạy và vẫn có tiếng như trước — chưa đổi vì "dừng khi mất focus" là thay đổi hành vi, chờ chủ dự án quyết định.
5. **Đổi kích thước cửa sổ / F11** trong lúc có VFX và khi đang ở Settings: HUD và khung hình căn lại đúng.
6. **Cảm giác animation** tụ lực/phát R của cả 6 pet ở tốc độ thật (ảnh tĩnh không kiểm được).
7. **Đổi VFX Quality** giữa lúc dùng skill: không giật, hình chính vẫn còn ở Low.

## 7. Kết quả cuối

| Tiêu chí | Trạng thái |
|---|---|
| Debug build / Release build | ✅ 0 warning (`-Wall -Wextra -Wpedantic`) |
| CTest | ✅ 719 checks, 0 failures mỗi bản; ✅ 718 checks dưới UBSan + assertions |
| 6 pet, Basic + kỹ năng hoạt động đúng | ✅ test tự động + chạy Lab; cảm giác chơi: chủ dự án kiểm tra |
| R ở dạng Base, Lv 10/25/40, không cần Mythical | ✅ test cho cả 6 pet |
| VFX/SFX đồng bộ | ✅ phần đo được (thứ tự sự kiện, cue, tên âm); ⚠️ nghe/nhìn chuyển động: chủ dự án |
| Không lỗi nghiêm trọng đã biết | ✅ (lỗi đứng khi thu nhỏ đã sửa) |
| Không rò rỉ bộ nhớ/tài nguyên nghiêm trọng | ✅ trong 12,5 phút + 60 lượt ngắn; UBSan sạch; ASan không có trên MinGW |
| Settings đúng | ✅ test lưu/khôi phục/kẹp; SFX Volume với âm đang phát đã sửa |
| FPS đo và đánh giá | ✅ 140–144 FPS capped, 815–1109 FPS uncapped |
| Chất lượng hình/âm được bảo toàn | ✅ không đổi renderer, sprite, preset, recipe |
| Tài liệu cập nhật | ✅ |
| Đo lại toàn bộ A–F sau sửa | ⚠️ không chạy (chủ dự án dừng để commit); có A/B xen kẽ §7 của benchmark |

**Files thay đổi trong D7** (ngoài D6): `src/core/Game.cpp`, `include/core/Game.h`, `src/main.cpp`,
`src/core/ProcessStats.cpp` + `include/core/ProcessStats.h` (mới), `src/core/AssetManager.cpp` + `.h`,
`src/systems/AudioSystem.cpp` + `.h`, `src/systems/EffectsSystem.cpp` + `.h`, `src/core/GameSession.cpp` + `.h`,
`src/systems/SkillSystem.cpp` (chú thích), `src/render/GalleryScene.cpp` (chú thích), `tests/test_main.cpp`,
`tools/bench_d7.sh`, `tools/bench_table.py`, `tools/ui_shots_d7.sh` (mới), tài liệu.

**Mức sẵn sàng kết thúc Phase 3.5H-D:** về kỹ thuật đã sẵn sàng; còn chủ dự án nghe/xem chuyển động theo §6 và chốt các điểm mở ở §1.
Không mở Phase 4 hay Mythical.
