# AUDIO_ASSET_MANIFEST.md — ELYMON

**Mới nhất 2026-11-29 — D7 Final QA & Optimization (chủ dự án duyệt và yêu cầu commit):** baseline A–F 60 lượt (capped 140–144 FPS mọi kịch bản; uncapped 815–1109 FPS ≈ 0,9–1,2 ms/frame; không có nút cổ chai), phiên dài 750 s không tăng RAM, UBSan + `_GLIBCXX_ASSERTIONS` sạch. Sửa 5 lỗi: thu nhỏ cửa sổ làm game đứng còn âm lặp vẫn kêu, SFX Volume chưa tác động âm đang phát/tạm dừng, voice tạm dừng bị giành, lượt `--shot`/`--bench` ghi đè `saves/settings.json`, chú thích Gallery. Tối ưu: tổng hợp âm đa luồng (643 → ~354 ms, giống từng sample). Không đổi gameplay/balance/VFX/recipe. Release/Debug **719 checks/bản, 0 failures**. Chưa chạy lại đủ A–F sau sửa (chủ dự án dừng để commit). Chi tiết: `docs/D7_QA_REPORT.md`, `docs/PERFORMANCE_BENCHMARK.md`. Không mở Phase 4/Mythical. Các dòng D6 "chờ review" bên dưới là lịch sử.


**Cập nhật mixer D6 (2026-11-29), không thay asset hay recipe nào:**
- Giới hạn 16 voice nay tính chung cả one-shot và loop (loop tối đa 8, không bị cướp); loop giữ riêng voice của nó.
- Âm trong thế giới (one-shot + loop) tạm dừng khi mở Pause / Crafting / Settings hoặc VFX Lab pause, chạy tiếp khi đóng; dừng hẳn khi về Main Menu hoặc bắt đầu lượt mới. Âm UI cũ không bị ảnh hưởng.
- Soft limiter ở đầu ra mix (ngưỡng 0.85): mức bình thường giữ nguyên từng sample, đỉnh cộng dồn không bị cắt cứng.
- `poison/petrify_on` và `poison/petrify_break` thêm khoảng cách tối thiểu 80 ms (một nhóm mục tiêu chỉ phát một lần); làm mới Petrify không phát lại.
- Passive Pangolin/Cheetah không còn phát `earth/armor_*`, `lightning/overcharge|discharge` khi vào/ra tầm aura.


**Chốt review 2026-11-28:** chủ dự án xác nhận âm Basic/F mới đạt ("Oke perfect r") và yêu cầu commit. Q/E/R Ice và R Fox đã được duyệt ở các lượt trước. D5-A được duyệt để ghi Git; không mở D5-B/C/D/D6/D7. Release/Debug:343 checks/bản,0 failures. Các dòng chờ review/chưa commit bên dưới giữ lịch sử từng lượt.

Danh sách âm thanh của kỹ năng và chiến đấu: tên trong game, nguồn, giấy phép, kỹ năng sử dụng.
Quy định (chủ dự án, Phase 3.5H-D):
- Chỉ dùng **CC0** từ nguồn tin cậy, hoặc âm **tổng hợp bằng code** (nguyên bản).
- Không dùng đồ trả phí, không rip từ game khác, không dùng giấy phép không rõ ràng.
- Mỗi file tải về phải ghi nguồn (URL trang tác phẩm), tác giả, giấy phép và ngày tải.

## Cách hệ thống tìm âm
- Tên âm có dạng `<nhóm>/<tên>`, ví dụ `fire/fireball_cast`.
- File nằm ở `assets/audio/sfx/<nhóm>/<tên>[_<n>].wav|ogg`. Các đuôi `_1`, `_2`, … là biến thể, game chọn ngẫu nhiên.
- **Có file thì dùng file; không có thì dùng công thức tổng hợp cùng tên** (`src/systems/SkillAudio.cpp`).
- Thêm hoặc thay file không cần build lại, chỉ cần chạy lại game.
- Mixer (`AudioSystem`):
  - pitch ±5%, volume ±8% mỗi lần phát;
  - cooldown theo tên, tối đa 3 lần phát đồng thời mỗi tên, tối đa 16 âm toàn cục, ưu tiên R > kỹ năng > va chạm > đòn thường;
  - âm lượng theo khoảng cách tới camera, pan trái/phải;
  - âm lặp (vùng đất, hào quang) bật bằng `EffectsSystem::SoundLoop` và tắt dần đúng lúc hiệu ứng hết (D4);
  - Master / SFX / Music trong Settings.

