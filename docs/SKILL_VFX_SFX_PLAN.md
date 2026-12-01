# SKILL_VFX_SFX_PLAN.md — Phase 3.5H-D (Vòng 4)

**Mới nhất 2026-11-29 — D7 Final QA & Optimization (chủ dự án duyệt và yêu cầu commit):** baseline A–F 60 lượt (capped 140–144 FPS mọi kịch bản; uncapped 815–1109 FPS ≈ 0,9–1,2 ms/frame; không có nút cổ chai), phiên dài 750 s không tăng RAM, UBSan + `_GLIBCXX_ASSERTIONS` sạch. Sửa 5 lỗi: thu nhỏ cửa sổ làm game đứng còn âm lặp vẫn kêu, SFX Volume chưa tác động âm đang phát/tạm dừng, voice tạm dừng bị giành, lượt `--shot`/`--bench` ghi đè `saves/settings.json`, chú thích Gallery. Tối ưu: tổng hợp âm đa luồng (643 → ~354 ms, giống từng sample). Không đổi gameplay/balance/VFX/recipe. Release/Debug **719 checks/bản, 0 failures**. Chưa chạy lại đủ A–F sau sửa (chủ dự án dừng để commit). Chi tiết: `docs/D7_QA_REPORT.md`, `docs/PERFORMANCE_BENCHMARK.md`. Không mở Phase 4/Mythical. Các dòng D6 "chờ review" bên dưới là lịch sử.


**Chốt review 2026-11-29:** chủ dự án đã duyệt bản cuối và yêu cầu commit. D5-B/C/D (Otter/Pangolin/Cheetah, VFX/SFX/Ultimate), hỗ trợ hồi máu/khiên/DEF, HUD khiên bo tròn liền HP và R Pangolin choáng1/1,2/1,4s được duyệt để ghi Git. Release/Debug581 checks/bản,0 failures. Các dòng chờ review/chưa commit phía dưới là lịch sử; không tự mở D6/D7.


**Review tiếp 2026-11-29:** chủ dự án duyệt các thay đổi ba pet ở §9, yêu cầu khiên liền mạch/bo tròn và R Pangolin choáng lâu hơn một chút. Đã ghép HP/khiên vào cùng silhouette capsule (HUD và thanh trên đầu); tăng Shock R Pangolin lên1/1,2/1,4s (+0,2s/rank). Build Release/Debug và CTest581 checks/bản,0 failures; đã xem ảnh Otter/Pangolin. Chưa commit.


**Revision chủ dự án 2026-11-29 (§9 báo cáo D5):** tăng bong bóng/sỏi Q/E/F/R theo yêu cầu; F Otter hồi máu kèm khiên, R rộng240/tầm560; E Pangolin chia khiên/DEF cho player trong450, R quạt110° tầm340/370/400; R Cheetah5s,11/13/15 đợt đánh mọi địch trong vùng, damage40/50/60 +30%ATK/đợt, Shock0,55s. HUD/thanh trên đầu hiển thị khiên xám từ lượng hấp thụ thật. Các thông số tăng là bản cân bằng thử theo yêu cầu, chờ review. Release/Debug581 checks/bản,0 failures. Chưa commit.


**Cập nhật 2026-11-29 — D5-B/C/D:** chủ dự án yêu cầu làm trọn Basic/Passive/Q/E/F/R Otter, Pangolin và Cheetah trong cùng lượt, thay giới hạn dừng từng pet trước đây. Ba R đã chốt trong chat; Pangolin đổi thành Earthen Rupture quạt phía trước. Đã triển khai để review, chưa commit. Release/Debug:520 checks/bản,0 failures. Chi tiết báo cáo D5 §8. D5-A đã commit `14e77d5`; các dòng chờ commit/không mở D5-B bên dưới là lịch sử. D6/D7 chưa mở.


Kế hoạch cải tổ hiệu ứng kỹ năng (VFX), âm thanh (SFX), Ultimate R và phản hồi chiến đấu.
Nhánh: `phase-3.5h-d-complete-skill-vfx-sfx` (tách từ `8051222`, Vòng 3).

**Trạng thái:** D1, D2, D3 (commit `74e47e7`) và **D4 (Cobra) xong; chủ dự án đã duyệt Cobra (hình, animation, SFX, hóa đá) ngày 2026-11-28.**
Những mục còn chờ duyệt: §0.2 mục 1 và 2 (mục 3 đã được duyệt ở D3).

**Cập nhật D5-A (2026-11-28):** Glacial Bloom đã được chủ dự án duyệt concept và số liệu §6.3 trong chat. Snowy Owl đã có bản VFX/SFX/R để review; chưa được duyệt chất lượng hình/âm. Chi tiết kiểm kê bốn pet, implementation, tests và giới hạn: [D5_REMAINING_PETS_AUDIT.md](D5_REMAINING_PETS_AUDIT.md). Những câu "bốn Ultimate còn là đề xuất" ở phần D1 lịch sử hiện chỉ còn đúng với Otter/Pangolin/Cheetah. Dừng sau Owl theo text D5 §15/§19.

---

## 0. Quyết định của chủ dự án (2026-11-27)

**Review tiếp theo2026-11-28 (ưu tiên mới nhất):** chủ dự án đã nghe và duyệt
Q/E/R Ice fracture, yêu cầu F và đánh thường cũng chuyển sang tiếng băng nứt.
Đã sửa7 recipe tương ứng, giữ nguyên các âm Q/E/R đã duyệt; chỉ âm thanh, không
đổi hình hoặc gameplay. Báo cáo D5 §7; Basic/F mới chờ nghe review.

**Review mới nhất2026-11-28:** chủ dự án duyệt R Fox mới và F Owl. Chỉ sửa âm
Q/E/R Ice (bỏ cảm giác piano, hướng băng nứt/vỡ) và cọc R chạm viền, giữ nguyên
gameplay. Bản mới đã build/test343 checks/bản, chờ nghe review; hai video tham
chiếu không truy cập được âm để đối chiếu. Chi tiết báo cáo D5 §6.

**Bổ sung được yêu cầu ngày2026-11-28, thay thế hướng nhắm/phạm vi R cũ dưới đây:**
Glacial Bloom bung tinh thể quanh chính Owl, tự tâm180/200/220; tâm theo pet lúc tụ,
chốt khi phát. Inferno của Fox là cầu lửa bay thẳng theo hướng khóa từ đầu tụ,
tầm620, tốc độ520, bán kính đạn28, nổ170/190/210 khi chạm địch/vật cản hoặc hết tầm;
đốt mục tiêu và vùng đất7s, thêm lửa trên vật cản. Chủ dự án giao cân bằng phạm vi
nổ; các con số mới để chơi thử, chưa coi là chốt balance. Damage/cooldown giữ cũ;
quy tắc tụ0.35s/hủy/Skill Point giữ nguyên. SFX Owl Basic/Q/E sửa mất tiếng,
R/Freeze chuyển sang băng vỡ mạnh và lách cách. Báo cáo D5 §5 là kết quả hiện tại.

### 0.1 Đã chốt
| # | Chủ đề | Quyết định |
|---|---|---|
| 1 | Mở khóa R | **Phương án C: rank 1 / 2 / 3 ở Lv 10 / 25 / 40.**<br>- Dùng Skill Point như hiện tại.<br>- Dạng Base học, dùng và nâng R được; **không cần tiến hóa Mythical**, kể cả để lên rank 3. |
| 2 | Ultimate | Đồng ý định hướng:<br>- R là kỹ năng đặc trưng và mạnh nhất; ưu tiên sát thương cao, AOE, đột biến.<br>- Mỗi pet một R riêng, không phải Q phóng to.<br>- Không có R chắc chắn hạ gục mọi mục tiêu.<br>- VFX và SFX của R phải vượt trội Q/E/F.<br>**Red Fox** (vùng lửa bùng quanh pet) và **Cobra** (quạt độc + hóa đá, lấy cảm hứng từ Cassiopeia R nhưng thiết kế và asset nguyên bản) được duyệt hướng. **4 pet còn lại vẫn là đề xuất** (§0.2). |
| 3 | Mythical | **Chờ Phase 5.**<br>- Phase này chỉ làm R cho dạng Base, và chuẩn bị kiến trúc: dữ liệu `mythical` tùy chọn trong `skills.json`, tham số "tier" cho preset VFX/SFX. Kiến trúc chưa được dùng.<br>- Không tự tiến hóa ở Lv 40. |
| 4 | Petrify | **Status mới `Petrify`** trong hệ thống status hiện có, không dùng lại Shock. Cần có:<br>- gameplay riêng, thời lượng cấu hình được;<br>- hình hóa đá riêng, đá kết tinh trên mục tiêu;<br>- animation vào và ra, SFX hóa đá và giải hóa đá;<br>- màu chấm trạng thái riêng;<br>- tuân theo luật boss (hard CC ngắn hơn 70%). |
| 5 | Phong cách VFX | **Đồng ý hai nhóm**:<br>- Năng lượng/chất lỏng: phẳng + glow có kiểm soát, không viền ink.<br>- Vật rắn: cel shading + viền ink.<br>Cả hai phải nhất quán với 2D Cartoon Vector, thể hiện đúng chất liệu nguyên tố. Kết hợp SVG, PNG, animated texture, procedural animation, particle, shader khi phù hợp. Không lạm dụng neon, bloom hay phong cách quá thật. |
| 6 | Âm thanh | **Kết hợp asset CC0 và âm tổng hợp bằng code.**<br>- Được phép tải âm CC0 miễn phí từ nguồn tin cậy; kiểm tra giấy phép từng file, ghi nguồn.<br>- Không tải đồ trả phí, không rip từ game, không dùng giấy phép mơ hồ.<br>- Mỗi pet có âm riêng cho Basic, Passive (nếu hợp), Q, E, F, R gồm cast, impact và âm kéo dài. Không dùng một âm đổi pitch cho mọi pet.<br>- Quản lý trong `AUDIO_ASSET_MANIFEST.md`. |
| 7 | Thời gian tụ R | **Có tụ lực thật 0.35 s** (khoảng 0.3–0.4, chỉnh riêng từng R qua `chargeTime`).<br>- Trong lúc tụ: animation chuẩn bị, năng lượng tích tụ, âm buildup, hiện vùng tác động; chưa gây sát thương.<br>- Kết thúc tụ: hiệu ứng chính, sát thương, trạng thái, âm impact.<br>- Chỉ áp dụng cho R. Quy tắc khi bị ngắt: §0.2 (chờ duyệt). |
| 8 | Settings | Thêm:<br>- Graphics: **VFX Quality** (Low / Medium / High / Ultra, mặc định High), **Screen Shake** On/Off, **Shake Intensity**.<br>- Audio: **Master / SFX / Music Volume** bằng thanh trượt, có hiệu lực ngay.<br>- **Lưu lại sau khi thoát game.**<br>- VFX Quality không bao giờ đổi sát thương, hitbox hay phạm vi. Ở Low vẫn thấy hiệu ứng chính và phạm vi kỹ năng. |

