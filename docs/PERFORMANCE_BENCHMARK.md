# PERFORMANCE_BENCHMARK.md — ELYMON (Phase 3.5H-D7)

Số đo thật trên máy phát triển. Mọi con số dưới đây lấy từ file kết quả trong
`Claude outputs/d7/` (git-ignored), không ước lượng.

## 1. Máy và điều kiện đo

| Mục | Giá trị |
|---|---|
| CPU | Intel Core i7-14650HX, 24 luồng |
| GPU dùng để render | NVIDIA GeForce RTX 5050 Laptop GPU, driver 595.79, OpenGL 3.3 (log raylib) |
| GPU phụ | Intel UHD Graphics (không dùng) |
| RAM | 16 GB |
| Nguồn | Cắm sạc (Win32_Battery BatteryStatus = 2, pin 100%) |
| Màn hình | 1920×1080, 180 Hz |
| Cửa sổ game | 1651×928 (game tự thu nhỏ để vừa màn hình) |
| Build | Release (`-O2`), `ELYMON_DEV_TOOLS=OFF` |
| VFX Quality | Ultra (giá trị đã lưu trong `saves/settings.json`; Lab ép `--lab-quality 3`) |

**Hai chế độ đo:**
- **capped** = cấu hình thật của game: VSync bật + `targetFps 144` (`data/balance.json`). Cho biết người chơi thấy gì.
- **uncapped** (`--bench-uncapped`) = tắt VSync và giới hạn FPS **chỉ trong lượt đo**, để thấy chi phí thật của mỗi frame (khi có giới hạn, FPS luôn dừng ở ~142 nên không so được trước/sau).

Mỗi lượt: khởi động game, bỏ 120 frame khởi động, đo **15 giây**, rồi tự thoát.

## 2. Công cụ đo (chỉ dùng khi phát triển)

Các cờ mới không đổi gameplay, hình ảnh hay âm thanh. Không bật thì game chạy y như cũ.

| Cờ | Tác dụng |
|---|---|
| `--bench-seconds S` / `--bench-frames N` | Đo S giây (hoặc N frame) rồi thoát; tự bật profile |
| `--bench-uncapped` | Tắt VSync và giới hạn FPS trong lượt đo |
| `--bench-walk` | Player tự đi vòng trong rừng (Scenario B), pet đi theo |
| `--lab-period S` | Lặp `--lab-cast` mỗi S giây (cùng tải khi capped hay uncapped) |
| `--lab-cycle N` | VFX Lab đổi sang pet kế tiếp mỗi N frame (chạy dài) |
| `--bench-out file`, `--bench-label tên` | Ghi một dòng kết quả vào file + timeline bộ nhớ `<file>.<tên>.mem.csv` |
| `--window W H` | Mở cửa sổ kích thước W×H (kiểm tra UI) |

Mỗi dòng kết quả có: FPS trung bình, **1% low** (FPS trung bình của 1% frame chậm nhất), frame time p50/p95/p99/max,
số frame > 16,7 ms và > 33 ms, thời gian update (input + gameplay + audio, chưa tính vẽ), CPU tiến trình
(% của một nhân và % toàn máy), RAM (working set và private bytes: đầu, cuối, đỉnh), đỉnh particle/voice/
projectile/zone/decal, số particle còn sống bị ghi đè (pool thiếu chỗ), thời gian khởi động, dung lượng texture.

Log khởi động ghi thời gian từng giai đoạn (`STARTUP:` trong log raylib).

Script chạy toàn bộ: `bash tools/bench_d7.sh "<thư mục>" 15` (Release). GPU load và VRAM lấy từ
`nvidia-smi` (lấy mẫu mỗi 500 ms trong lượt đo; VRAM là tổng của GPU, nên ghi kèm mức trước khi mở game).

## 3. Kịch bản