## Trạng thái

**Mới nhất — Basic/F (2026-11-28):** chủ dự án đã nghe duyệt Q/E/R phiên fracture,
yêu cầu đổi tiếp đánh thường và F theo chất băng nứt. `feather_cast`, `feather_hit`,
`chill`, `freeze`, `thaw`, `field_form`, `field_break` (21 biến thể, SYN nguyên bản)
đã chuyển sang xung noise nứt/vỡ/vụn; không còn helper nốt Crystal. Nguồn vẫn
`IceAudio.cpp`, không có asset ngoài mới. 26 biến thể còn lại (Q/E/R và nền chung)
giữ nguyên từng sample; vẫn16 recipes/47 biến thể Ice,46 tên trong bank. CTest
Release/Debug343 checks/bản đạt. Chờ nghe duyệt riêng Basic/F; không yêu cầu duyệt
lại Q/E/R. Chi tiết/mẫu WAV: báo cáo D5 §7. Các mục dưới giữ lịch sử từng lượt.

**Lượt mới nhất (2026-11-28):** chủ dự án nhận xét Q/E/R Ice giống piano, duyệt
F Owl và R Fox. Q cast/hit, E, R charge/erupt được phối lại từ các xung noise
ngắn, không dùng Crystal/Tone hoặc nốt tăng cao độ; thêm `ice/fracture_chill`,
`ice/fracture_freeze`, `ice/fracture_thaw` (3 biến thể mỗi tên, SYN nguyên bản,
`IceAudio.cpp`) để F giữ âm cũ. Nay16 Ice recipes/47 biến thể, tổng bank46 tên.
Helper so sample trước/sau:23 biến thể ngoài phạm vi sửa giữ nguyên,0 lỗi.
343 checks/bản Release/Debug; tín hiệu hữu hạn/có năng lượng, chưa xác nhận nghe.
Hai video tham chiếu chủ dự án gửi không tải được qua web, không có nội dung âm
để đối chiếu và không lấy audio vào game. URL/giới hạn tại báo cáo D5 §6. Bản mới
dựa trên mô tả nứt/vỡ, cần nghe review; các ghi nhận dưới đây là lịch sử.

**Revision sau phản hồi ngày2026-11-28:** chủ dự án không nghe thấy Basic/Q/E Owl.
Tái hiện được bộ lọc cuối Ice8500Hz mất ổn định, tạoNaN rồi Normalize làm mất tiếng.
Đổi riêng Ice xuống5500Hz; không sửa mixer/bộ lọc chung hay âm Fox/Cobra đã duyệt.
Test cả38 biến thể hữu hạn, không rỗng, peak<=0.96 và RMS>=0.015.
Âm `bloom_erupt` được phối lại: nhát vỡ đầu mạnh, chín tiếng nứt từng phiến dồn
nhau, cộng hưởng tinh thể, hạt vụn lách cách; `freeze` có các tiếng kết tinh/vỡ rời.
Giảm nền frost của R để âm vỡ nổi rõ. Đã xuất13 WAV mẫu trong
`Claude outputs/d5a-revision/`, cần chủ dự án nghe/chốt cảm giác thực tế.

Fox R thêm `fire/inferno_launch` (3 biến thể, SYN) và
`fire/inferno_ground_loop` (2 biến thể, SYN, loop gắn7s game time), cùng nguồn
`src/systems/SkillAudio.cpp`; giữ âm charge/burst đã duyệt. Âm cũ
`inferno_burn` vẫn đăng ký để tương thích nhưng R mới dùng loop. Tổng bank43 tên.
Không có file CC0 mới; các ghi nhận D5-A ban đầu dưới đây là lịch sử trước sửa lỗi.