### 0.2 Còn chờ chủ dự án duyệt (trước khi làm phần tương ứng)
1. **Ultimate của Otter (Tidal Surge), Pangolin (Earthen Bastion), Cheetah (Thunderstorm):** bảng §6.3 vẫn là đề xuất. Cần duyệt trước phần triển khai tương ứng. **Snowy Owl (Glacial Bloom) đã được duyệt concept/số liệu ngày 2026-11-28**, D5-A đã triển khai, chờ review chất lượng.
2. **Số liệu cụ thể của Inferno và Petrifying Venom** (§6.3: sát thương, phạm vi, cooldown, thời lượng Petrify 1.2 / 1.4 / 1.6 s). Hướng đã được duyệt; số sẽ chỉnh sau khi bạn thử ở D3/D4, cần duyệt trước khi chốt.
3. **Quy tắc khi R đang tụ lực** — **đã duyệt ở D3** ("oke, làm D3"), dùng cho Inferno và Petrifying Venom:

| Tình huống trong 0.35 s tụ lực | Đề xuất |
|---|---|
| Pet bị khống chế cứng (Freeze, Shock, Petrify, Silence) | **Hủy R.** Không gây sát thương. Cooldown đặt về **2 s** (chống spam) thay vì cooldown đầy đủ |
| Pet bị hạ gục (Knocked Out) | Hủy R, cooldown về 0 (khi hồi sinh dùng lại được) |
| Pet bị đẩy lùi (Knockback) | Không hủy. R kích hoạt tại vị trí mới |
| Player ra lệnh di chuyển, tấn công, gọi về (chuột phải, Space) | Không hủy. Pet đứng yên đến hết thời gian tụ, rồi mới thực hiện lệnh mới (dùng cơ chế `castTimer` đang có) |
| Player bấm Q/E/F trong lúc tụ | Bị từ chối (đang tụ). Không xếp hàng |
| Hướng / điểm nhắm | Chốt tại lúc bắt đầu tụ. Vùng tác động hiện suốt lúc tụ. R quanh pet (Inferno) lấy tâm tại vị trí pet lúc kích hoạt |
| Mục tiêu di chuyển trong lúc tụ | Ai ở trong vùng **lúc kích hoạt** thì trúng |

---

## 1. Hiện trạng kỹ thuật (đọc từ source)

### 1.1 Luồng kỹ năng
- `systems/SkillSystem.cpp::Cast` chạy kỹ năng theo `behavior` trong `data/skills.json`:
  - Hành vi hiện có: projectile, cone, dash, groundZone, selfPulse, healAllies, shieldAllies, selfBuff, chainLightning, targetDebuff.
  - Cuối mỗi case gọi trực tiếp `EffectsSystem::Burst/Ring/Cone/Bolt` với `ElementColor/ElementAccent`.
- Đòn đánh thường:
  - `PerformBasicAttack` bắn `Projectile`, homing theo mục tiêu.
  - Riêng Cheetah đánh cận chiến: một hình nón chớp 0.18 s cộng một tia sét.
- `CombatSystem`:
  - Mỗi 2 frame sinh 1 hạt tròn làm vệt (`SpawnTrail`).
  - Nổ (`Explode`) = 1 vòng + 18 hạt.
  - Trúng đích = 7 hạt.
  - Vùng đất có hạt "mote" ngẫu nhiên.
- `PetController`: vệt dash là các vùng nhỏ, cộng 3 hạt vệt mỗi bước.

### 1.2 Vì sao hiệu ứng chỉ là "đốm tròn"
| Nguyên nhân | Chỗ trong code |
|---|---|
| Hạt chỉ có 2 hình: tròn hoặc vuông (`Particle::square`) | `include/systems/EffectsSystem.h` |
| Mọi kỹ năng dùng cùng hàm `Burst`, chỉ khác màu | `SkillSystem.cpp`, `CombatSystem.cpp` |
| Màu cố định từ lúc sinh, alpha giảm tuyến tính, cùng drag 3.5, không trọng lực, không xoay theo vận tốc | `EffectsSystem::Update/Burst` |
| Không có blend additive, không có texture hạt, không có emitter liên tục, không có ribbon trail, không có decal | toàn bộ hệ VFX |
| Đạn = 1 sprite glow + 1–2 hình tròn (Fireball và Flame Shot cùng kiểu `Orb`) | `CombatRenderer.cpp::DrawProjectiles` |
| Vùng đất = vòng tròn mờ + vết nứt/bong bóng đơn giản | `CombatRenderer.cpp::DrawZones` |
| Vòng `Ring`, tia `Bolt` một màu phẳng | `DrawCombatEffects` |

### 1.3 Âm thanh hiện tại
- `AudioSystem` có **8 âm**: Swing, GatherWood, GatherStone, Deny, Craft, LevelUp, TierUp, UiClick.
  - Âm được tổng hợp bằng code (sine + noise lọc).
  - Nếu có file `assets/audio/<tên>.wav|ogg` thì dùng file thay thế (hiện thư mục trống).
- **Mọi lần dùng kỹ năng Q/E/F đều phát `Swing`** (tiếng vung công cụ của player): `GameSession::TryCast`.
- **Đòn đánh thường, va chạm, nổ, vùng đất, trạng thái: không có âm thanh nào.**
- Chưa có:
  - Âm lượng riêng cho SFX/Music trong Settings.
  - Giới hạn số âm phát đồng thời.
  - Âm lượng theo khoảng cách.
  - Biến thể âm (variation).

### 1.4 Ultimate R hiện tại
- `pets.json`: cả 6 pet có `"R": ""`, tức **chưa có kỹ năng R nào**.
- `Pet::CanUpgrade`:
  - Trả `NeedsMythical` nếu `Stage() != Mythical`.
  - Trả `NeedsMythical` nếu chưa có id kỹ năng.
- `Stage()` chỉ là nhãn suy ra từ level (Lv 40+ là Mythical). **Chưa có hệ thống tiến hóa thật** (Phase 5).
- Mốc rank của R: `balance.json → pets.rankLevels.R = [40, 45, 50]`, tối đa 3 rank.
- Skill Point:
  - Nhận ở 18 mốc level (1, 3, 5, 7, 10, 12, 15, 17, 20, 22, 25, 27, 30, 33, 36, 40, 45, 50).
  - Q5 + E5 + F5 + R3 = 18, nên **ngân sách điểm đã tính sẵn cho R**.
- Giao diện:
  - Ô R vẽ ổ khóa.
  - Tooltip HUD ghi "unlocks after Mythical Evolution at Level 40".
  - Màn chọn pet ghi "Unlocks after Mythical Evolution at Level 40 (Phoenix)".
- `GAME_DESIGN.md`:
  - §11–12 ghi "Ultimate R được mở khóa khi tiến hóa Mythical".
  - §13 liệt kê Ultimate của dạng Mythical (Phoenix Rebirth, Absolute Zero, Ocean's Blessing, World Breaker, Thunder God, Hydra's Wrath).
  - **Chủ dự án nay xác định đây là hiểu sai**: dạng Base phải có R riêng. Đề xuất ở §6.
- Save/Load chưa có (Phase 8), nên thay đổi R không ảnh hưởng dữ liệu lưu.

---

## 2. Kiểm kê pet và kỹ năng

Ký hiệu SFX "Swing": tiếng vung công cụ dùng chung. "—": không có âm.

### Red Fox — Fire — Damage / Burn
| Ô | Kỹ năng | Chức năng thật (skills.json) | VFX hiện tại | SFX hiện tại |
|---|---|---|---|---|
| Basic | Flame Shot | Đạn homing, tốc độ 560 | Orb tròn + vệt hạt tròn | — |
| Passive | Burning Touch | Đòn thường gây Burn 3 + 15% ATK, 3 s | Chấm trạng thái + lửa nhỏ trên mục tiêu | — |
| Q | Fireball | Đạn 30–70 + 50% ATK, nổ r60, Burn, CD 6→4 | Orb to hơn Flame Shot, nổ = vòng + 18 hạt | Swing |
| E | Flame Wave | Nón 60°, tầm 220, 40–100 + 60% ATK, Burn, CD 10→8 | Quạt phẳng mờ + 26 hạt | Swing |
| F | Blazing Dash | Lao 220–300, sát thương trên đường, để lại vệt lửa 2.5 s, CD 16→12 | 3 vòng mờ, vệt = vùng nhỏ | Swing |
| R | — | Chưa có | Ổ khóa | — |

**Vấn đề:** Fireball và Flame Shot trông như nhau. Lửa không có hình lưỡi lửa, không có lõi sáng, không có khói, không có tàn lửa bay lên.

### Snowy Owl — Ice — Crowd Control
| Ô | Kỹ năng | Chức năng | VFX hiện tại | SFX |
|---|---|---|---|---|
| Basic | Frost Feather | Đạn homing 640 | Sprite lông vũ phẳng | — |
| Passive | Chilling Touch | Đòn thường Chill 25%, 1.5 s | Chấm trạng thái | — |
| Q | Ice Shard | Đạn xuyên, 28–68 + 45% ATK, slow 25–37%, CD 5→4 | Hình thoi + vệt hạt tròn | Swing |
| E | Frost Wind | Nón 70°, tầm 240, đẩy lùi 120, slow 35–55%, CD 11→9 | Quạt phẳng + hạt tròn | Swing |
| F | Frozen Field | Vùng r110–150, 4 s, tick + slow, đóng băng người còn trong vùng lúc kết thúc, CD 16→12 | Vòng mờ + 6 vết nứt thẳng | Swing |

**Vấn đề:** không có tinh thể, không có sương, không có bông tuyết; băng chỉ được thể hiện bằng màu xanh.

### Otter — Water — Healing / Support
| Ô | Kỹ năng | Chức năng | VFX hiện tại | SFX |
|---|---|---|---|---|
| Basic | Water Bubble | Đạn homing 500 | Hình tròn bong bóng | — |
| Passive | Healing Spring | Player hồi 1.5 + 0.1×Lv HP/s trong tầm 320 | Không có | — |
| Q | Aqua Shot | Đạn 24–56 + 50% ATK, đẩy lùi 80–140, CD 5→4 | Bong bóng to + hạt tròn | Swing |
| E | Healing Wave | Hồi player và otter 30–78 + 30% ATK, r400, CD 10→8 | Vòng + hạt + chữ "+HP" | Swing |
| F | Bubble Shield | Khiên cho player 40–100 (otter 50%), 4 s, CD 16→12 | Hạt tròn + vòng khiên trạng thái | Swing |

**Vấn đề:** không có dòng nước, gợn sóng hay bọt; hồi máu và khiên trông giống nhau.

### Pangolin — Earth — Tank / Farming
| Ô | Kỹ năng | Chức năng | VFX hiện tại | SFX |
|---|---|---|---|---|
| Basic | Stone Toss | Đạn homing 480 | Viên đá | — |
| Passive | Stone Scales | Player +DEF 6 + 0.3×Lv trong tầm 280 | Không có | — |
| Q | Boulder Shot | Đạn 40–88 + 60% ATK, đẩy lùi 140–220, CD 6→4 | Tảng đá + hạt tròn | Swing |
| E | Earth Armor | Pangolin: khiên 50–130 + DEF 10–26, 5 s, CD 12→10 | Vòng + hạt + chữ | Swing |
| F | Seismic Pulse | Sóng quanh mình r150–190, 35–75 + 50% ATK, stun 0.5–0.9 s, CD 15→13 | 2 vòng + hạt vuông | Swing |

**Vấn đề:** không có mảnh đá, bụi, vết nứt hay cảm giác nặng.