| Kịch bản | Lệnh |
|---|---|
| A Idle | `--quickstart red_fox`, đứng yên |
| B Normal | `--quickstart red_fox --bench-walk` |
| C Skills | `--vfx-lab <pet> --lab-cast BQEF 150 --lab-period 1.0` (6 pet) |
| D Ultimate | `--vfx-lab <pet> --lab-cast R 150 --lab-period 2.5` (6 pet) |
| E Multiple | `--vfx-lab <pet> --lab-cast BQEFR 150 --lab-period 0.6` (6 pet) |
| F Stress | `--vfx-lab <pet> --lab-cast BQEFR 150 --lab-period 0.1` (10 lần/giây, Lab không có cooldown) |
| Q Quality | Kịch bản E của Cobra ở Low / Medium / High / Ultra |
| G Long session | `--vfx-lab red_fox --lab-cycle 1800 --lab-cast BQEFR 150 --lab-period 0.75`, 15 phút, capped |

Lab dùng pet Lv 40, mọi rank học được, không cooldown. Đây là tải nặng hơn chơi thật.

## 4. Baseline (bản trước khi sửa D7, cùng công cụ đo)

60 lượt × 15 s, 2026-11-29. Exe lưu ở `Claude outputs/d7/ELYMON_baseline.exe`, dữ liệu `Claude outputs/d7/baseline/`.
"update ms" = input + gameplay + audio mỗi frame (chưa tính vẽ). RAM WS = working set. VRAM là tổng của GPU
(trước khi mở game khoảng 1 100–1 300 MB, nên phần của game khoảng 150–400 MB; nvidia-smi không cho số theo
tiến trình với ứng dụng đồ họa).

### capped