**Cập nhật D5-A 2026-11-28:** Snowy Owl có 13 recipe Ice nguyên bản tại
`src/systems/IceAudio.cpp` (38 biến thể render lúc startup). Nạp thành công trong
game, **chưa được nghe/duyệt chất lượng**. Không phải file CC0 hay tiếng beep đơn;
các lớp gió lọc, crackle, cộng hưởng tinh thể phi điều hòa và echo được phối riêng.

| Tên `ice/…` | Sự kiện | Biến thể |
|---|---|---|
| `feather_cast`, `feather_hit` | Basic phóng / chạm | 3 mỗi tên |
| `shard_cast`, `shard_hit` | Q phóng / chạm, hết tầm, vật cản | 3 mỗi tên |
| `chill` | Chill mới từ Ice, có minInterval | 3 |
| `freeze`, `thaw` | Đóng băng / tan; thaw dùng cả cuối R và hủy charge | 3 mỗi tên |
| `frost_wind` | E | 3 |
| `field_form`, `field_break` | F tạo vùng / kết thúc | 3 mỗi tên |
| `frost_bed` | Loop F/R, vòng đời gắn game time | 2 |
| `bloom_charge`, `bloom_erupt` | R tụ 0.35s / nổ | 3 mỗi tên |

CC0 khảo sát: [Kenney Impact Sounds](https://kenney.nl/assets/impact-sounds),
tác giả Kenney; trang chính ghi **Creative Commons CC0**, xác minh 2026-11-28.
Không tải thành công: URL ZIP cũ trả HTML, endpoint `download-link` của trang trả
`forbidden`. **Không có file này được đưa vào assets hoặc gắn nhãn CC0 trong game.**
Còn thiếu để phối nếu bản tổng hợp cần cải thiện sau khi nghe: glass/ice fracture
ngắn, debris/shatter nhiều mảnh, gió lạnh tự nhiên. Không tuyên bố CC0 đã tích hợp.

Cap mixer thực tế hiện tại: 16 one-shot + 8 loop riêng, không phải tổng16 như mô tả
lịch sử bên dưới. D5-A chưa sửa mixer của Fox/Cobra. Stress có thể hiển thị >16 voices.
| Ký hiệu | Nghĩa |
|---|---|
| SYN | Tổng hợp bằng code (nguyên bản, không cần giấy phép) |
| CC0 | File tải về, giấy phép CC0, đã ghi nguồn |
| PLAN | Đã lên kế hoạch, chưa có |

## Âm đang có (D2 — nền tảng)
| Tên | Dùng cho | Trạng thái | Nguồn / giấy phép |
|---|---|---|---|
| `common/whoosh_soft` | Lớp nền gió cho phóng chiêu | SYN | `SkillAudio.cpp` |
| `common/impact_heavy` | Lớp va chạm nặng; VFX Lab demo (phím V) | SYN | `SkillAudio.cpp` |
| `common/charge_up` | Lớp nền tụ lực của Ultimate | SYN | `SkillAudio.cpp` |
| 8 âm cũ (`swing`, `gather_wood`, …) | Công cụ, UI | SYN | `AudioSystem.cpp` |

## Kế hoạch theo pet (D3 trở đi)
Mỗi pet có âm riêng; không dùng một âm đổi pitch cho mọi pet.

| Pet | Âm cần có | Trạng thái |
|---|---|---|
| Red Fox (D3) | `fire/flame_shot_cast`, `fire/flame_shot_hit`, `fire/burn_tick`, `fire/fireball_cast`, `fire/fireball_explode`, `fire/flame_wave`, `fire/blazing_dash`, `fire/inferno_charge`, `fire/inferno_burst`, `fire/inferno_burn` (3.3 s, tự tắt dần), `fire/fizzle` | **SYN** (`SkillAudio.cpp`), chờ chủ dự án nghe. Âm nào chưa đạt sẽ được thay bằng CC0 cùng tên |
| Cobra (D4) | `poison/venom_shot_cast`, `poison/venom_hit`, `poison/poison_tick`, `poison/poison_orb_cast`, `poison/poison_orb_burst`, `poison/toxic_pool_start`, `poison/toxic_pool_loop` (lặp liền mạch, phát đúng thời gian vũng tồn tại), `poison/venom_curse`, `poison/cobra_hiss`, `poison/petrify_charge`, `poison/petrify_spray`, `poison/petrify_on`, `poison/petrify_break`, `poison/fizzle` | **SYN** (`SkillAudio.cpp`), **chủ dự án đã nghe và duyệt (2026-11-28)** |
| Snowy Owl (D5-A) | 13 tên âm trong bảng D5-A phía trên, gồm Basic/Passive/Q/E/F/R, Freeze và thaw | SYN (`IceAudio.cpp`), chờ chủ dự án nghe duyệt |
| Otter (D5) | `water/bubble_cast`, `water/bubble_pop`, `water/aqua_shot`, `water/splash`, `water/heal_wave`, `water/shield_up`, `water/shield_pop` + R | PLAN |
| Pangolin (D5) | `earth/stone_cast`, `earth/stone_hit`, `earth/boulder_roll`, `earth/boulder_hit`, `earth/armor_on`, `earth/slam`, `earth/debris` + R | PLAN |
| Cheetah (D5) | `lightning/claw_zap`, `lightning/dash_crack`, `lightning/chain_zap`, `lightning/overcharge_on`, `lightning/overcharge_loop` + R | PLAN |

## Âm môi trường Phase 4A (tổng hợp nguyên bản; chủ dự án nghe 2026-11-29: suối hơi to → bed 0,42 → 0,30)

| Tên | Recipe | Dùng |
|---|---|---|
| `ambient/wind` | `systems/AmbientAudio.cpp` `Wind` — noise low-pass + band, tremolo 0,21 Hz, loop 7 s | Gió nền, to hơn ở đồng cỏ |
| `ambient/stream` | `Stream` — noise band-pass + high-pass, bubbles, crackle nhỏ, loop 5 s | Đặt tại điểm nước gần nhất |
| `ambient/bird` ×4 | `Bird` — 2–4 tiếng chíp quét tần 2,6–4,9 kHz, echo ngắn | Chim kêu quanh player mỗi 2,5–7,5 s |

| `ambient/tundra_wind` | `TundraWind` — noise band-pass cộng hưởng + hiss, tremolo 0,16 Hz, loop 8 s | Bed Frozen Tundra |
| `ambient/shadow_night` | `ShadowNight` — rền thấp + trill côn trùng 4,3 kHz (tremolo 13 Hz) + giọt nước | Bed Shadow Woods |
| `ambient/dunes_wind` | `DunesWind` — gió low-pass + hiss + hạt cát crackle | Bed Golden Dunes |
| `ambient/waves` | `Waves` — 3 đợt sóng vỗ (noise lên/xuống) + rì rào nền, loop 9 s | Bed Azure Coast |
| `ambient/lava` | `LavaBed` — rền rất thấp + bọt trầm + lách tách | Bed Inferno Highlands |
| `ambient/gull` ×2 | `Gull` — 2–3 tiếng kêu saw lướt xuống, low-pass, echo | Coast |
| `ambient/ice_creak` ×2 | `IceCreak` — crackle + tiếng trượt trầm | Tundra |
| `ambient/lava_pop` ×3 | `LavaPop` — bọt trầm + vỡ ngắn | Inferno |
| `ui/discover` | `Discover` — noise quét lên + hạt lấp lánh + tam giác nhẹ, không giai điệu | Khám phá biome mới |
| `ui/shift_warning` | `ShiftWarning` — rền trầm dâng + lấp lánh quét lên, echo | 60 s trước khi xoay biome |
| `ui/shift` | `Shift` — tiếng gió quét dài + hạt | Lúc thế giới bắt đầu xoay |

Không có file CC0. Test kiểm tra mẫu hữu hạn, không clip, không im; chất lượng nghe cần chủ dự án duyệt (4A-2 chưa ai nghe).

## Thú hoang + chết/hồi sinh Phase 4B-1 (tổng hợp nguyên bản, `systems/WildlifeAudio.cpp`; chưa ai nghe)

Mỗi loài phát cùng recipe ở cao độ riêng (`pitch` trong `data/wildlife.json`, `SoundParams::pitch` mới).

| Tên | Recipe | Dùng |
|---|---|---|
| `wild/call` ×2 | `Call` — huff thở band-pass + formant tam giác rơi 600→430 Hz, echo nhẹ | Tiếng gọi khi rảnh (nhỏ, 10–26 s/lần, trong 1300) |
| `wild/alert` | `Alert` — tiếng kêu ngắn 900→1450 Hz + hơi thở | Giật mình bỏ chạy |
| `wild/growl` | `Growl` — saw 105 Hz + noise low-pass, tremolo 26 Hz | Lao vào tấn công |
| `wild/bite` ×2 | `Bite` — click high-pass + thump 320→110 Hz | Cắn / húc ngắn |
| `wild/charge` | `Charge` — khịt band-pass + 4 tiếng móng trầm | Wild Boar lao |
| `wild/hurt` ×2 | `Hurt` — kêu ngắn 760→460 Hz | Bị trúng đòn |
| `wild/die` | `Die` — rên rơi 520→220 Hz + làn hơi, echo; không ghê | Bị hạ |
| `wild/hit` ×2 | `Hit` — thump đệm 170→70 Hz + noise | Đòn của player trúng thú |
| `wild/spit` ×2 | `Spit` — pop ướt 420→180 Hz + xì high-pass + lách tách (4B-2) | Salamander / Cinder Toad phun than |
| `wild/web` ×2 | `Web` — "thwip" band-pass quét xuống + tone nhẹ (4B-2) | Spider bắn tơ |
| `bow/draw` | `BowDraw` — kẹt gỗ: noise band-pass cộng hưởng + tremolo 38 Hz + saw trầm (4C-1) | Bắt đầu kéo cung |
| `bow/shoot` ×2 | `BowShoot` — dây "tưng" tam giác 196 Hz + bội âm + vụt (4C-1) | Thả dây |
| `bow/hit` ×2 | `BowHit` — "phập" trầm 210→90 Hz + click (4C-1) | Tên trúng thú / cắm vào cây |
| `ui/coin` | `Coin` — hai ping tam giác 1568 / 2093 Hz | Nhận Gold |
| `ui/death` | `Death` — cụm tam giác thứ thấp đi xuống (392→311→262 Hz) + nền tối, echo, 2,6 s | Death Screen |
| `ui/respawn` | `Respawn` — chuông tam giác đi lên 523/659/784 Hz + lấp lánh | Hồi sinh |

Test kiểm tra mọi biến thể hữu hạn, không clip, không im (`TestWildlife`).

## File CC0 đã tải
Chưa có (D3, D4: chờ chủ dự án nghe bản tổng hợp trước). Khi tải, mỗi file sẽ có một dòng:

| File | Tên âm | Nguồn (URL) | Tác giả | Giấy phép | Ngày tải | Chỉnh sửa |
|---|---|---|---|---|---|---|
| — | — | — | — | — | — | — |

## Lưu ý kiểm tra
- Claude **không nghe được âm thanh** trong môi trường phát triển. Claude chỉ kiểm tra được:
  - âm có được nạp không;
  - độ dài và đỉnh sóng (không clipping, đã normalize về 0.7–0.85);
  - số âm phát đồng thời.
- Chất lượng nghe do chủ dự án đánh giá. Trong VFX Lab, phím **M** bật/tắt âm.

## D5-B/C/D — 2026-11-29

27 recipe/81 biến thể nguyên bản trong ElementAudio.cpp: water11,earth9,lightning7. Noise/bọt/vụn đá/static/sấm tổng hợp riêng cho ELYMON; không tải/trích âm ngoài, URL/license tải không áp dụng. WAV mẫu trong Claude outputs/d5bcd/audio. Kiểm tra finite/peak/RMS đạt; chờ chủ dự án nghe duyệt.

**Chốt review 2026-11-29:** chủ dự án đã duyệt bản cuối và yêu cầu commit. D5-B/C/D (Otter/Pangolin/Cheetah, VFX/SFX/Ultimate), hỗ trợ hồi máu/khiên/DEF, HUD khiên bo tròn liền HP và R Pangolin choáng1/1,2/1,4s được duyệt để ghi Git. Release/Debug581 checks/bản,0 failures. Các dòng chờ review/chưa commit phía dưới là lịch sử; không tự mở D6/D7.