### Cheetah — Lightning — Mobility / Burst
| Ô | Kỹ năng | Chức năng | VFX hiện tại | SFX |
|---|---|---|---|---|
| Basic | Electric Claw | Cận chiến, strikeRadius 30 | Nón chớp 0.18 s + 1 tia | — |
| Passive | Lightning Speed | Player +10% tốc độ trong tầm 280 | Không có | — |
| Q | Thunder Dash | Lao 240–320, gây sốc trên đường, CD 6→4 | Vòng mờ + hạt vệt | Swing |
| E | Chain Lightning | Đánh mục tiêu gần con trỏ, nảy 2–4 lần, giảm 20% mỗi lần nảy, stun ngắn, CD 10→8 | Polyline gấp khúc 2 lớp | Swing |
| F | Overcharge | Tự buff: tốc đánh +40–80%, tốc chạy +20–40%, 4–6 s, CD 16→12 | Vòng + hạt + chữ | Swing |

**Vấn đề:** tia sét là polyline ngẫu nhiên đều màu, không có nhánh, không có lõi sáng, không nhấp nháy.

### Cobra — Poison — DoT / Debuff
| Ô | Kỹ năng | Chức năng | VFX hiện tại | SFX |
|---|---|---|---|---|
| Basic | Venom Shot | Đạn homing 560 | Giọt độc | — |
| Passive | Toxic Touch | Đòn thường Poison 3 + 12% ATK, cộng dồn 3 | Chấm trạng thái | — |
| Q | Poison Orb | Đạn 26–58 + 45% ATK, nổ r70–90, Poison cộng dồn 3, CD 6→4 | Giọt + nổ vòng + hạt | Swing |
| E | Toxic Pool | Vùng r100–140, 4 s, tick + slow, CD 11→9 | Vòng mờ + bong bóng vòng | Swing |
| F | Venom Curse | Mục tiêu gần con trỏ: giảm hồi máu 40–60%, giảm DEF 15–35%, 5–7 s, 20–60 dmg, CD 15→13 | Tia + vòng + hạt | Swing |

**Vấn đề:** không có dòng nọc, sương độc hay bọt vỡ.

---

## 3. Tham khảo hình ảnh (6 ảnh chủ dự án gửi)
Chỉ tham khảo mức độ hoàn thiện, không sao chép hình dạng.

1. **Lửa cartoon:**
   - Lưỡi lửa hữu cơ, 3 tông (lõi vàng → cam → đỏ).
   - Mép có glow mềm, **không có viền ink**.
   - Khói là cụm tròn xám hồng có mảng tối phẳng.
   - Nổ có gai lửa toả ra; vệt lửa là các sợi thuôn dài.
2. **Băng:**
   - Tinh thể nhiều mặt mọc chéo ra từ tâm, mặt sáng/tối rõ.
   - Sương trắng ở chân, bông tuyết và mảnh vụn bay.
   - Glow xanh lạnh.
3. **Đất:** vòng cột đá trồi lên quanh nhân vật, khối có cel shading + viền tối, bụi nâu cuộn ở mép, vết nứt.
4. **Sét:**
   - Tia cyan dày, thuôn hai đầu, gấp khúc sắc.
   - Nhiều tia mảnh tách nhánh, glow mạnh.
5. **Nước:** sóng cuộn 2–3 tông phẳng, bọt trắng ở đỉnh, giọt văng, không viền.
6. **Độc:**
   - Vòng năng lượng xanh chanh trên mặt đất.
   - Tia sáng toả ra, mảng xanh phát sáng.

**Hệ quả cho phong cách (cần chủ dự án xác nhận, §11 câu 5):** quyết định cũ ở `ART_DIRECTION.md` §9c là "outlined cartoon VFX". Ảnh mới cho thấy hướng **hai nhóm**:
- **Năng lượng và chất lỏng** (lửa, sét, nước, sương độc, sương băng): 2–3 tông phẳng + glow additive mỏng, **không có viền ink**. Nếu cần tách khỏi nền cỏ, dùng một viền tối pha màu nguyên tố, ví dụ đỏ sẫm cho lửa.
- **Vật rắn** (đá, cột đá, tinh thể băng, mảnh vỡ): cel shading + viền ink như pet và icon.

---

## 4. Kiến trúc kỹ thuật đề xuất (D2)

Giữ kiến trúc hiện tại: gameplay không vẽ, renderer chỉ đọc state. `EffectsSystem` vẫn là chỗ chứa VFX (có RNG riêng, không ảnh hưởng gameplay).

### 4.1 Particle v2 (mở rộng `EffectsSystem`)
- Hạt có thêm các trường:
  - `sprite`: chỉ số trong **atlas VFX**.
  - `blend`: alpha hoặc additive.
  - Gradient màu 3 mốc theo vòng đời; đường cong size và alpha (ease in/out, pop-in easeOutBack).
  - `gravity` (âm = bay lên), `drag`, `spin`, `stretch` theo vận tốc (tia lửa, giọt).
  - `layer`: decal mặt đất / dưới thực thể / trên thực thể / trên tán cây.
- **Atlas VFX:** sprite hạt vẽ bằng SVG trong `assets/svg/vfx/<element>/`, bake **một lần** vào một texture atlas để vẽ theo lô.
  - Lửa: lưỡi lửa ×4 khung (flipbook), tàn lửa, cụm khói, vệt sao chổi.
  - Băng: tinh thể ×3, mảnh băng, bông tuyết, sương.
  - Nước: giọt, vương miện bắn, gợn, bọt, dải sóng.
  - Đất: mảnh đá ×3, cụm bụi, vết nứt, cột đá.
  - Sét: hồ quang (vẽ procedural), tia lóe, lõi.
  - Độc: giọt nhầy, bong bóng, cụm sương độc, vũng.
  - Chung: soft glow, vòng sốc, sao 4 cánh.
  - Animated texture = flipbook nhiều khung trong atlas.
- **Emitter:** burst, liên tục (theo giây, không phụ thuộc FPS), gắn vào đạn/vùng/pet bằng handle, tự hủy khi chủ thể mất.
- **Ribbon trail:** lưu lịch sử vị trí đạn và dash, vẽ dải thuôn có texture (đuôi Fireball, vệt lao).
- **Decal mặt đất có tuổi thọ:** vết cháy, sương băng, vũng nước, vết nứt, vệt độc.
- **Hình khối riêng:**
  - Shockwave ring thuôn mép.
  - Quạt/nón có texture.
  - Tia sét phân nhánh: tạo lại mỗi 30–50 ms, 2 lớp (lõi trắng + viền màu), dư ảnh.
- **Pool cố định** khoảng 3 000 hạt + giới hạn emitter.
  - Cull ngoài màn hình.
  - Gom vẽ theo blend (≤ 6 lần đổi blend mỗi frame).
  - Không cấp phát mỗi frame.
- **Distortion (heat haze):** shader nhẹ chỉ ở mức Ultra, nếu đo thấy vẫn ≥ 60 FPS. Không bắt buộc.

### 4.2 Lớp tách gameplay ↔ VFX
- `SkillSystem` và `CombatSystem` **thay các lời gọi `effects.Burst/Ring/...` bằng sự kiện ngữ nghĩa**, đúng vị trí cũ, ví dụ:
  - `vfx.Cast(skillId, pos, dir)`, `vfx.Impact(skillId, pos, radius)`, `vfx.ZoneTick(...)`, `vfx.Status(...)`.
- Bảng preset theo **id kỹ năng** (code C++, mỗi kỹ năng một hàm nhỏ) chọn emitter/decal/ribbon và âm thanh.
  - Đạn mang `skillId` để renderer vẽ đúng kiểu.
- `ctest` + so sánh số sát thương ở Training Ground chứng minh gameplay không đổi.

### 4.3 Âm thanh (mở rộng `AudioSystem`)
- **Sound bank theo tên:**
  - Ví dụ `fire/fireball_cast`, `fire/fireball_impact`.
  - Mỗi id 2–4 biến thể (`_1.._4`).
  - Nạp một lần lúc khởi động.
- **Đa âm:** dùng `LoadSoundAlias` (raylib ≥ 5) để cùng một âm phát chồng được.
- **Phát ngẫu nhiên:** biến thể ngẫu nhiên, pitch ±4–8%, volume ±10%.
- **Chống ồn:**
  - Cooldown cho từng id, ví dụ đòn đánh thường tối thiểu 60 ms.
  - Giới hạn tối đa 3 âm đồng thời cho mỗi id, 16 cho toàn hệ thống.
  - Ưu tiên: R > Q/E/F > va chạm > đòn đánh thường > môi trường.
- **Âm thanh không gian:** volume theo khoảng cách tới camera, pan trái/phải nhẹ (`SetSoundPan`).
- **Âm lặp:** vùng lửa/độc kéo dài, hào quang Overcharge, có fade in/out.
- **Settings:** Master / SFX / Music volume (lưu file thuộc Phase 8).
- **Nguồn âm:** xem §8 và câu hỏi §11 câu 6.

### 4.4 Rung màn hình và chất lượng VFX
- **Screen shake** (đã chốt ở Vòng 1):
  - Kiểu trauma, chỉ dùng cho nổ, chấn động và R.
  - Settings "Screen Shake: On/Off".
  - Chỉ dịch offset vẽ, không đụng camera gameplay.
- **Settings "VFX Quality: Low / Medium / High / Ultra":**
  - Điều chỉnh số hạt, số lớp glow, decal, heat haze.
  - **Không đổi hitbox hay gameplay.**

### 4.5 VFX Lab (công cụ xem trước)
Chế độ `--vfx-lab` (và một trang trong Graphics Preview) chạy **một GameSession riêng** trong sân thử nhỏ, dùng đúng `SkillSystem` và `CombatSystem` thật, không chạm tiến trình chính.

| Phím | Chức năng |
|---|---|
| 1–6 | Chọn pet |
| B / P / Q / E / F / R | Đòn đánh thường / passive / từng kỹ năng |
| Space | Phát lại |
| Tab | Base / Mythical (khi có) |
| `[` `]` | Chậm 0.25× / 0.5× / 1× |
| Pause | Dừng hình |
| M | Bật/tắt SFX |
| H | Vẽ phạm vi thật (bán kính, nón, đường lao) |

- Hiện số hạt, số emitter và FPS.
- Mục tiêu thử: hình nộm đứng yên, mục tiêu di chuyển, cụm 5 hình nộm cho AOE.
- Tự hồi lại hình nộm, không có EXP.

---

## 5. Thiết kế hiệu ứng cho kỹ năng hiện có (giữ nguyên gameplay)

Các giai đoạn: **Cast → Main/Travel → Impact → Aftermath**. Cường độ: Basic < Q/E/F < R.