| Kịch bản | FPS TB | 1% low | p99 ms | max ms | update ms | CPU % 1 nhân | RAM WS đầu→cuối MB | Particle đỉnh | Voice đỉnh | GPU % | VRAM đỉnh MB |
|---|---|---|---|---|---|---|---|---|---|---|---|
| A_idle | 141.5 | 123.1 | 8.02 | 8.28 | 0.024 | 38.1 | 155.2→151.7 | 0 | 0 | 7.1 | 1298 |
| B_walk | 142.5 | 125.5 | 7.80 | 8.26 | 0.025 | 41.3 | 155.8→152.4 | 18 | 0 | 7.9 | 1297 |
| C_skills_red_fox | 142.5 | 127.6 | 7.68 | 8.32 | 0.026 | 39.0 | 155.1→151.7 | 301 | 8 | 6.1 | 1296 |
| C_skills_snowy_owl | 141.7 | 125.2 | 7.84 | 8.91 | 0.038 | 41.6 | 155.7→152.3 | 275 | 15 | 5.6 | 1303 |
| C_skills_otter | 143.2 | 128.2 | 7.52 | 8.96 | 0.020 | 28.2 | 154.5→151.1 | 516 | 5 | 5.8 | 1301 |
| C_skills_pangolin | 143.5 | 133.3 | 7.41 | 7.61 | 0.014 | 24.3 | 154.6→151.2 | 365 | 7 | 4.8 | 1293 |
| C_skills_cheetah | 143.6 | 133.4 | 7.36 | 7.75 | 0.013 | 23.4 | 154.9→151.4 | 111 | 3 | 5.0 | 1293 |
| C_skills_cobra | 143.2 | 131.0 | 7.49 | 7.91 | 0.019 | 26.7 | 154.8→151.3 | 231 | 11 | 5.6 | 1292 |
| D_ult_red_fox | 143.1 | 128.4 | 7.57 | 8.20 | 0.018 | 25.0 | 155.6→154.3 | 366 | 8 | 7.0 | 1296 |
| D_ult_snowy_owl | 143.4 | 129.0 | 7.49 | 9.75 | 0.019 | 26.7 | 154.9→153.6 | 151 | 6 | 7.6 | 1506 |
| D_ult_otter | 143.6 | 133.5 | 7.37 | 7.74 | 0.014 | 25.6 | 155.7→151.7 | 294 | 5 | 4.8 | 1488 |
| D_ult_pangolin | 142.8 | 128.0 | 7.63 | 8.25 | 0.025 | 37.7 | 155.8→152.3 | 239 | 2 | 4.9 | 1471 |
| D_ult_cheetah | 142.2 | 124.9 | 7.81 | 8.71 | 0.026 | 38.3 | 155.1→151.7 | 329 | 4 | 5.8 | 1459 |
| D_ult_cobra | 142.4 | 122.8 | 7.75 | 12.30 | 0.026 | 38.8 | 154.8→151.3 | 225 | 5 | 5.1 | 1455 |
| E_multi_red_fox | 141.7 | 123.8 | 7.88 | 8.89 | 0.032 | 43.6 | 154.9→151.5 | 453 | 9 | 5.7 | 1432 |
| E_multi_snowy_owl | 134.6 | 22.6 | 8.09 | 285.07 | 0.050 | 39.6 | 154.9→149.5 | 466 | 16 | 6.2 | 1439 |
| E_multi_otter | 140.9 | 118.5 | 8.00 | 11.56 | 0.042 | 40.5 | 155.1→151.7 | 1245 | 13 | 5.8 | 1444 |
| E_multi_pangolin | 141.9 | 124.5 | 7.86 | 8.41 | 0.031 | 38.7 | 154.3→148.1 | 533 | 10 | 5.5 | 1443 |
| E_multi_cheetah | 142.3 | 124.0 | 7.74 | 9.85 | 0.029 | 39.9 | 155.5→152.0 | 108 | 3 | 5.0 | 1442 |
| E_multi_cobra | 141.0 | 123.5 | 7.91 | 8.30 | 0.045 | 44.3 | 155.0→152.6 | 539 | 16 | 6.7 | 1441 |
| F_stress_red_fox | 141.8 | 124.4 | 7.88 | 8.71 | 0.032 | 40.9 | 154.7→151.3 | 999 | 12 | 5.9 | 1447 |
| F_stress_snowy_owl | 141.7 | 123.7 | 7.89 | 8.44 | 0.041 | 46.9 | 155.0→149.3 | 561 | 16 | 7.0 | 1443 |
| F_stress_otter | 140.2 | 121.5 | 8.06 | 10.03 | 0.049 | 44.2 | 154.7→151.2 | 1844 | 16 | 5.7 | 1446 |
| F_stress_pangolin | 141.7 | 123.9 | 7.90 | 8.35 | 0.033 | 40.8 | 154.7→151.3 | 697 | 13 | 5.3 | 1444 |
| F_stress_cheetah | 142.6 | 126.0 | 7.71 | 8.41 | 0.029 | 38.4 | 155.3→151.9 | 290 | 7 | 5.6 | 1441 |
| F_stress_cobra | 140.8 | 123.3 | 8.03 | 8.32 | 0.043 | 39.2 | 154.6→152.2 | 796 | 16 | 6.8 | 1438 |
| Q_quality0_cobra | 141.6 | 123.5 | 7.92 | 8.84 | 0.039 | 40.2 | 154.8→152.4 | 142 | 16 | 6.1 | 1440 |
| Q_quality1_cobra | 141.2 | 122.0 | 7.91 | 12.09 | 0.041 | 44.3 | 154.8→152.4 | 396 | 16 | 6.3 | 1437 |
| Q_quality2_cobra | 141.5 | 124.7 | 7.85 | 8.25 | 0.041 | 42.6 | 154.7→151.7 | 471 | 16 | 6.8 | 1445 |
| Q_quality3_cobra | 140.3 | 123.4 | 8.01 | 8.25 | 0.042 | 43.2 | 155.3→152.9 | 559 | 16 | 6.4 | 1441 |

### uncapped

