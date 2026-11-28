# AUDIO_ASSET_MANIFEST.md — ELYMON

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
| Snowy Owl (D5) | `ice/feather_cast`, `ice/crystal_hit`, `ice/ice_shard_cast`, `ice/shatter`, `ice/frost_wind`, `ice/field_form`, `ice/field_loop`, `ice/freeze` + R | PLAN |
| Otter (D5) | `water/bubble_cast`, `water/bubble_pop`, `water/aqua_shot`, `water/splash`, `water/heal_wave`, `water/shield_up`, `water/shield_pop` + R | PLAN |
| Pangolin (D5) | `earth/stone_cast`, `earth/stone_hit`, `earth/boulder_roll`, `earth/boulder_hit`, `earth/armor_on`, `earth/slam`, `earth/debris` + R | PLAN |
| Cheetah (D5) | `lightning/claw_zap`, `lightning/dash_crack`, `lightning/chain_zap`, `lightning/overcharge_on`, `lightning/overcharge_loop` + R | PLAN |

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