### Red Fox (mẫu chuẩn, D3)
| Kỹ năng | VFX | SFX |
|---|---|---|
| Flame Shot | Cầu lửa nhỏ: lõi vàng trắng, 3–4 lưỡi lửa ngắn chập chờn, ribbon đuôi ngắn, 2–3 tàn lửa. Trúng: bông lửa nhỏ + 4 tàn lửa | Phóng: whoosh lửa ngắn, nhẹ. Trúng: "puff" lửa nhỏ + crackle |
| Burning Touch | Trên mục tiêu: 2–3 lưỡi lửa nhỏ bốc lên, thay chấm tròn | Mỗi tick: tiếng lách tách rất nhỏ, có cooldown |
| Fireball | Miệng cáo bung lửa khi phóng. Quả cầu: glow dưới + 5–6 lưỡi lửa xoay lệch pha + lõi sáng + ribbon sao chổi + tàn lửa + khói. Nổ: chớp 60 ms → bông lửa 8 cánh nở easeOutBack → vòng sốc → 12–18 tàn lửa → khói → vết cháy 1.5 s, rung màn hình vừa | Phóng: whoosh dày + gầm lửa. Bay: tiếng ù lửa nhỏ. Nổ: nổ trầm + crackle + đuôi lách tách |
| Flame Wave | Hơi thở lửa: dải lưỡi lửa cuộn ra theo nón 60°, mép quạt có 3 crest lửa, sóng nhiệt, khói mỏng ở mép xa. Mục tiêu trúng bốc lửa | "Whoomp" phun lửa dài 0.5 s + crackle |
| Blazing Dash | Thân cáo kéo ribbon lửa dày, các lưỡi lửa bốc lên dọc vệt (vùng gây sát thương hiện thật là lửa cháy), tàn lửa bay, kết thúc bung lửa nhỏ, rung nhẹ | Whoosh lao + ù lửa ngắn, vệt cháy lặp nhỏ |

### Snowy Owl
| Kỹ năng | VFX | SFX |
|---|---|---|
| Frost Feather | Lông vũ băng có rìa tinh thể, vệt sương mỏng. Trúng: 3 mảnh băng + sương | Phóng: vút gió lạnh, nhẹ. Trúng: "tink" pha lê |
| Chilling Touch | Mục tiêu: sương bám chân + vài bông tuyết rơi | Mỗi tick: tiếng lạo xạo băng nhỏ |
| Ice Shard | Mũi tinh thể nhiều mặt có highlight, vệt sương, mảnh vụn rơi. Xuyên mục tiêu: nổ mảnh băng nhỏ mỗi mục tiêu | Phóng: tiếng kết tinh "crrk". Mỗi lần xuyên: pha lê vỡ nhỏ |
| Frost Wind | Gió xoắn: các dải gió trắng-xanh cuộn theo nón 70°, bông tuyết và sương bay theo, mục tiêu bị đẩy có vệt sương | Gió lạnh rít 0.6 s + lạo xạo |
| Frozen Field | Băng lan từ tâm, nứt lục giác, tinh thể nhỏ nhô lên, sương bò. Khi kết thúc đóng băng: tinh thể bùng lên rồi vỡ | Bắt đầu: kết tinh lan. Trong lúc đó: gió nhẹ lặp. Kết thúc: vỡ băng |

### Otter
| Kỹ năng | VFX | SFX |
|---|---|---|
| Water Bubble | Bong bóng có phản chiếu + 2 giọt nhỏ theo sau. Trúng: vỡ "pop" + vòng gợn | Phóng: "bloop" nhẹ. Trúng: pop + bắn nước nhỏ |
| Healing Spring | Quanh player: vài giọt sáng bay lên (thưa, không che) | — (passive im lặng) |
| Aqua Shot | Khối nước có dòng chảy xoáy bên trong, đuôi sóng, giọt văng. Trúng: vương miện nước bắn + gợn tròn | Phóng: tiếng nước dội. Trúng: splash lớn |
| Healing Wave | Vòng sóng nước lan ra kèm bọt; player/otter được hồi: cột nước nhỏ dâng lên + dấu cộng sáng | Sóng vỗ + chuông nước trong |
| Bubble Shield | Bong bóng bao quanh player: viền sáng chuyển động, phản chiếu, giọt quanh. Khiên vỡ: bong bóng nổ thành giọt | Bật: bong bóng phồng. Vỡ: pop lớn + nước rơi |

### Pangolin
| Kỹ năng | VFX | SFX |
|---|---|---|
| Stone Toss | Viên đá xoay, bụi nhỏ theo sau. Trúng: 3 mảnh đá + bụi | Phóng: "whup" nặng nhẹ. Trúng: đá va "tok" |
| Stone Scales | Player: vảy đá mờ chạy quanh viền 1 lần khi vào tầm | — |
| Boulder Shot | Tảng đá lăn xoay, đuôi bụi cuộn, đá vụn rơi. Trúng: vỡ mảnh + bụi lớn + vết nứt, rung vừa | Phóng: lăn đá trầm. Trúng: va đập nặng + vỡ đá |
| Earth Armor | Các vảy đá bay vào ghép quanh pangolin, khe hổ phách sáng. Hết hiệu lực: vảy rơi | Đá ghép "clack" + rung trầm |
| Seismic Pulse | Dậm đất: vòng sốc nứt mặt đất lan đến đúng bán kính, mảng đất trồi lên, bụi ở mép, rung mạnh nhất | Rầm trầm + nứt đất + đá rơi |

### Cheetah
| Kỹ năng | VFX | SFX |
|---|---|---|
| Electric Claw | 3 vết vuốt điện sắc, tia lửa điện văng. Trúng: lóe sáng 30 ms | Vút + "zap" ngắn |
| Lightning Speed | Player: vệt điện chạy nhanh dưới chân khi di chuyển (thưa) | — |
| Thunder Dash | Cheetah biến thành vệt sét: dư ảnh 2–3 lần, hồ quang dọc đường, lóe ở điểm đến, rung nhẹ | Sét đánh "crack" + vút |
| Chain Lightning | Tia sét phân nhánh lõi trắng + viền xanh vàng, nhấp nháy tạo lại, lóe ở mỗi mục tiêu, dư ảnh | Zap nối tiếp, mỗi lần nảy cao dần |
| Overcharge | Hồ quang chạy quanh thân, tia lóe định kỳ, lõi sáng ở ngực | Nạp điện ngắn + vo ve điện lặp nhẹ |

### Cobra
| Kỹ năng | VFX | SFX |
|---|---|---|
| Venom Shot | Giọt nọc nhầy rung, nhỏ giọt khi bay. Trúng: bắn tóe + sương nhỏ | Phóng: "pthh" phun + rít nhẹ. Trúng: splat |
| Toxic Touch | Mục tiêu: bong bóng độc nhỏ nổi lên (theo số stack) | Tick: sủi rất nhỏ |
| Poison Orb | Cầu độc sóng sánh có bọt tím, nhỏ giọt. Nổ: bung nhầy + sương độc lan đúng bán kính + vệt độc trên đất | Phóng: rít + nước nhầy. Nổ: splash nhầy + sủi |
| Toxic Pool | Vũng sủi bọt (bọt nổi lên rồi vỡ), sương độc bò sát đất, mép vũng gợn | Bắt đầu: đổ nhầy. Trong lúc đó: sủi lặp. Kết thúc: tan |
| Venom Curse | Tia nọc từ miệng tới mục tiêu, mắt rắn khe dọc hiện trên đầu mục tiêu, sương tím quấn | Rít dài + năng lượng nguyền thấp |

---

## 6. Ultimate R — đề xuất (CHỜ DUYỆT)

### 6.1 Điều kiện mở khóa — ĐÃ CHỐT: phương án C (Lv 10 / 25 / 40)
Ngân sách điểm: đến Lv 10 có 5 điểm (Lv 1, 3, 5, 7, 10), đủ cho Q2 + E1 + F1 + R1.
Bảng phương án ban đầu (để tham khảo):
- **Bỏ điều kiện Mythical:** xóa nhánh `NeedsMythical` trong `Pet::CanUpgrade`.
- R vẫn tối đa **3 rank**, vẫn cần **Skill Point** và **level** như Q/E/F.
- Ngân sách 18 điểm giữ nguyên.

Mốc level của R cần chủ dự án chọn:

| Phương án | Rank 1 / 2 / 3 | Ghi chú |
|---|---|---|
| **A — đề xuất** | **Lv 15 / 30 / 45** | Pet ở dạng Base (dưới Lv 20) đã dùng được R. Đến Lv 15 có 7 điểm: Q2 + E2 + F2 + R1 = 7, vừa đủ. Giống nhịp MOBA (ult ở khoảng 1/3 tiến trình) |
| B | Lv 20 / 30 / 40 | Gắn với mốc Awakened. Dạng Basic (Lv 1–19) chưa có R |
| C | Lv 10 / 25 / 40 | Có R sớm nhất, cùng lúc mở F |
| D | Giữ 40 / 45 / 50, chỉ bỏ điều kiện Mythical | Thực tế gần như không đổi (Lv 40 = Mythical theo nhãn), nên **không đáp ứng** yêu cầu "Base dùng được R" |

- Mốc level đọc từ `balance.json → pets.rankLevels.R`, chỉnh không cần build lại.
- HUD, tooltip, màn chọn pet sẽ ghi "Unlocks at Level N" thay cho "Mythical".
- `GAME_DESIGN.md` thêm một dòng Change Log ghi quyết định mới.

### 6.2 Base và Mythical — ĐÃ CHỐT: Mythical chờ Phase 5
Phần dưới là nền tảng kiến trúc chuẩn bị sẵn, chưa bật.
- **Dạng Mythical chưa tồn tại trong game.** Chưa có hình, chưa có tiến hóa thật (Phase 5); "Mythical" hiện chỉ là nhãn ở Lv 40+.
- Đề xuất: mỗi R có thêm một khối dữ liệu `"mythical"` trong `skills.json` (chỉ số cường hóa và tên Ultimate của dạng Mythical lấy từ GAME_DESIGN §13).
- Khi nào bật khối này là câu hỏi §11 câu 3:
  - (a) chờ Phase 5;
  - (b) bật ngay khi pet đạt nhãn Mythical (Lv 40).
- VFX/SFX Mythical: dùng cùng preset, thêm lớp (glow mạnh hơn, màu nguyên tố Mythical: Magma, Glacial, Tidal, Quake, Thunder, Blight).

### 6.3 Bảng thiết kế Ultimate
Tổng R3 ước tính cho **một mục tiêu**, ATK ở Lv 50 (Mythical × 1.25).
- Để so sánh: Q rank 5 của Red Fox khoảng 160, cooldown 4 s.
- Mọi khống chế cứng tuân theo luật status hiện có: Freeze tối đa 3 s, boss chịu khống chế cứng ngắn hơn 70%.