| Kịch bản | FPS TB | 1% low | p99 ms | max ms | update ms | CPU % 1 nhân | RAM WS đầu→cuối MB | Particle đỉnh | Voice đỉnh | GPU % | VRAM đỉnh MB |
|---|---|---|---|---|---|---|---|---|---|---|---|
| A_idle | 1070.1 | 640.8 | 1.36 | 8.46 | 0.008 | 97.5 | 153.5→153.3 | 0 | 0 | 30.9 | 1440 |
| B_walk | 1109.0 | 705.2 | 1.29 | 1.94 | 0.006 | 109.9 | 155.4→151.9 | 18 | 0 | 30.7 | 1439 |
| C_skills_red_fox | 916.3 | 509.2 | 1.59 | 6.63 | 0.010 | 98.8 | 155.4→151.4 | 326 | 8 | 30.0 | 1663 |
| C_skills_snowy_owl | 957.2 | 529.4 | 1.53 | 10.09 | 0.013 | 119.3 | 155.6→154.3 | 257 | 15 | 34.2 | 1665 |
| C_skills_otter | 940.6 | 577.4 | 1.51 | 5.48 | 0.010 | 111.7 | 153.6→151.5 | 515 | 5 | 31.3 | 1649 |
| C_skills_pangolin | 931.9 | 585.8 | 1.49 | 6.91 | 0.009 | 111.9 | 152.9→151.5 | 365 | 7 | 32.1 | 1657 |
| C_skills_cheetah | 980.1 | 602.6 | 1.46 | 5.48 | 0.007 | 111.0 | 152.6→151.2 | 111 | 3 | 30.9 | 1625 |
| C_skills_cobra | 905.2 | 556.5 | 1.53 | 8.26 | 0.013 | 104.5 | 152.9→154.2 | 252 | 11 | 33.2 | 1554 |
| D_ult_red_fox | 957.4 | 591.3 | 1.46 | 8.22 | 0.011 | 118.1 | 154.9→151.5 | 402 | 8 | 36.1 | 1655 |
| D_ult_snowy_owl | 970.1 | 561.5 | 1.47 | 4.90 | 0.009 | 115.1 | 154.7→151.3 | 152 | 5 | 33.8 | 1620 |
| D_ult_otter | 996.1 | 597.3 | 1.44 | 6.50 | 0.009 | 99.5 | 154.7→150.7 | 301 | 5 | 28.9 | 1516 |
| D_ult_pangolin | 995.5 | 601.3 | 1.44 | 5.37 | 0.008 | 106.9 | 154.8→151.4 | 238 | 2 | 31.7 | 1551 |
| D_ult_cheetah | 947.9 | 566.2 | 1.48 | 6.25 | 0.008 | 115.2 | 154.9→151.4 | 290 | 4 | 32.8 | 1629 |
| D_ult_cobra | 977.0 | 575.9 | 1.46 | 7.52 | 0.008 | 112.8 | 155.0→151.5 | 228 | 5 | 31.7 | 1639 |
| E_multi_red_fox | 915.1 | 584.7 | 1.52 | 6.84 | 0.010 | 99.2 | 155.9→152.5 | 418 | 9 | 31.8 | 1637 |
| E_multi_snowy_owl | 881.9 | 546.7 | 1.55 | 5.47 | 0.013 | 124.9 | 155.7→152.2 | 461 | 16 | 37.9 | 1629 |
| E_multi_otter | 913.8 | 562.0 | 1.54 | 6.45 | 0.013 | 118.1 | 155.7→152.3 | 1270 | 13 | 31.6 | 1627 |
| E_multi_pangolin | 938.9 | 574.5 | 1.51 | 6.15 | 0.010 | 114.8 | 153.3→151.3 | 542 | 10 | 32.7 | 1639 |
| E_multi_cheetah | 984.6 | 525.5 | 1.48 | 10.39 | 0.008 | 112.7 | 155.3→151.8 | 110 | 3 | 32.7 | 1532 |
| E_multi_cobra | 908.9 | 555.2 | 1.55 | 5.04 | 0.014 | 127.0 | 154.8→152.4 | 540 | 16 | 39.3 | 1648 |
| F_stress_red_fox | 935.5 | 529.3 | 1.52 | 4.63 | 0.010 | 117.5 | 155.0→152.6 | 1007 | 13 | 37.9 | 1646 |
| F_stress_snowy_owl | 815.0 | 511.2 | 1.69 | 5.56 | 0.015 | 125.9 | 154.1→149.9 | 565 | 16 | 38.1 | 1538 |
| F_stress_otter | 874.2 | 560.8 | 1.52 | 5.84 | 0.017 | 125.7 | 155.3→153.5 | 1838 | 15 | 32.1 | 1547 |
| F_stress_pangolin | 937.7 | 578.1 | 1.50 | 4.64 | 0.010 | 115.0 | 155.0→151.0 | 701 | 13 | 34.0 | 1640 |
| F_stress_cheetah | 957.6 | 578.9 | 1.50 | 5.16 | 0.008 | 107.8 | 154.7→150.7 | 303 | 6 | 31.5 | 1646 |
| F_stress_cobra | 877.7 | 568.0 | 1.56 | 5.01 | 0.016 | 134.5 | 154.9→152.5 | 774 | 16 | 40.8 | 1624 |
| Q_quality0_cobra | 920.7 | 576.3 | 1.52 | 4.02 | 0.012 | 126.5 | 154.8→152.4 | 138 | 16 | 37.9 | 1626 |
| Q_quality1_cobra | 921.7 | 558.7 | 1.53 | 6.53 | 0.013 | 124.7 | 155.9→152.9 | 396 | 16 | 39.4 | 1628 |
| Q_quality2_cobra | 914.9 | 571.2 | 1.54 | 3.98 | 0.014 | 126.5 | 155.0→152.6 | 477 | 16 | 38.4 | 1649 |
| Q_quality3_cobra | 855.6 | 527.0 | 1.66 | 7.46 | 0.015 | 111.2 | 154.9→152.5 | 538 | 16 | 35.0 | 1651 |