| | **Red Fox — Inferno** | **Cobra — Petrifying Venom** | **Snowy Owl — Glacial Bloom** |
|---|---|---|---|
| Concept | Giải phóng năng lượng lửa thành vòng lửa xoáy quanh thân, bùng ra, để lại vòng lửa cháy | Ngóc đầu, phun luồng nọc theo quạt phía trước; ai trúng bị hóa đá | Đánh dấu một điểm, tinh thể băng khổng lồ nở bung như hoa băng, đóng băng mọi thứ trong vùng |
| Ngắm | Quanh pet (selfArea) | Nón phía trước (cone) | Chọn điểm (groundPoint), tầm 420 |
| Phạm vi | r 200 / 220 / 240 | Nón 80°, tầm 320 / 340 / 360 | r 150 / 165 / 180 |
| Sát thương | 80 / 120 / 160 + 80% ATK (phép, AOE tức thời) | 70 / 105 / 140 + 70% ATK | 70 / 100 / 130 + 60% ATK |
| Hiệu ứng thêm | **Inferno** (status đã có) 10 / 14 / 18 dps 4 s; vòng lửa còn lại 3 s, 8 / 12 / 16 dps với ai đứng trong | **Petrify** 1.2 / 1.4 / 1.6 s (choáng, có hình hóa đá riêng); Poison 3 stack | **Freeze** 1.0 / 1.2 / 1.4 s, sau đó sương lạnh 3 s làm chậm 40% |
| Cooldown | 60 / 52 / 45 s | 60 / 54 / 48 s | 60 / 54 / 48 s |
| Tổng R3 (1 mục tiêu) | ~425 | ~415 + khống chế 1.6 s | ~210 + khống chế 1.4 s + slow |
| VFX | Gom lửa vào thân 0.3 s → vòng lửa bùng nở đúng bán kính, các lớp lưỡi lửa xoáy, nhiều tàn lửa, chớp sáng, rung vừa → vòng lửa cháy 3 s → tàn lửa rơi, vết cháy | Ngóc đầu, mang phát sáng → 3 dòng nọc + sương độc phủ đúng hình quạt, giọt văng → mục tiêu phủ lớp đá xám có vết nứt và rêu độc → hết hiệu lực: đá nứt vỡ thành mảnh | Ký hiệu băng trên đất → 6–8 tinh thể nhiều mặt đâm lên theo vòng, sương trắng bùng, bông tuyết, mảnh vụn → tinh thể tan dần, sương còn lại |
| SFX | Tụ năng lượng → bùng nổ lửa trầm → cháy rực lặp ngắn → tàn lửa lách tách → tắt dần | Rít dài đặc trưng → phun nọc → bùng năng lượng → tiếng đá kết tinh khi hóa đá → đá vỡ khi kết thúc | Gió hú tụ → tinh thể đâm "krrrsh" → đóng băng "tink" → tan nhẹ |
| Mythical | **Phoenix Rebirth:** bán kính +20%, hồi cho cáo 15% máu tối đa trong 3 s, lửa vàng trắng | **Hydra's Wrath:** nón 100°, thêm Decay (−30% hồi máu và DEF, 5 s), 3 dòng nọc thành 3 đầu rắn | **Absolute Zero:** bán kính +25%, Freeze +0.5 s (vẫn ≤ 3 s), tinh thể to hơn |

| | **Otter — Tidal Surge** | **Pangolin — Earthen Bastion** | **Cheetah — Thunderstorm** |
|---|---|---|---|
| Concept | Triệu hồi con sóng lớn quét thẳng về phía trước, đẩy lùi mọi thứ; đồng thời hồi máu đồng đội | Dậm đất, vòng cột đá trồi lên quanh mình hất văng kẻ địch; pangolin và player được gia cố giáp | Gọi bão: sét đánh liên tục xuống kẻ địch trong vùng |
| Ngắm | Hướng (direction), sóng rộng 150, dài 480 | Quanh pet (selfArea) | Chọn điểm, tầm 380 |
| Phạm vi | Dải 150 × 480, xuyên | r 180 / 195 / 210 | r 200 |
| Sát thương | 50 / 75 / 100 + 50% ATK | 60 / 90 / 120 + 60% ATK | 5 / 6 / 7 tia, mỗi tia 28 / 34 / 40 + 20% ATK, rải trong 2 s lên các kẻ địch khác nhau nếu có |
| Hiệu ứng thêm | Đẩy lùi 160 / 190 / 220; khi phóng hồi cho player và otter 40 / 60 / 80 + 40% ATK (tầm 450) | Stun 0.8 / 1.0 / 1.2 s, đẩy ra 90; Fortify +12 / 16 / 20 DEF cho pangolin và player, 6 s | Mỗi tia Shock 0.3 s |
| Cooldown | 55 / 50 / 45 s | 55 / 50 / 45 s | 55 / 50 / 45 s |
| Tổng R3 (1 mục tiêu) | ~140 + hồi ~112 | ~205 + stun 1.2 s + giáp | ~550 nếu cả 7 tia trúng một mục tiêu; ~275 mỗi mục tiêu nếu có 2 |
| VFX | Nước dâng sau lưng otter → con sóng cuộn có bọt trắng lao đi (đúng dải hitbox), giọt văng; đồng đội được hồi có cột nước nhỏ + dấu cộng → vũng nước, gợn tan | Nứt đất toả tròn → vòng cột đá trồi lên đúng bán kính (cel shading + viền), bụi cuộn, mảnh văng, rung mạnh → cột đá chìm sau 3 s (**chỉ là hình, không có collision**) | Mây đen tối xoáy trên vùng (bóng tối trên đất) → từng tia sét phân nhánh lõi trắng giáng xuống, lóe sáng, nứt điện trên đất → hồ quang tắt dần |
| SFX | Sóng dâng ầm → sóng vỗ → nước rút; tiếng chuông nước khi hồi | Ầm đất trầm → đá trồi "grrrk" → đá rơi → bụi lắng | Sấm ì ầm tụ → mỗi tia một "crack" (biến thể, có cooldown) → sấm xa tắt |
| Mythical | **Ocean's Blessing:** thêm khiên 60 cho player, sóng rộng hơn | **World Breaker:** thêm vòng sốc thứ hai sau 1 s, 50% sát thương | **Thunder God:** thêm 3 tia, cheetah được Overcharge 4 s |

Ghi chú cân bằng:
- Cobra, Owl, Pangolin là khống chế diện rộng; Fox, Cheetah thiên sát thương; Otter thiên hỗ trợ.
- Không R nào bỏ qua DEF, khiên hay luật giảm khống chế cho boss.
- Cooldown R (45–60 s) dài gấp 7–12 lần Q.
- Toàn bộ số nằm trong `skills.json`, chỉnh không cần build lại.

### 6.4 Thay đổi code cần cho R (sau khi duyệt)
- **Dữ liệu:**
  - `pets.json`: điền id R: `inferno`, `petrifying_venom`, `glacial_bloom`, `tidal_surge`, `earthen_bastion`, `thunderstorm`.
  - `skills.json`: thêm 6 kỹ năng R.
  - `balance.json`: thay `rankLevels.R`.
- **Status:** `StatusType::Petrify` riêng (hard CC, chịu luật boss) — đã chốt ở §0.1, làm ở D2, hình và âm hoàn chỉnh ở D4.
- **SkillSystem — hành vi:**
  - Phần lớn ghép từ hành vi có sẵn:
    - Inferno = selfPulse + vùng đất tại chỗ;
    - Petrifying Venom = cone + petrify;
    - Glacial Bloom = trúng tức thời + vùng slow;
    - Tidal Surge = đạn xuyên rộng + đẩy lùi + hồi máu;
    - Earthen Bastion = selfPulse + stun + Fortify cho đồng đội.
  - Hành vi mới duy nhất: `strikeStorm` (Thunderstorm), một vùng có các đòn đánh hẹn giờ.
- **Gỡ chặn Mythical:** `Pet::CanUpgrade` bỏ `NeedsMythical`.
- **Hiển thị:**
  - Icon R (6 icon mới, cùng phong cách Vòng 3, khung vuông).
  - HUD và tooltip ghi mốc level.
  - Màn chọn pet.
- **Test:** thêm `ctest` cho mở khóa R theo level, không cần Mythical, rank 1–3 và cooldown. Thêm "cả 6 R đều thi triển được và gây hiệu ứng".

---

## 7. Phân cấp cường độ
| Mức | Hạt mỗi lần (High) | Thời gian đỉnh | Rung | Âm lượng tương đối |
|---|---|---|---|---|
| Basic | ≤ 12 | ≤ 0.25 s | Không | 0.35–0.45, cooldown 60 ms |
| Passive / status | ≤ 4 / tick | — | Không | 0.2, cooldown 300 ms |
| Q / E / F | 30–80 | 0.3–0.6 s | Chỉ chiêu nổ/chấn động | 0.6–0.8 |
| R | 120–250 | 0.6–1.2 s + aftermath | Có (vừa đến mạnh) | 0.9–1.0, ưu tiên cao nhất |

- Mức Low/Medium nhân số hạt với 0.35 / 0.65.
- Flash toàn màn hình không vượt 60 ms. Không lạm dụng bloom.

---

## 8. Nguồn âm thanh

Có 3 hướng, chọn ở §11 câu 6:
1. **Tổng hợp procedural nhiều lớp:**
   - Viết bằng code, nguyên bản 100%, không lo bản quyền.
   - Kỹ thuật: noise lọc băng tần, grain crackle, envelope, pitch sweep, layering.
   - Chất lượng có giới hạn: lửa, gió, nước, va đập ổn; tiếng rít rắn và sấm khó đạt mức chuyên nghiệp.
2. **Thư viện CC0 / royalty-free** (ví dụ Kenney.nl CC0, Sonniss GDC Game Audio Bundle):
   - Chất lượng thu âm thật.
   - Cần chủ dự án đồng ý tải về.
   - Sẽ ghi nguồn và giấy phép trong `assets/audio/CREDITS.md`.
3. **Kết hợp:** pipeline + âm procedural làm nền ngay; `AUDIO_ASSET_MANIFEST.md` liệt kê từng file cần (tên, độ dài, mô tả). File nào có trong `assets/audio/sfx/` sẽ tự thay âm procedural, không cần build lại.

**Giới hạn của Claude:** môi trường này **không nghe được âm thanh**. Mình chỉ kiểm tra được kỹ thuật:
- âm có phát hay không;
- clipping (đỉnh sóng) và độ dài;
- số âm đồng thời.

Chất lượng nghe phải do chủ dự án đánh giá. Animation cũng chỉ kiểm bằng ảnh tĩnh và chuỗi ảnh, nên sẽ ghi rõ phần nào chưa xem được chuyển động.

---

## 9. Thứ tự thực hiện
| Subphase | Nội dung | Kết thúc bằng |
|---|---|---|
| D1 ✅ | Audit + kế hoạch (tài liệu này) | Đã duyệt (§0) |
| D2 ✅ | Nền tảng VFX & Audio, Settings, VFX Lab, mở khóa R 10/25/40, Petrify (chi tiết §9.1) | Build + ctest + ảnh |
| D3 ✅ | Red Fox: Basic, Passive, Q, E, F, **R Inferno (Base, tụ lực 0.35 s)** + SFX. Chi tiết §9.2 | **Dừng, chờ duyệt** |
| D4 ✅ | Cobra (kèm Petrify). Chi tiết §9.3 | Đã duyệt (2026-11-28) |
| D5 | Owl → Otter → Pangolin → Cheetah, mỗi pet build + test riêng | Báo cáo từng pet |
| D6 ✅ | Đồng bộ animation/VFX/SFX với sự kiện gameplay, phạm vi hiển thị khớp hitbox, rank, tooltip | ✅ Build + test (§9.4) |
| D7 ✅ | QA: release + debug, ctest, FPS khi nhiều kỹ năng cùng lúc, âm chồng, regression, tài liệu | ✅ Đã duyệt, commit (§9.5) |

### 9.1 Kết quả D2 — VFX & Audio Foundation (2026-11-27)

**Gameplay (chỉ phần đã duyệt):**
- **R mở khóa ở Lv 10 / 25 / 40**, không còn điều kiện Mythical:
  - `balance.json → pets.rankLevels.R`, giá trị mặc định trong `Config.h`;
  - bỏ `UpgradeBlock::NeedsMythical`.
  - Pet chưa có kỹ năng R (cả 6 pet cho đến D3) hiện thông báo "Ultimate is not available yet". Tooltip, màn chọn pet và bảng TAB ghi mốc level mới.
- **Status `Petrify`:**
  - hard CC (không di chuyển, không hành động, không cast);
  - tối đa 3 s với mục tiêu thường; boss ngắn hơn 70% (luật hard CC có sẵn);
  - khóa dữ liệu `petrifyDuration` trong `skills.json` / `HitPayload`;
  - màu chấm trạng thái riêng; hình tạm (vỏ đá xám nứt, xuất hiện/tan dần). Hình hoàn chỉnh làm ở D4.
- Thêm khóa dữ liệu `chargeTime` (để R dùng ở D3).
- 13 test mới: R 10/25/40 không cần Mythical, rank 3 ở Lv 40, các luật Petrify.

**VFX v2** (`systems/EffectsSystem`, `render/VfxAtlas`, `render/VfxRenderer.cpp`):
- Hạt có:
  - sprite từ **atlas** (một texture);
  - blend alpha hoặc additive;
  - màu và alpha 3 mốc theo vòng đời; size cuối; pop-in easeOutBack;
  - trọng lực (âm = bay lên), drag, xoay; kéo giãn theo vận tốc; bán kính sinh;
  - cờ `essential` (vẫn hiện ở chất lượng Low).
- **Emitter:** `Emit` (burst) và `EmitRate` (liên tục, theo giây, không phụ thuộc FPS).
- **Decal mặt đất** có tuổi thọ (fade in/out). **Shockwave** dạng vòng giãn easeOutCubic, mỏng dần.
- **4 lớp vẽ:**
  - Ground (dưới mọi thứ);
  - Under (dưới pet, player, mục tiêu);
  - Over (trên họ);
  - Top (trên tán cây).
  - Mỗi lớp vẽ alpha trước, additive sau.
- **Atlas:**
  - soft glow, ring (procedural);
  - spark, star4, smoke, dust, debris, droplet (SVG trong `assets/svg/vfx/common/`, vẽ ở 2× rồi thu nhỏ).
  - Sprite theo nguyên tố sẽ thêm từ D3.
- Pool 3 000 hạt (trước là 700), tối đa 64 decal, 32 shockwave.
- `VFX Quality` nhân số hạt Low 0.35 / Medium 0.65 / High 1.0 / Ultra 1.3 (High+ bật lớp trang trí). **Không đổi gameplay.**
- Hiệu ứng cũ (`Burst/Ring/Cone/Bolt`) vẫn chạy như trước cho tới khi từng pet được làm lại.
- `systems/VfxLibrary`: nơi đặt preset theo kỹ năng. D2 có `FoundationDemo` để kiểm tra pipeline.

**Rung màn hình:**
- `CameraController::AddTrauma/RenderCamera`: trauma² × 12 px và 0.7°, nhiễu mượt.
- Chỉ dịch camera lúc **vẽ**; chuột, ngắm và gameplay dùng camera không rung.
- Settings Screen Shake On/Off + Intensity.

**Âm thanh** (`systems/AudioSystem`, `SfxSynth`, `SkillAudio`):
- **Sound bank theo tên:**
  - file `assets/audio/sfx/<nhóm>/<tên>[_n].wav|ogg` (biến thể);
  - nếu không có file thì dùng công thức tổng hợp.
- **Đa âm** bằng alias (2 alias mỗi biến thể).
- **Chống ồn:** tối đa 16 âm toàn cục với ưu tiên (cướp âm thấp nhất, cũ nhất); cooldown và giới hạn số âm theo tên.
- Volume và pitch ngẫu nhiên nhẹ, **âm lượng theo khoảng cách + pan**, **âm lặp** có fade in/out, **mute**.
- Master / SFX / Music volume.
- **Bộ tổng hợp mới** (`SfxSynth`, 44.1 kHz): tone có sweep và vibrato, noise qua bộ lọc state-variable có sweep, crackle, bubbles, echo, normalize.
- 3 âm nền tảng: `common/whoosh_soft`, `common/impact_heavy`, `common/charge_up`.
- `docs/AUDIO_ASSET_MANIFEST.md` quản lý nguồn và giấy phép. Chưa tải file CC0 nào; sẽ tải từ D3 cho âm lửa.

**Settings:**
- Bố cục 2 cột: General / Graphics / Audio. Thanh trượt kéo bằng chuột hoặc ←/→.
- Có hiệu lực ngay. **Lưu vào `saves/settings.json`** (ghi qua file tạm) khi đóng Settings và khi thoát game; nạp khi khởi động, kể cả chế độ fullscreen.

**VFX Lab** (`ELYMON.exe --vfx-lab [pet]`):
- Một lượt chơi riêng (không lưu gì): pet Lv 40 với mọi rank học được, đứng ở Training Ground, kỹ năng không có cooldown, pet tự hồi máu.
- Phím:

| Phím | Chức năng |
|---|---|
| `[` `]` | Đổi pet |
| Q/E/F/R | Thử kỹ năng |
| Chuột phải vào mục tiêu | Đòn đánh thường |
| V | Demo nền tảng tại con trỏ |
| T | Tốc độ 1× / 0.5× / 0.25× |
| P | Dừng hình |
| M | Tắt âm |
| H | Vẽ phạm vi thật của từng kỹ năng |

- Thanh trên hiện pet, tốc độ, chất lượng VFX, số hạt/sức chứa, số âm đang phát, FPS.
- Dạng Mythical không có (Phase 5).

**Chưa làm ở D2** (thuộc D3+):
- Ribbon trail cho đạn (làm cùng Fireball).
- Sprite theo nguyên tố, preset theo kỹ năng.
- Cơ chế tụ lực R (cần §0.2-3 được duyệt).
- Thay các lời gọi hiệu ứng cũ.
- Tải âm CC0.

### 9.2 Kết quả D3 — Red Fox (2026-11-27)

Quy tắc tụ lực R (§0.2-3) được chủ dự án duyệt ("oke, làm D3") và đã áp dụng.

**Gameplay mới (chỉ R):**
- `inferno` trong `skills.json`, Red Fox `"R": "inferno"`:
  - hành vi `nova`, ngắm `selfArea`, `chargeTime` 0.35 s;
  - bán kính 200 / 220 / 240, sát thương 80 / 120 / 160 + 80% ATK;
  - Inferno 10 / 14 / 18 dps trong 4 s;
  - đất cháy 3 s, 8 / 12 / 16 dps;
  - cooldown 60 / 52 / 45 s.
- **Tụ lực** (`SkillSystem::Cast/UpdateCharge/Execute`, `Pet::chargeSlot`):
  - cooldown bắt đầu ngay khi bắt đầu tụ; pet đứng yên (trạng thái Casting);
  - lệnh mới chờ sau khi R kích hoạt; Q/E/F bị từ chối ("charging its Ultimate");
  - hướng nhắm chốt lúc bắt đầu tụ;
  - bị hard CC → hủy, cooldown 2 s, thông báo "Ultimate was interrupted"; bị hạ gục → hủy, cooldown 0;
  - knockback không hủy.
- `HitPayload` thêm `infernoDps / infernoDuration` (status Inferno đã có từ Phase 3). Tooltip hiện "Inferno Damage".
- 9 test mới (tổng **209**): tụ rồi mới nổ, không sát thương trước 0.35 s, Q bị chặn khi đang tụ, mục tiêu dính Inferno + đất cháy, Freeze hủy với cooldown 2 s, hạ gục hủy với cooldown 0.

**VFX** (`systems/VfxLibrary.cpp`, `render/VfxRenderer.cpp`; sprite lửa `assets/svg/vfx/fire/`):
- Sprite lửa **đủ màu** (viền đỏ → thân cam → tim vàng → lõi vàng nhạt), **3 khung chập chờn** (flipbook), bông lửa 8 cánh, vết cháy.
- Theo nhóm "năng lượng": phẳng, không viền ink, glow additive có kiểm soát.

| Kỹ năng | Cast | Main / Travel | Impact / Aftermath | SFX (tổng hợp) |
|---|---|---|---|---|
| Flame Shot (Basic) | 3 lưỡi lửa ở miệng + glow | Cầu lửa nhỏ: lõi nhiều lớp, 4 lưỡi lửa liếm ra sau, đuôi glow, lửa bong ra | Bông lửa nhỏ + 4 lưỡi lửa + tàn lửa | `fire/flame_shot_cast`, `fire/flame_shot_hit` (nhỏ, cooldown 50–60 ms) |
| Burning Touch / Burn | — | Trên mục tiêu: 3 ngọn lửa sprite chập chờn (Inferno: 5 ngọn + glow) | Mỗi tick: 2 tàn lửa | `fire/burn_tick` (rất nhỏ, cooldown 0.3 s) |
| Fireball (Q) | Bông lửa ở miệng + lưỡi lửa + tàn lửa | Sao chổi: glow dưới, đuôi glow 10 điểm, 6 lưỡi lửa 2 lớp, lõi 4 tông + highlight; lửa, tàn và khói bong ra | Chớp 120 ms → bông lửa 8 cánh nở easeOutBack → vòng sốc → 14 lưỡi lửa + 16 tàn + 6 khói → vết cháy 1.6 s; rung vừa | `fire/fireball_cast`, `fire/fireball_explode` |
| Flame Wave (E) | — | 42 lưỡi lửa phun theo nón, dừng đúng tầm 220 (drag) và nở to dần; glow ấm trong nón; tàn lửa | Khói ở mép xa | `fire/flame_wave` |
| Blazing Dash (F) | Bông lửa + lưỡi lửa bật ngược | Vệt lửa bốc lên dọc đường lao + glow + tàn lửa; các mảng đất cháy có lửa nhỏ | Bông lửa + vòng sốc nhỏ; rung nhẹ | `fire/blazing_dash` |
| **Inferno (R)** | **Tụ lực:** vùng tác động hiện (đĩa + viền + vòng thu nhỏ dần), tàn lửa hút vào từ mép, lửa xoáy quanh cáo | **Phun trào:** chớp, bông lửa giữa, 2 vòng sốc, tường 30 ngọn lửa bốc lên dọc mép vùng thật, 22 ngọn bên trong, 40 tàn lửa, 10 khói, vết cháy lớn 4 s; rung mạnh | **Vòng cháy 3 s:** lửa đứng dọc mép và rải bên trong, đất nóng glow, tàn lửa; tắt dần | `fire/inferno_charge` → `fire/inferno_burst` + `fire/inferno_burn` (3.3 s, tự tắt dần); bị ngắt: `fire/fizzle` |

**SFX:**
- 11 công thức lửa riêng trong `SkillAudio.cpp`, mỗi công thức 2–3 biến thể. Các lớp: tiếng gầm (noise lọc thấp), lách tách (crackle), whoosh (băng tần quét), tiếng bùm (sine trầm), echo.
- Kỹ năng lửa không còn phát tiếng `Swing` chung.
- **Chưa tải file CC0 nào**:
  - Claude không nghe được âm, nên không thể chọn file nào hay hơn bản tổng hợp.
  - Đề xuất: chủ dự án nghe bản tổng hợp trong VFX Lab trước. Âm nào chưa đạt, mình sẽ tìm file CC0 thay đúng tên đó (tên và nguồn ghi trong `AUDIO_ASSET_MANIFEST.md`).