**Đọc kết quả:**
- **Capped (cấu hình thật):** mọi kịch bản 140–144 FPS, 1% low 118–133 FPS (dao động của bộ chờ FPS 144, không phải giật), trừ lượt E Snowy Owl có một frame 285 ms (không tái hiện, xem dưới). Mục tiêu ≥ 60 FPS đạt với dư rất lớn.
- **Uncapped:** 815–1109 FPS, tức **0,9–1,2 ms/frame**. Stress nặng nhất (F, 10 lượt cast/giây, đỉnh 1 838 particle) chỉ tốn thêm khoảng 0,2 ms so với idle. GPU 30–40%.
- Update gameplay ≤ 0,017 ms/frame: chi phí nằm ở phần vẽ + driver, nhưng tổng vẫn chỉ ~7% ngân sách 16,7 ms của 60 FPS.
- **VFX Quality** (Q, Cobra): Low/Medium/High/Ultra = 921 / 922 / 915 / 856 FPS uncapped; particle đỉnh 138 / 396 / 477 / 538. Low vẫn đủ hình chính (ảnh D5/D6).
- **Pool particle không bao giờ thiếu:** `particles_overwritten = 0` trong 5 lượt stress đo bằng bộ đếm mới (Otter, Red Fox, Cobra, Snowy Owl, và Otter cast gấp đôi: đỉnh 1 962 / 3 000).
- **Voice:** đỉnh đúng trần 16 khi tải nặng (cap toàn cục D6 hoạt động; R có ưu tiên cao nhất nên giành voice của âm thấp hơn).
- **RAM:** working set ~150–156 MB, private ~310–325 MB; không lượt 15 s nào tăng dần.
- Ba frame dài (285 / 736 / 2 678 ms) xuất hiện 3 lần trong khoảng 70 lượt, không tái hiện khi lặp lại (14 lượt, 0 frame > 33 ms). Cơ chế: Windows chặn bước swap/poll cửa sổ (xem §6).

**Kết luận:** không có nút cổ chai khi chạy → không tối ưu renderer / particle / chất lượng hình.

## 5. Thời gian tải

Log `STARTUP:` (sau khi cửa sổ mở; trước đó là đọc JSON + tạo cửa sổ).

| Giai đoạn | Trước (TB 60 lượt) | Sau (TB 9 lượt) |
|---|---|---|
| Nướng sprite (SVG + procedural, GPU) | 1 071 ms | ~1 140 ms (không đổi code; dao động) |
| Âm thanh (thiết bị + 219 bản tổng hợp) | **643 ms** | **~354 ms** (−45%; 252–425 ms) |
| Tổng | **1 810 ms** | **~1 525 ms** (−16%) |

Tối ưu duy nhất của D7: tổng hợp âm trên tối đa 8 luồng, giống từng sample bản một luồng (test). 186 texture,
ước tính **74,8 MB** VRAM cho texture (RGBA8 + mipmap) + atlas VFX 976×952.

## 6. Phiên dài và thu nhỏ cửa sổ (Scenario G)

`--vfx-lab red_fox --lab-cycle 1800 --lab-cast BQEFR 150 --lab-period 0.75`, Ultra, capped.

- **Lần 1** (bản trước khi sửa thu nhỏ): game **đứng 44 s, 203 s và 161 s** khi cửa sổ bị thu nhỏ trong lúc chủ dự án dùng máy; lệnh `timeout` dừng lượt đo nên không có tổng kết. Tái hiện: thu nhỏ 15 s → đứng 15,0 s (ẩn cửa sổ thì không). Đã sửa (D7_QA_REPORT lỗi #4).
- **Lần 2** (bản cuối): chạy **750 s** (khoảng 59 lần đổi pet, mỗi lần là một lượt chơi mới) thì chủ dự án yêu cầu dừng sớm để commit (kế hoạch 900 s). Timeline mỗi giây (`Claude outputs/d7/long/…mem.csv`):
  - Working set: 155,2 MB lúc đầu; TB phút đầu 151,8 MB, phút cuối 154,6 MB.
  - Private bytes: TB phút đầu 315,2 MB, phút cuối 315,6 MB.
  - Particle đỉnh 980 và về 0–90 sau mỗi lần đổi pet; voice về 0–3.
  - Một lần cửa sổ bị thu nhỏ 10 s: log `WINDOW: minimized, world paused`, chạy tiếp bình thường.
  - **Không thấy rò rỉ bộ nhớ, tích tụ particle hay tích tụ âm** trong 12,5 phút này.

## 7. Trước / sau

Lượt đo lại đầy đủ A–F **không chạy**: chủ dự án dừng lượt đo dài để commit. Bằng chứng so sánh có được (A/B xen kẽ exe cũ / mới, capped, cùng kịch bản):

| Kịch bản | Exe cũ: FPS / 1% low / p99 ms | Exe mới: FPS / 1% low / p99 ms |
|---|---|---|
| E Snowy Owl (3 lượt mỗi bên) | 141,5–141,9 / 121,5–124,9 / 7,79–7,98 | 141,2–141,8 / 121,6–123,6 / 7,91–7,96 |
| F Snowy Owl (2 lượt) | 141,4–142,1 / 124,4–126,2 / 7,73–7,81 | 141,8–141,9 / 125,2–125,5 / 7,83–7,86 |
| F Cobra (2 lượt) | 141,9–142,1 / 122,7–126,8 / 7,72–7,76 | 141,9–142,0 / 122,8–126,0 / 7,80–7,84 |

Như dự kiến: D7 không đổi đường vẽ hay gameplay nên FPS như nhau; cải thiện đo được là thời gian tải (§5).
Chạy lại toàn bộ khi cần: `bash tools/bench_d7.sh "Claude outputs/d7/after" 15` rồi
`PYTHONIOENCODING=utf-8 python tools/bench_table.py "Claude outputs/d7/baseline" "Claude outputs/d7/after" </dev/null`.

## 8. Không đo được

| Chỉ số | Lý do |
|---|---|
| Draw call | raylib (DLL MSYS2) không có bộ đếm draw call/batch; thêm vào phải sửa raylib. Atlas VFX gom particle vào một texture, mỗi lớp vẽ alpha rồi additive |
| GPU time mỗi frame | raylib không có timer query; dùng uncapped frame time + GPU % của nvidia-smi thay thế |
| VRAM theo tiến trình | nvidia-smi (WDDM) chỉ cho tổng GPU; ghi tổng + mức trước khi mở game, cộng ước tính texture |
| Máy khác / chạy pin | Chỉ đo máy này, cắm sạc. Ghi nhận cũ: chạy pin ~70 FPS do Windows giới hạn |