**Khác:**
- Icon R `inferno.svg` (vòng lửa 8 lưỡi quanh lõi trắng nóng, cùng phong cách bộ Red Fox).
- Ô R trên HUD, tooltip và Graphics Preview hiện Inferno.
- Cờ dev `--lab-cast <B|Q|E|F|R> N` (dùng kỹ năng vào hình nộm gần nhất ở frame N, để chụp ảnh).
- `EffectsSystem`: thêm `RandomUnit()` (RNG riêng cho hình ảnh) và hàng đợi `Sound` (âm đi kèm hiệu ứng, GameSession chuyển cho mixer).

**Ảnh** (`Claude outputs/d3/`):
- `fox_R_330.png` (tụ lực), `fox_R_352.png` (phun trào), `fox_R_380.png`;
- `crop_R_340/420/560.png` (tụ, vòng cháy);
- `crop_Q_340/365.png` (sao chổi, nổ), `crop_E_*.png`, `crop_F_*.png`, `crop_B_360.png`;
- `hud_fox_R.png`, `icons_fox.png`.

**Giới hạn / chưa xác minh:**
- Animation chỉ xem qua ảnh tĩnh nhiều thời điểm, chưa xem chuyển động liên tục.
- Âm thanh chưa ai nghe.
- Chạy 138–142 FPS khi dùng R trong VFX Lab, nhưng chưa thử nhiều pet cùng lúc (D7).
- Các pet khác vẫn dùng hiệu ứng cũ.

### 9.3 Kết quả D4 — Cobra (2026-11-28)

**Chủ dự án duyệt (2026-11-28):** "chiêu thức rất đẹp", "sound effect rất hay, hiệu ứng hóa đá cũng rất hay". Âm tổng hợp được giữ, không cần thay bằng CC0. Còn mở: số liệu Petrifying Venom (§0.2-2).

**Audit kỹ năng thật (từ `skills.json`, không đổi ở D4):**

| Ô | Kỹ năng | Hành vi | Sự kiện có hiệu ứng |
|---|---|---|---|
| Basic | Venom Shot | Đạn homing 560, r 9 | Phóng, bay, trúng |
| Passive | Toxic Touch | Đòn thường gây Poison 3 + 12% ATK, 4 s, tối đa 3 stack | Trạng thái trên mục tiêu, mỗi tick |
| Q | Poison Orb | Đạn 26–58 + 45% ATK, nổ r 70–90, Poison | Phóng, bay, nổ |
| E | Toxic Pool | Vùng r 100–140, 4 s, tick 8–16 dps + slow | Tạo vùng, mỗi frame trong vùng, kết thúc |
| F | Venom Curse | Mục tiêu gần con trỏ: 20–60 + 40% ATK, Decay (giảm hồi máu, giảm DEF) 5–7 s | Phóng tới mục tiêu, trạng thái Decay |
| R | **Petrifying Venom** (mới) | Xem dưới | Tụ lực, phun, Petrify vào/ra |

**Gameplay mới (chỉ R + hiệu ứng Petrify):**
- `petrifying_venom` trong `skills.json`, Cobra `"R": "petrifying_venom"`:
  - hành vi `cone` (dùng lại hành vi có sẵn), ngắm `cone`, `chargeTime` 0.35 s;
  - tầm 320 / 340 / 360, góc 80°;
  - sát thương 70 / 105 / 140 + 70% ATK;
  - Petrify 1.2 / 1.4 / 1.6 s; Poison 6 / 8 / 10 dps, 4 s, tối đa 3 stack;
  - cooldown 60 / 54 / 48 s.
  - Số liệu lấy từ bảng §6.3 (hướng đã duyệt). **Số cụ thể vẫn chờ chủ dự án chơi thử rồi duyệt** (§0.2-2).
- Tụ lực dùng đúng cơ chế và quy tắc hủy của Inferno (`SkillSystem::Cast/UpdateCharge`). Mở ở Lv 10 cho dạng Base, không cần Mythical.
- Không đổi số liệu Basic / Passive / Q / E / F (test kiểm tra Poison Orb giữ nguyên).

**Thay đổi kiến trúc (nhỏ, để D5 dùng lại):**
- `SkillSystem::HasOwnEffects`: Fire và Poison. `Execute` chọn preset theo nguyên tố (`fire` / `venom`); các pet khác vẫn dùng hiệu ứng cũ.
- Hiệu ứng tụ lực R chọn theo id kỹ năng: `vfx::UltimateChargeStart / UltimateCharge` + `vfx::ChargeArea` (tâm, hướng, bán kính, tầm, góc). `ChargeFizzle` có bản lửa và bản nọc.
- `ProjectileLook::PoisonOrb` mới (Q); `Venom` là đòn thường. Đạn nọc có lịch sử vị trí như đạn lửa.
- `VfxSpec::playOnce`: flipbook chạy một lần từ khung đầu trong suốt đời hạt (bọt: nhỏ → phồng → vỡ).
- **Âm lặp theo thời gian gameplay:** `EffectsSystem::SoundLoop(name, pos, seconds)` → `GameSession` gọi `AudioSystem::StartLoop` và tắt dần khi hết giờ (theo slow motion của VFX Lab; dừng khi đổi pet/chạy mới). `SfxSynth::MakeLoopable` (crossfade đuôi vào đầu) và `Tremolo` (rung biên độ cho tiếng rít).
- Petrify: `CombatSystem::ApplyHit` phát `vfx::PetrifyOn`; `UnitSystem` phát `vfx::PetrifyBreak` khi trạng thái hết (cờ `Unit::wasPetrified`, chỉ để kích hoạt hiệu ứng).
- Animation (chỉ hình): rắn đang tụ R ngóc đầu ra sau, đầu và mang to 12%, lưỡi thè nhanh; khi phun thì lao tới (cast lunge có sẵn). Red Fox không đổi.

**VFX** (`systems/VfxLibrary.cpp`, `render/VfxRenderer.cpp`; sprite `assets/svg/vfx/poison/*`, `assets/svg/vfx/stone/*`):
- Ngôn ngữ nguyên tố độc:
  - chất lỏng phẳng 3 tông xanh chanh (`#6FA82A` → `#A6E04A` → `#C8F070`), **viền tím đậm `#4E2488`** thay cho ink (tách khỏi nền cỏ, hợp màu Cobra), bọt tím, điểm sáng trắng;
  - sương độc dạng làn dẹt, 2 lớp: tím (thấp, Under) và xanh chanh (Over), alpha;
  - glow xanh chanh additive rất nhẹ. Không có hình tròn đơn giản làm hình chính.
- Đá Petrify thuộc nhóm vật rắn: cel shading + viền ink, ánh sáng trên-trái như đá môi trường.
- 14 sprite mới: giọt nọc, dòng nọc ×3 khung, bắn tóe, bọt ×3 khung (nhỏ / phồng / vỡ), sương, vũng nọc, mắt nguyền, vỏ đá, vết nứt, tinh thể.

| Kỹ năng | Cast | Main / Travel | Impact / Aftermath | SFX (tổng hợp) |
|---|---|---|---|---|
| Venom Shot (Basic) | 3 giọt phun + bắn tóe nhỏ ở miệng | Giọt nọc rung lắc (squash/stretch) + vệt giọt thu nhỏ, giọt rơi | Bắn tóe + 5 giọt + sương nhỏ + vết nọc 1 s | `poison/venom_shot_cast`, `poison/venom_hit` (nhỏ, cooldown 50–60 ms) |
| Toxic Touch / Poison | — | Bọt độc nổi lên, phồng, vỡ (2–4 bọt theo stack); giọt nọc dưới mục tiêu; glow ở 3 stack | Mỗi tick: bọt vỡ | `poison/poison_tick` (rất nhỏ, cooldown 0.3 s) |
| Poison Orb (Q) | Bắn tóe + 6 giọt + sương ở miệng | Cầu nọc sóng sánh, bọt tím nổi bên trong, giọt treo phía sau, vệt giọt, giọt rơi, sương | Glint 120 ms → bắn tóe nở → vòng nhầy xanh + tím → 12 giọt + 6 dòng nọc dừng ở mép vùng → sương tím + xanh → bọt → vũng nọc 2.4 s; rung nhẹ | `poison/poison_orb_cast`, `poison/poison_orb_burst` |
| Toxic Pool (E) | Bắn tóe + giọt + vòng tím ở điểm đổ | Vũng nọc nở easeOutBack đúng bán kính, mặt "thở", 2 gợn lan, bọt sủi/vỡ 16/s, sương bò sát đất | Sương + bọt cuối khi tan | `poison/toxic_pool_start` + `poison/toxic_pool_loop` (lặp đúng 4 s, tắt dần) |
| Venom Curse (F) | Dòng nọc chảy từ miệng tới mục tiêu + giọt văng | Mắt rắn khe dọc mở trên thân mục tiêu (pop-in), sương tím quấn | Suốt Decay: 3 làn sương tím xoay quanh + mắt nhỏ chớp định kỳ | `poison/venom_curse` |
| **Petrifying Venom (R)** | **Tụ lực:** Cobra ngóc đầu bành mang; quạt tác động hiện (tím, mép xanh chanh, cung thu về), giọt nọc bị hút từ cả quạt vào miệng, sương ở đầu | **Phun:** glint, 3 dòng nọc chính + dòng phụ, màn sương xanh, 30 giọt, 14 + 10 làn sương 2 lớp phủ đúng quạt, 9 bắn tóe dọc mép quạt thật, vết nọc; rung mạnh | Sương tan dần ~2 s | `poison/petrify_charge` + `poison/cobra_hiss` → `poison/petrify_spray`; bị ngắt: `poison/fizzle` |
| **Petrify** | Mảnh tinh thể + bụi đá + vòng sốc xám | Vỏ đá nhiều mặt nở easeOutBack (0.22 s), 4 tinh thể mọc lần lượt, rêu nọc; mục tiêu xám, hết lắc | 0.5 s cuối: vết nứt phát sáng nọc, đá rung mạnh dần → vỡ: 10 mảnh đá + 4 tinh thể + bụi, rung nhẹ | `poison/petrify_on`, `poison/petrify_break` |

**SFX:** 14 công thức trong `SkillAudio.cpp`, mỗi công thức 2–3 biến thể. Lớp riêng của Cobra: tiếng rít (noise dải cao + rung biên độ 22–30 Hz), nhầy (bọt trầm), splat (noise lọc thấp ngắn), sủi (noise lọc cao), đá (hạt khô dày + tiếng "tink" pha lê). Không dùng chung lớp nào với âm lửa. **Chưa tải CC0** (cùng lý do như D3).

**Công cụ:**
- VFX Lab: phím **X** hóa đá mục tiêu gần con trỏ 3 s (xem riêng Petrify).
- `--lab-cast` nhận nhiều phím (`QEFR`, `X` = hóa đá), `--lab-every N` lặp lại mỗi N frame (stress test).
- Chạy có `--shot`: cửa sổ mở **không lấy focus bàn phím**. Trước đó, phím gõ ở cửa sổ khác lọt vào game làm ảnh chụp có thêm chiêu ngẫu nhiên.
- Icon R `petrifying_venom.svg` (mang rắn bành có 2 đốm mắt, 3 tia nọc, cục đá) trong `tools/gen_skill_icons.py`. 25 icon cũ giữ nguyên từng byte.

**Kiểm tra:**
- 223 test đạt ở release và debug (thêm 14: dữ liệu R, khóa Lv 10, học ở dạng Base, tụ lực, không sát thương trước 0.35 s, trúng phía trước, Petrify 1.2 s, Poison, không di chuyển/hành động, Petrify hết, mục tiêu phía sau không bị trúng, số liệu Poison Orb giữ nguyên).
- Build 0 cảnh báo.
- Stress (Q+E+F+R mỗi 60 frame, không cooldown): Cobra 142 FPS / 551 hạt / 18 voice; Red Fox 140 FPS / 372 hạt.
- Red Fox: ảnh R và Q giống D3.

**Ảnh** (`Claude outputs/d4/`):
- `before_*.png` (trước D4);
- `R_318` (tụ lực), `R_352` (phun), `R_420` (sương + Petrify), `R_560` (vết nứt), `R_585` (đá vỡ);
- `Q_340/372/430`, `E_330/420/600`, `F_312/340/440`, `B_340/380/430`, `X_312/340/690`;
- `zoom_F_330` (mắt nguyền), `zoom_X_420` (vỏ đá), `zoom_E_520` (vũng);
- `icons_cobra.png`, `icon_R_cobra.png`, `stress_cobra_900.png`, `stress_fox_900.png`, `regress_fox_*.png`.

**Giới hạn / chưa xác minh:**
- Animation chỉ xem qua ảnh tĩnh nhiều thời điểm.
- Âm thanh chưa ai nghe; vòng lặp `toxic_pool_loop` có thể có khoảng hở rất ngắn (≤ 1 frame) mỗi 2.1 s vì raylib phát lại `Sound` khi hết (có crossfade trong buffer).
- Vũng Toxic Pool khá sáng và đặc trên nền cỏ; tùy bạn xem có cần trong hơn không.
- Các pet khác (Owl, Otter, Pangolin, Cheetah) vẫn dùng hiệu ứng cũ.

---

### 9.4 Kết quả D6 — Combat Synchronization (2026-11-29)

D5 do chủ dự án hoàn thành (commit `a633f3c`). D6 chỉ sửa lỗi đồng bộ; không đổi damage, cooldown, phạm vi, tiến trình hay recipe âm.

| # | Vấn đề phát hiện | Nguyên nhân | Cách sửa |
|---|---|---|---|
| 1 | Âm lặp (vũng độc, nền băng, đất cháy) chạy mãi khi mở menu/pause và còn nguyên ở Main Menu | Thời gian loop chỉ đếm khi gameplay chạy, mixer vẫn phát | `AudioSystem::SetWorldPaused/StopWorld`, `GameSession::SilenceWorld` |
| 2 | Cap 16 voice không đúng (16 one-shot + 8 loop = 24); loop có thể bị giành voice khi vừa hết một vòng | Cap không tính loop; `PickVoice` không biết voice của loop | Cap chung 16, loop giữ voice |
| 3 | Nhiều đỉnh lớn cùng lúc có thể cắt cứng (clipping) | Mix cộng thẳng float | Soft limiter trên mix đầu ra |
| 4 | Petrify: R trúng nhóm phát âm hóa đá chồng nhiều lần, làm mới trạng thái phát lại | Cue không có khoảng cách tối thiểu, không kiểm tra trạng thái cũ | Chỉ phát khi đá mới hình thành, gộp 80 ms |
| 5 | Đi vào/ra tầm passive Pangolin/Cheetah phát âm "giáp vỡ"/"xả điện"; Earth Armor tạo hiệu ứng trên player hai lần | `GameSession` gộp buff passive với buff kỹ năng | Chỉ theo khiên của kỹ năng; passive im lặng |
| 6 | Resize/fullscreen trong Settings khi đang pause làm khung hình lệch; rung camera vẫn chạy dưới menu | Camera chỉ cập nhật khi gameplay chạy | Cập nhật camera dt=0, đóng băng rung |
| 7 | Chỉ Owl/Pangolin/Cobra có tư thế tụ lực; Fox/Otter/Cheetah lao tới rồi lao lại; cánh cú giật khi phát; mắt mở lại giữa lúc tụ | Pose đọc thẳng `chargeRemaining`, `castAnim` bắt đầu khi tụ | `PetAnimState::windup` mượt cho mọi pet, giữ lunge đến lúc phát, mắt Focus khi tụ |
| 8 | Spring animation của pet cũ/ trước khi KO còn sót lại | State không reset khi đổi pet / hồi sinh | Reset khi đổi loài, đồng hồ quay lại hoặc ngắt quãng dài |
| 9 | KO giữa lúc cast: hồi sinh vẫn kẹt Casting trong giây lát, còn giữ lệnh đứng tại chỗ | `KnockOut/Revive` không xóa `castTimer`, pose, `holdPosition` | Xóa khi KO/hồi sinh |
| 10 | Bão sét chớp tắt lúc kích hoạt (vùng tụ lực sáng rồi fade-in lại) | Zone fade-in từ 0 | Bão giữ độ sáng khi chuyển từ telegraph |
| 11 | Đá trồi của Earthen Rupture xuất hiện sau sát thương/choáng tới 0.54 s | `popIn` 0.22–0.36 | 0.08–0.16 (khoảng 0.12–0.24 s) |
| 12 | Đạn đánh thường Fox/Cobra biến mất không hiệu ứng khi mục tiêu đã chết | Chỉ Ice/Water/Earth có hiệu ứng hết tầm | Thêm hiệu ứng tắt như khi trúng |
| 13 | Thunder Dash không có hiệu ứng điểm đến | Chỉ Blazing Dash có | Lóe điện nhỏ (chỉ hình) |
| 14 | HUD không thể hiện đang tụ lực | Không có trạng thái casting | Ô R sáng + quét tiến độ, Q/E/F mờ, tooltip "Charging..." |
| 15 | Tooltip thiếu thời gian tụ; Thunder Dash ghi "shocking" dù không gây Shock; Starter Select ghi R màu đỏ như bị khóa và cắt chữ mô tả | Dữ liệu hiển thị cũ | Thêm Charge Time; sửa câu chữ; màu vàng; giãn hàng, thêm "..." |

**Kiểm chứng:**
- Build Release + Debug 0 cảnh báo; **629 checks, 0 failures** ở cả hai (thêm 48: cả 6 R học ở Base Lv10, tụ 0.35 s, hủy do hard CC/KO, hồi sinh, lượt mới sạch; Petrify cue; limiter).
- Mixer thử trên thiết bị âm thật ở volume 0: pause/resume/stop, tối đa 8 loop, đỉnh 16 voice.
- VFX Lab Ultra, B+Q+E+F+R mỗi 90 frame, 880 frame/pet: 139.6–141.6 FPS, p95 7.5–7.7 ms; hạt đỉnh 105–1164/3000; voice ≤ 16.
- Ảnh `Claude outputs/d6/`: tụ lực, HUD, tooltip, Starter Select, R ở Low, stress.

**Âm lượng (đo offline, RMS cửa sổ 50 ms × volume cue):** đánh thường 0.05–0.10, Q/E/F 0.11–0.37, R 0.11–0.39, trạng thái 0.02–0.29. Không đổi mức nào; `fire/fireball_explode` và `poison/petrify_on` là hai mức nổi nhất nhóm.

**Giới hạn:**
- Không nghe được âm và không xem animation chuyển động liên tục; pause audio trong game chưa nghe trực tiếp.
- Slow motion của VFX Lab không làm chậm âm; thanh SFX Volume áp dụng cho one-shot kế tiếp (loop và Master đổi ngay).
- Chưa có nhạc nền nên Music Volume chưa tác động gì.
- Player chưa chết và pet chưa bị quái đánh (Phase 4): KO/hủy chỉ kiểm bằng test.
- (D7) Giới hạn "SFX Volume chỉ áp dụng cho one-shot kế tiếp" đã sửa: âm đang phát/tạm dừng đổi ngay.

### 9.5 Kết quả D7 — Final QA & Optimization (2026-11-29)

Chủ dự án duyệt và yêu cầu commit (cùng D6). Báo cáo đầy đủ: [D7_QA_REPORT.md](D7_QA_REPORT.md); số đo: [PERFORMANCE_BENCHMARK.md](PERFORMANCE_BENCHMARK.md).

- Hiệu năng: capped 140–144 FPS mọi kịch bản A–F của cả 6 pet; uncapped 815–1109 FPS (0,9–1,2 ms/frame); update gameplay ≤ 0,017 ms; pool particle không thiếu (đỉnh 1 962 / 3 000); voice chạm đúng trần 16. Không tối ưu renderer/particle vì không có nút cổ chai.
- Tối ưu: tổng hợp âm đa luồng, thời gian bank 643 → ~354 ms, giống từng sample.
- Lỗi đã sửa: thu nhỏ cửa sổ làm game đứng còn âm lặp vẫn kêu; SFX Volume với âm đang phát/tạm dừng; voice tạm dừng bị giành; lượt chụp/đo ghi đè Settings; chú thích Gallery.
- Kiểm thử: 719 checks/bản; UBSan + assertions sạch (test + game 6 pet + menu); phiên dài 750 s không tăng RAM.
- Còn mở (chủ dự án quyết): Poison của Cobra R 1 stack hay 3 stack; dừng game khi mất focus (alt-tab); số cân bằng R đã duyệt ở D4/D5 là bản chơi thử.

---

## 10. Hiệu năng
- Pool cố định (khoảng 3 000 hạt, khoảng 64 emitter, khoảng 48 decal). Không cấp phát mỗi frame.
- Atlas VFX: một texture, vẽ theo lô; số lần đổi blend mỗi frame ≤ 6.
- Cull theo viewport. Mọi chuyển động theo `dt`.
- Âm thanh: nạp một lần, dùng alias để phát chồng, tối đa 16 voice.
- Mục tiêu đo trong VFX Lab: 6 R + 20 đòn thường cùng lúc vẫn ≥ 60 FPS khi cắm sạc.

---

## 11. Câu hỏi D1 (đã được trả lời, xem §0)
1. **Mốc mở khóa R:** phương án A (15/30/45, đề xuất), B (20/30/40), C (10/25/40) hay mốc khác?
2. **Bảng Ultimate §6.3:** duyệt cả 6 hay chỉnh tên, số liệu, cơ chế nào? Đặc biệt:
   - Thunderstorm dồn sát thương lên một mục tiêu;
   - Tidal Surge vừa đẩy vừa hồi.
3. **Cường hóa Mythical của R:** (a) chờ Phase 5, hay (b) bật ngay khi pet đạt nhãn Mythical (Lv 40)?
4. **Hóa đá:** thêm status mới `Petrify` (đề xuất; tách riêng hình và âm) hay dùng lại Shock (choáng) với hình đá?
5. **Phong cách VFX §3:** đồng ý hướng hai nhóm (năng lượng/chất lỏng không viền ink + glow; vật rắn có viền ink)? Nếu đồng ý, `ART_DIRECTION.md` §9c sẽ được sửa theo.
6. **Âm thanh §8:** (1) procedural, (2) tải thư viện CC0 (cần bạn cho phép tải), hay (3) kết hợp + manifest?
7. **Cast windup cho R:** cho phép R có thời gian tụ 0.3–0.4 s trước khi gây sát thương (thay đổi gameplay nhỏ, chỉ với R), hay sát thương ngay khi bấm và phần tụ chỉ là hình?
8. **Settings mới:** đồng ý thêm "VFX Quality", "Screen Shake", "Master / SFX / Music Volume"?
