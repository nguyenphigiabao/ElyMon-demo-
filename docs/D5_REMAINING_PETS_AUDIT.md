# D5 — Kiểm kê và kết quả D5-A (2026-11-28)

**Chốt review 2026-11-28:** chủ dự án xác nhận âm Basic/F mới đạt ("Oke perfect r") và yêu cầu commit. Q/E/R Ice và R Fox đã được duyệt ở các lượt trước. D5-A được duyệt để ghi Git; không mở D5-B/C/D/D6/D7. Release/Debug:343 checks/bản,0 failures. Các dòng chờ review/chưa commit bên dưới giữ lịch sử từng lượt.

Phạm vi theo text D5 chủ dự án gửi: kiểm kê cả bốn pet, triển khai **Snowy Owl trước**, dừng để duyệt trước Otter. Không bắt đầu D6/D7. Đối chiếu source tại `a742d55`, tiếp tục branch `phase-3.5h-d-complete-skill-vfx-sfx`.

**Mới nhất:** chủ dự án đã nghe và duyệt Q/E/R Ice ở §6, yêu cầu đổi tiếp F và
đánh thường sang tiếng băng nứt. **§7 là revision mới nhất**; gameplay vẫn ở §5.
§2–4 giữ kết quả lượt D5-A ban đầu để tra lịch sử.

## 1. Kiểm kê trước triển khai

| Thứ tự | Pet / hệ | Basic / Passive | Q / E / F | R trong D1 và trạng thái |
|---|---|---|---|---|
| D5-A | Snowy Owl / Ice | Frost Feather (đạn homing), Chilling Touch (slow 25%, 1.5s) | Ice Shard (xuyên + slow), Frost Wind (quạt + knockback + slow), Frozen Field (vùng tick + slow, Freeze khi kết thúc) | Glacial Bloom: **chủ dự án duyệt concept và số liệu trong chat ngày 2026-11-28**, đã triển khai, chờ duyệt chất lượng |
| D5-B | Otter / Water | Water Bubble (homing), Healing Spring (hồi HP player ở gần) | Aqua Shot (đẩy mục tiêu đầu), Healing Wave (hồi player/pet), Bubble Shield (khiên player/pet) | Tidal Surge: sóng xuyên + knockback + hồi; **chưa duyệt/chưa triển khai** |
| D5-C | Pangolin / Earth | Stone Toss (homing), Stone Scales (DEF player ở gần) | Boulder Shot (đá + knockback), Earth Armor (khiên/DEF pet), Seismic Pulse (vùng damage + stun) | Earthen Bastion: cột đá + stun/knockback + Fortify; **chưa duyệt/chưa triển khai** |
| D5-D | Cheetah / Lightning | Electric Claw (melee), Lightning Speed (haste player ở gần) | Thunder Dash (dash gây damage), Chain Lightning (nhảy mục tiêu + Shock), Overcharge (AS/MS pet) | Thunderstorm: chuỗi sét hẹn giờ + Shock; **chưa duyệt/chưa triển khai** |

Lưu ý: Thunder Dash có mô tả "shocking" nhưng JSON hiện không có `stunDuration`; D5 chưa tự thêm status. Số liệu và chức năng cũ giữ nguyên.

| Pet | VFX/SFX trước D5 | Asset/hướng thiết kế theo ảnh người dùng | Âm cần có |
|---|---|---|---|
| Owl | Lông/mũi băng vẽ đơn giản; quạt tô màu; vòng tròn + tia thẳng cho F; QEF Swing, basic chưa có âm riêng | Ảnh #1: tinh thể xanh teal, mặt sáng/tối rõ, rìa sắc, lõi trắng, vỡ mảnh và sương lạnh. Lông, mũi băng, cụm tinh thể, sương, gió, snowflake, mặt băng, vỏ đóng băng, icon R | Lông lướt, kết tinh, nứt/vỡ, gió lạnh, nền frost, buildup/eruption/thaw |
| Otter | Bubble tròn, ring hồi/khiên, Swing | Ảnh #2: sóng cuộn mềm nhiều lớp, bọt trắng, stream, splash, giọt; khiên dạng màng nước | Bubble pop, nước chảy, splash, hồi, khiên, sóng dâng/vỗ/rút |
| Pangolin | Đá dùng sprite prop, burst vuông/ring, Swing | Ảnh #4: chuyển ý tưởng cột đá trồi theo vòng sang **2D cartoon**, đá nhiều mặt, khe nứt, bụi; không đưa 3D vào game | Đá va/trượt, nứt, trồi, rumble, debris, armor |
| Cheetah | Cone/Bolt đa đoạn + chấm sáng, Swing | Ảnh #3: hồ quang zigzag phân nhánh, lõi trắng, viền xanh, flash ngắn. Cần giữ icon Lightning đã duyệt hoặc xin thay nếu đổi palette toàn bộ | Claw zap, dash crack, chain zap biến thể, điện nền, sấm/strike |

Tất cả dùng lại `EffectsSystem`, `VfxAtlas`, `WorldRenderer`, `AudioSystem`, `SfxSynth`, Skill/Combat/Unit hooks và VFX Lab. Không tạo engine hoặc hệ thống preview riêng. Chuẩn D3/D4: hình chính nhiều lớp, cast/travel/impact/aftermath, emitter theo dt, atlas cache, audio priority/cooldown/variation, charge thật.

## 2. D5-A ban đầu đã triển khai (trước revision §5)

- **Basic:** lông băng có sống và các mặt, echo ngắn, mảnh nhỏ, cast/hit riêng; homing và damage không đổi.
- **Passive:** frost bám mục tiêu Chill, snowflake nhỏ và âm nhẹ lúc mới áp dụng; không phát lại mỗi tick. Cờ `Unit::iceChillVisual` chỉ cho trình bày, tách Slow của Cobra khỏi hình băng.
- **Q:** mũi tinh thể sắc, mặt tối/sáng, trail băng, hit shatter trên từng mục tiêu xuyên; vỡ khi chạm vật cản/hết tầm. Giữ nguyên piercing, speed, hitbox và số liệu.
- **E:** 15 dải gió theo ba lớp phủ hình quạt thực tại thời điểm hit; mảnh băng nhỏ, âm gió + tiếng nứt. Không dời thời điểm damage theo animation.
- **F:** mặt băng chia mảng, các cụm tinh thể thấp quanh mép, sương; kết thúc vỡ và đóng băng đúng các mục tiêu còn trong vùng. Không đổi tickDamage/duration/endFreeze.
- **R:** đánh dấu điểm → Owl dang cánh, tụ 0.35s → 8 cánh tinh thể ngoài + 6 cánh trong bung lên, mảnh văng/lõi sáng → tinh thể tan và sương → tan hết. Vỏ Freeze riêng phủ mục tiêu, có onset/break SFX. Icon R mới cùng chủ đề hoa băng.
- **13 recipe âm Ice** nguyên bản, 3 biến thể mỗi âm trừ frost bed có 2: 38 buffer tổng hợp lúc khởi động. Không dùng beep đơn làm âm chính. Chưa nghe đánh giá trực tiếp.
- **10 SVG VFX** tại `assets/svg/vfx/ice/`, generator `tools/gen_ice_vfx.py`; icon sinh qua `tools/gen_skill_icons.py`. Không thay pet SVG hoặc các icon cũ.

### Gameplay Glacial Bloom đã duyệt

| Tham số | Rank 1 / 2 / 3 |
|---|---|
| Học bằng Skill Point | Lv10 / Lv25 / Lv40 |
| Tụ lực / tầm chọn điểm | 0.35s / 420 |
| Bán kính | 150 / 165 / 180 |
| Damage | 70 / 100 / 130 + 60% ATK |
| Freeze | 1 / 1.2 / 1.4s (luật boss/cap hiện có) |
| Sương | 3s sau pha tinh thể, Slow 40%, không damage thêm |
| Cooldown | 60 / 54 / 48s |

Điểm R được clamp **lúc bắt đầu tụ** và giữ trong world space khi pet bị đẩy. Dùng `nova` với nhánh riêng cho `glacial_bloom`, `GroundZone.visual=3`, `mistDelay` bằng thời lượng pha tinh thể; tổng vòng đời zone = freezeDuration + 3s. Sương tick 0.5s, refresh Chill 0.6s theo cơ chế zone hiện có (Chill có thể còn tối đa 0.6s sau tick cuối). Tụ bị Freeze/Shock/Petrify/Silence hủy, cooldown2s; KO hủy cooldown0; không có Mythical enhancement.

## 3. Preview và kiểm thử D5-A ban đầu (trước revision §5)

```powershell
.\build\release\ELYMON.exe --vfx-lab snowy_owl --lab-clean
```

Q/E/F/R cast; chuột phải chọn mục tiêu cho Basic/Passive; **J** phát lại kỹ năng vừa chọn lên dummy gần nhất; **Y** thử Freeze; **X** Petrify; **T** 1x/0.5x/0.25x; **P** pause; **M** mute; **H** hiện phạm vi; `[`/`]` đổi pet. Lab dùng point budget thật, không tự max mọi QEF. Nhãn Mythical trong HUD ở Lv40 là hành vi cũ; model vẫn Base, chưa có tiến hóa/enhancement.

Cờ mới: `--lab-speed 0|1|2`, `--lab-quality 0..3` (không lưu đè Settings), `--lab-clean`, `--lab-profile`. Cờ cũ `--lab-cast BQEFR 150 --lab-every 45` stress nhiều đòn; không đảm bảo mỗi lần lặp đều cast R vì có thể đang tụ.

- Release và Debug build thành công; CTest mỗi bản **276 checks, 0 failures**. Có test mới cho ba rank R, điểm học, cooldown khi upgrade, clamp/khóa tâm khi bị đẩy, không damage trước tụ, phạm vi, damage đúng một lần, Freeze, sương không damage và hết hạn, hủy bởi bốn CC/KO, F freeze cuối, Basic/Passive/Q giữ cơ chế, Poison Slow không dùng VFX Ice. Test Fox/Cobra cũ vẫn chạy.
- Đã chụp và xem Basic, Q, E, F và R trong game; có bằng chứng trong `Claude outputs/d5a/` (ignored). Không coi screenshot là đã duyệt cảm giác animation.
- Đã xem thêm R ở Low (hình chính còn đầy đủ), pha sương sau nổ, tooltip R rank3 (đọc đủ thông số), Inferno của Fox, Petrifying Venom và Petrify của Cobra. File: `glacial_bloom.png`, `owl_low.png`, `owl_mist.png`, `r_tooltip.png`, `regression_fox.png`, `regression_cobra_r.png`, `regression_cobra.png`. So sánh JSON bằng script xác nhận toàn bộ 32 skill records trước D5 giữ nguyên; chỉ thêm Glacial Bloom.
- Stress Release Ultra: 930 frame sau warm-up, mean **7.05ms / 141.9 FPS**, p95 **7.51ms**, max **9.48ms**, peak **421/3000 particles**, **22 voices**. Voice tổng gồm one-shot và loop (cap cũ 16+8), không tuyên bố cap tổng16. Đây là số đo máy hiện tại, không phải bảo đảm mọi máy hoặc kiểm thử D7.
- Asset bake một lần; atlas mới 976×816, 37 sprites. Âm nạp 41 tên, gồm 13 Ice, chưa có file CC0.
- Âm CC0: đã xác minh nguồn [Kenney Impact Sounds](https://kenney.nl/assets/impact-sounds) ghi CC0. Link ZIP cũ trả HTML; endpoint tải mới trả `forbidden`. Không đưa nội dung lỗi vào assets. Danh sách còn thiếu trong AUDIO_ASSET_MANIFEST.

## 4. Trạng thái bàn giao D5-A ban đầu (trước revision §5)

**D5-A đã có bản triển khai để chủ dự án kiểm tra hình/animation/SFX; chưa được duyệt chất lượng.** Chưa commit, merge hoặc push. D5-B/C/D chưa triển khai. Chờ duyệt Owl trước khi tiếp tục; R ba pet còn lại vẫn cần duyệt riêng. Save/load tiến trình chưa có trong dự án, không thêm trong D5-A.

Module mới: `IceVfx.cpp`, `IceRenderer.cpp`, `IceAudio.cpp`; module nối sự kiện: SkillSystem, CombatSystem, UnitSystem, EffectsSystem/VfxLibrary, SkillAudio, CombatRenderer/PetRenderer/VfxRenderer, Game/GameSession/main, headers tương ứng. Các file preset Fire/Poison chỉ thêm dispatch Ice, không thay thiết kế cũ.

## 5. Revision theo phản hồi chủ dự án — 2026-11-28

Chủ dự án đánh giá VFX Owl đẹp, mảnh và sắc; yêu cầu bổ sung âm Basic/Q/E bị mất,
R có tiếng băng vỡ mạnh/lách cách lúc Freeze, R bung quanh cú với phạm vi lớn hơn.
Đồng thời yêu cầu Fox R thành cầu lửa lớn bay thẳng tới đối thủ rồi nổ, đốt địch,
đất và vật cản khoảng7s; giao agent chọn bán kính nổ. Những thay đổi dưới đây nằm
trong yêu cầu này, không mở D5-B/C/D/D6/D7.

### Cơ chế hiện tại

| Tham số | Glacial Bloom | Inferno |
|---|---|---|
| Nhắm / phát | Tự tâm pet, bung tinh thể quanh Owl | Cầu lửa bay thẳng, hướng khóa từ đầu tụ |
| Tụ | 0.35s, tâm theo pet khi bị đẩy | 0.35s, đạn phát từ vị trí pet sau tụ |
| Tầm / tốc độ / bán kính đạn | Không chọn điểm xa | 620 / 520 / 28 |
| Bán kính rank1/2/3 | 180 / 200 / 220 | Nổ170 / 190 / 210 |
| Damage tức thời | 70 / 100 / 130 +60%ATK (giữ cũ) | 80 / 120 / 160 +80%ATK (giữ cũ) |
| Trạng thái | Freeze1 / 1.2 / 1.4s; sương3s Slow40% | Inferno7s, DPS10 / 14 / 18 |
| Vùng còn lại | Sương không damage, cố định tại nơi bung | Đất cháy7s từ lúc nổ, DPS8 / 12 / 16, tick0.5s |
| Cooldown | 60 / 54 / 48s (giữ cũ) | 60 / 52 / 45s (giữ cũ) |

Inferno nổ khi chạm mục tiêu/vật cản đầu tiên hoặc hết tầm. Va chạm quét theo đoạn
di chuyển xử lý bước thời gian dài, không xuyên qua thân cây/địch vì bỏ qua frame.
Vùng cháy `visual=4` giữ danh sách props bị bắt lửa (cây, gỗ, đá, bụi), renderer
vẽ lửa bằng sprite Fire đã có. Đây là **hiệu ứng cháy trên vật cản**, không phá
vật cản, không cộng tài nguyên hoặc thay respawn. Mục tiêu vào vùng sau vụ nổ nhận
Inferno refresh0.6s; địch trúng vụ nổ ban đầu nhận7s. Đuôi status/hạt/âm có fade ngắn
sau tick cuối; vùng gây sát thương và lửa gắn props hết khi zone hết hạn.

Giữ quy tắc học R10/25/40, điểm học, charge/hủy, công thức giáp, dữ liệu
Basic/Passive/Q/E/F. Thông số phạm vi mới để chủ dự án chơi thử, chưa chốt balance.

### Sửa âm và hình

- Nguyên nhân mất tiếng: bộ lọc cuối Ice8500Hz mất ổn định, mẫu tràn thànhNaN;
  Normalize sau đó làm hỏng tín hiệu. Probe tái hiện37177 mẫu lỗi trong37485 mẫu
  âm E; đổi riêng cutoff Ice thành5500Hz cho0 mẫu lỗi. Không đổi filter chung.
- Tăng độ nghe rõ cast Basic/Q; E giữ âm gió riêng sau khi tín hiệu được sửa.
  R có tiếng vỡ đầu nặng, chín nhát nứt phiến băng dồn nhau, cộng hưởng tinh thể
  và vụn lách cách. Freeze có tiếng nứt/kết tinh rời; giảm nền frost của R.
- VFX Owl giữ chất liệu đã được khen, chuyển hai vành tinh thể quanh pet, tâm
  thoáng. Lab đặt Owl gần dummy hơn để thử R tự tâm ngay khi mở.
- Fox R có cầu lửa/đuôi/cung lửa xoay, icon R mới, vụ nổ dùng VFX Fire đã duyệt.
  Thêm âm phóng và loop đất cháy7s; giữ các chiêu Fox khác và Cobra.

### Kiểm chứng revision

- Release + Debug build đạt; CTest mỗi bản **328 checks, 0 failures**.
  Kiểm tra38 biến thể Ice hữu hạn/có năng lượng/không clipping; ba rank Owl tự tâm
  kể cả pet đổi vị trí khi tụ; Fox không damage lúc charge hoặc đang bay, nổ đúng
  tiếp xúc đầu, hết tầm, chống xuyên trong frame dài, bắt lửa props và hết zone7s.
- Bank trong game nạp43 tên âm; xuất13 WAV mẫu tại `Claude outputs/d5a-revision/`.
  Các mẫu có RMS0.0636–0.1782, khôngNaN. **Đây là kiểm tra tín hiệu, chưa phải
  xác nhận nghe chất lượng**; chủ dự án cần nghe bản R/Freeze mới trong game.
- Đã mở xem `owl_self_r.png` (hai dummy đóng băng), `fox_flight.png`,
  `fox_impact.png`, `fox_props.png` (gỗ/bụi có lửa), `fox_ground_late.png`.
  Icon R cáo mới hiển thị đúng trong HUD. Thư mục ảnh như trên, git-ignored.
- `fox_expired.png` bị menu Crafting che và tạm dừng do input trong lúc preview;
  không dùng ảnh này hoặc profile đi kèm để chứng minh hết hạn/hiệu năng.
  Hết hạn7s có test tự động; chưa có benchmark revision đủ kiểm soát hoặc QA D7.

### File và cách thử

File gameplay: `data/skills.json`, `Pet.h`, `SkillSystem.cpp`, `CombatSystem.h/.cpp`.
Âm: `IceAudio.cpp`, `IceVfx.cpp`, `SkillAudio.h/.cpp`. Hình:
`IceRenderer.cpp`, `VfxRenderer.cpp`, `CombatRenderer.cpp`, `WorldRenderer.h/.cpp`,
**`InfernoRenderer.cpp` mới**, `VfxLibrary.h/.cpp`, `assets/svg/icons/skills/inferno.svg`.
Preview: `Game.cpp`, chú thích flags ở `Game.h`/`main.cpp`; tests: `test_main.cpp`.
Tài liệu liên quan đã cập nhật cùng lượt. Không sinh lại các icon cũ.

```powershell
.\build\release\ELYMON.exe --vfx-lab snowy_owl --lab-clean
.\build\release\ELYMON.exe --vfx-lab red_fox --lab-clean
```

Trong Lab: Q/E/F/R; chuột phải cho Basic; J phát lại vào dummy gần nhất; M mute.
Tự động thử R vào vật cản gần nhất: `--lab-cast O 300`. Ba R còn lại vẫn chưa
triển khai. Dừng để chủ dự án chơi/nghe review bản chỉnh này; **chưa commit/merge/push**.

## 6. Revision Q/E/R Ice và cọc băng sát viền — 2026-11-28

### Phản hồi và giới hạn tham chiếu

Chủ dự án chưa hài lòng âm Q/E/R (nghe như piano), yêu cầu tiếng băng nứt/vỡ theo
[video1](https://www.youtube.com/watch?v=2nzpQA6yeXc) và
[video2](https://www.youtube.com/watch?v=Xt-vprYxIm4); F Owl đã đạt, R Fox mới đã đạt.
Ảnh gửi kèm chỉ rõ khoảng trống giữa hoa băng và vòng phạm vi R.

Công cụ web không tải được hai video; tìm theo ID cũng không có kết quả.
**Chưa nghe được âm tham chiếu, không xác nhận bản mới giống hai video.** Bản sửa
dưới đây dựa trên mô tả băng nứt/vỡ và phản hồi về tiếng đàn. Không tải/rip hoặc
đưa audio từ YouTube vào game. Cần đoạn âm thanh tham chiếu trực tiếp để đối chiếu
tiếp; chất lượng nghe của bản này vẫn chờ chủ dự án review.

### Thay đổi

- Q cast/hit, E, R charge/eruption bỏ lớp Crystal/Tone có nốt ngân và chuỗi cao độ.
  Phối lại bằng xung noise ngắn: nứt khô, vỡ phiến, va chạm vụn rời với thời điểm,
  độ sáng, độ dài bất quy tắc. E giữ luồng gió ngắn nhưng có vụn băng nghiền;
  R gồm ba đợt vỡ lớn, nền trầm không cao độ rõ và mảnh rơi thưa dần.
- Ba tên âm mới `ice/fracture_chill`, `ice/fracture_freeze`, `ice/fracture_thaw`
  dành Q/E/R. Cờ `HitPayload::brittleIceSound`, `Unit::brittleFreezeSound` chỉ chọn
  âm status, không đổi status/damage/timing. R hủy/tan/sương dùng âm vụn mới.
  F và Basic giữ bank cũ; không thay âm chung khiến F đổi ngoài ý muốn.
- R thêm vành24 cọc băng nhiều mặt, đầu nhọn kết thúc tại `radius - 1px` (viền nét
  phủ gần tới radius), bung trong0.17s, tan cùng pha tinh thể. Vành mới có ở cả
  Low; F không dùng vành này. Giữ nguyên bán kính180/200/220 và mọi gameplay.
- Không sửa Red Fox. Hash dữ liệu skills/pets, file âm Fire, preset Fire/Poison,
  renderer/icon Inferno và VfxRenderer đều giống trước lượt này.

### Kiểm chứng và file

- Build Release/Debug đạt; CTest mỗi bản **343 checks, 0 failures**.
- Ice có16 recipes/47 biến thể. Test dùng seed đúng như bank trong game, kiểm
  hữu hạn, peak<=0.96 và RMS>=0.015. Test sự kiện thật Q/E/R nhận âm fracture;
  F sau R vẫn nhận đúng âm Freeze/thaw cũ, cờ presentation được xóa khi hết Freeze.
- Helper so trước/sau từng sample với cùng seed xác nhận **23 biến thể không
  được yêu cầu sửa giữ nguyên tuyệt đối**, gồm toàn bộ âm F/Basic và status dùng
  cho chúng. `audio_validation.txt`:0 lỗi; mẫu Q cast RMS0.0901, Q hit0.0954,
  E0.1365, R charge0.0869, R erupt0.1196. Các số này không chứng minh cảm giác nghe.
- Đã xem `Claude outputs/d5a-fracture/r_rim.png` và `r_rim_low.png` (High/Low): cọc băng mới chạm sát vòng tròn,
  pet còn thấy ở tâm, hai dummy đóng băng; không mở rộng hitbox. WAV mới cùng thư
  mục (git-ignored): `shard_cast.wav`, `shard_hit.wav`, `frost_wind.wav`,
  `bloom_charge.wav`, `bloom_erupt.wav` và ba âm fracture status.
- Không có CC0 mới, không benchmark/D7 mới; không lấy số đo lượt trước làm số đo
  revision này. Không thay cân bằng, cooldown hay dữ liệu JSON.

Files sửa lượt này: `src/systems/IceAudio.cpp`, `IceVfx.cpp`, `SkillSystem.cpp`,
`CombatSystem.cpp`, `UnitSystem.cpp`; `include/combat/HitPayload.h`,
`include/systems/UnitSystem.h`, `VfxLibrary.h`; `src/render/IceRenderer.cpp`;
`tests/test_main.cpp` và tài liệu liên quan. Chưa commit/merge/push; dừng để review.

## 7. Âm F và đánh thường — 2026-11-28

Chủ dự án xác nhận Q/E/R mới nghe rất hay, yêu cầu đổi cả F và Basic theo chất
tiếng băng nứt đó. Yêu cầu này thay thế quyết định giữ âm F ở lượt trước;
không cần duyệt lại Q/E/R hoặc lấy được video YouTube mới được tiếp tục.

Chỉ sửa recipe trong `src/systems/IceAudio.cpp`:

- `feather_cast`: nhát nứt ngắn + luồng lông lướt,0.23s; `feather_hit`: vỡ gọn
  và ít vụn rơi,0.3s, nhẹ hơn Q để đánh liên tục không quá dày.
- `field_form`: nứt phiến lan thành nhiều đợt trên mặt băng,1s;
  `field_break`: hai nhát vỡ và vụn rơi rải,0.95s.
- `chill`, `freeze`, `thaw` đi kèm Basic/F thay nốt ngân bằng nứt/vụn.
  Xóa helper Crystal/Finish cũ không còn dùng. Bộ sinh Fragment/SlabCrack và
  FinishFracture đã được dùng cho Q/E/R giữ nguyên.
- Giữ nguyên nền `frost_bed` dùng chung F/R và cả tám recipe Q/E/R, kể cả status
  `fracture_*`. Không đổi âm lượng phát, cue, renderer, dữ liệu hoặc cơ chế.

Release + Debug build và CTest đạt **343 checks/bản,0 failures**. Helper render
đúng seed bank so trước/sau: **26 biến thể ngoài phạm vi sửa giữ nguyên từng
sample**;21 biến thể Basic/F thay đổi, tổng47 vẫn hữu hạn/không clipping/có năng
lượng. `Claude outputs/d5a-basic-f/audio_validation.txt`:0 lỗi; RMS mẫu cast
Basic0.0404/hit0.0675, F tạo0.0943/kết thúc0.0965. Đây là kiểm tra tín hiệu,
không thay thế chủ dự án nghe duyệt F/Basic mới.

Hash xác nhận dữ liệu skills/pets, renderer Ice/Fire, IceVfx, Skill/Combat/Unit
và âm/preset Fire/Poison không đổi trong lượt này. **Lượt này chỉ đổi âm thanh,
không thay hình/gameplay**; mẫu WAV và ảnh chạy Lab ở `Claude outputs/d5a-basic-f/`.
Tài liệu cập nhật: báo cáo này, PROGRESS, AUDIO_ASSET_MANIFEST, SKILL_VFX_SFX_PLAN,
AGENTS, CLAUDE, DEVELOPMENT. Chưa commit/merge/push; dừng để review F/Basic.

## 8. D5-B/C/D — Otter, Pangolin, Cheetah (2026-11-29)

### Phạm vi và quyết định

Chủ dự án yêu cầu làm Basic/Passive/Q/E/F/R cả ba pet cùng lượt, thay giới hạn dừng từng pet của text D5 ban đầu. Cheetah R được duyệt như D1; Pangolin được yêu cầu đập đất phía trước, rồi duyệt thông số mới. Tên Earthen Rupture thay Earthen Bastion; không có tăng DEF hoặc đẩy lùi của đề xuất cũ.

| R | Thông số thực thi |
|---|---|
| Tidal Surge | Tụ0,35s; sóng rộng150, đi480 tốc600, xuyên địch/vật cản, mỗi địch một lần. Damage50/75/100 +50%ATK, đẩy160/190/220. Khi phát hồi pet/player trong450:40/60/80 +40%ATK. |
| Earthen Rupture | Tụ0,35s; quạt80°, tầm260/280/300; damage60/90/120 +60%ATK, Shock0,8/1/1,2s. Đất nứt rồi đá trồi, rung camera nhẹ. Đá chỉ là VFX. |
| Thunderstorm | Tụ0,35s; chọn điểm tầm380/r200;5/6/7 tia trong2s. Mỗi tia28/34/40 +20%ATK, Shock0,3s. Luân phiên địch sống trong vùng; một địch nhận mọi tia. |

Ba R CD55/50/45s, Base học Lv10/25/40 bằng Skill Point; chung quy tắc hủy hard CC/KO. JSON hiện36 skills/16 statuses,33 records kỹ năng cũ giữ nguyên.

### VFX/SFX

- Otter: basic bong bóng/Q tia nước; E sóng hồi máu; F màng nước/tan; passive giọt và vòng nước theo Regeneration; R sóng cuộn bọt trắng.
- Pangolin: basic đá nhỏ/Q tảng đá nhiều mặt và bụi; E giáp đá; passive đá nhỏ quanh player có Fortify; F nứt đất/đá văng; R nứt đất trước rồi ba hàng đá trồi theo quạt phía trước, animation nén người/đập xuống.
- Cheetah: basic điện cào/Q vệt điện lao; E tia nối; F hồ quang quanh thân; passive điện nhẹ theo Haste; R vùng mây thấp và tia sét nhánh với lõi trắng xanh.
- 11 SVG VFX nguyên bản và3 icon R, bake qua atlas khi khởi động.
- 27 recipe âm nguyên bản, mỗi recipe3 biến thể: nước/bọt/sóng, đá/va đập/vụn, điện/static/sấm. Không có tài nguyên tải ngoài mới.

### File và kiểm chứng

Code mới: `ElementVfx.h/.cpp`, `ElementAudio.cpp`, `ElementRenderer.cpp`.
Điểm nối thay đổi: SkillSystem/CombatSystem/PetController/GameSession, VfxLibrary,
VfxRenderer/CombatRenderer/PetRenderer/WorldRenderer, SkillAudio/EffectsSystem.
PetDatabase đăng ký strikes/healRadius/healScaling; test bắt và sửa trường strikes từng bị bỏ qua.
Assets: `assets/svg/vfx/{water,earth,lightning}` và ba icon trong `assets/svg/icons/skills`.
Generator: `tools/gen_remaining_vfx.py`, `tools/gen_skill_icons.py`; dữ liệu pets/skills và tests/test_main.cpp.

Release/Debug build và CTest đạt **520 checks/bản,0 failures**. Bao gồm học/điểm/CD,
tụ lực/hủy, phạm vi quạt/choáng, sóng sweep/xuyên vật cản/không trúng lặp/tầm ngang,
hồi máu/phạm vi/khóa hướng, bão sét đủ tia/luân phiên/địch chết hoặc rời vùng/tia cuối.
81 biến thể âm đều hữu hạn, peak<=0,96 và RMS>=0,015. Chưa thay thế việc nghe review.
Đối chiếu JSON giữ nguyên33 skill cũ; hash IceAudio/IceVfx/IceRenderer/InfernoRenderer/icon Inferno giữ nguyên.

Đã mở ảnh Q/E/F/R và ảnh Basic bổ sung tại `Claude outputs/d5bcd/`; một số ảnh Basic chụp trước khi pet vào tầm nên không xác nhận được khoảnh khắc trúng. Đã sửa sau xem hình: crack nằm dưới nhân vật/nét mảnh, sóng E nhỏ hơn và quay đúng hướng. WAV mẫu27 recipe ở `Claude outputs/d5bcd/audio/`.

Lab High, lặp BQEFR mỗi110 frame, mỗi pet780 frame đo: Otter142,5FPS/p95 7,36ms/peak180 particles/12 voices; Pangolin142,8FPS/p95 7,31ms/198/8; Cheetah142,8FPS/p95 7,28ms/61/4. Đây là số đo cục bộ, không phải D7 hoặc kiểm chứng cap voice toàn cục. Log chỉ có cảnh báo font atlas tự tăng kích thước.

Chưa nghe trực tiếp âm, chưa có duyệt chất lượng ba pet từ chủ dự án; ảnh tĩnh không thay thế chơi thử animation/cân bằng. Chưa commit/merge/push; dừng review, không mở D6/D7.

Kiểm tra Low: đã mở ba ảnh `otter-low.png`, `pangolin-low.png`, `cheetah-low.png`; sóng/cột đá/tia sét chính vẫn có đầy đủ, giảm hạt phụ. Không đổi gameplay theo quality.

## 9. Revision theo review ba pet và khiên xám — 2026-11-29

Chủ dự án yêu cầu tăng particle/balance và khả năng hỗ trợ. Những thay đổi gameplay dưới đây được thực hiện theo yêu cầu này; thông số cụ thể do Codex chọn làm bản thử, chưa có xác nhận cân bằng của chủ dự án. Mục8 là bản trước revision.

- Otter Q/E/F/R tăng bong bóng thật dùng sprite WaterOrb, thời gian sống dài hơn, nhiều hạt khi tung/travel/impact. F Bubble Shield giữ lượng khiên cũ và thêm hồi tức thì35/50/65/80/95 +40%ATK cho pet và player trong450. R tăng rộng150→240, tầm480→560; VFX và telegraph theo đúng kích thước mới. Giữ damage/CD R.
- Cheetah R tồn tại5s,11/13/15 đợt (đầu/cuối tại0/5s), mỗi đợt đánh mọi địch sống đang trong vùng200, thay luân phiên từng mục tiêu. Damage mỗi đợt40/50/60 +30%ATK; Shock0,55s để nối choáng trên địch thường còn trong vùng. Giữ tầm380/CD. Tia dài/dày hơn, flash lớn hơn và nhiều hạt điện. Quy tắc hard CC/boss cũ giữ nguyên.
- Pangolin Q/F/R tăng sỏi khi tung/trúng/travel; E thêm khiên50/70/90/110/130 và DEF10/14/18/22/26 trong5s cho player trong450, pet giữ phần cũ. Không cộng dồn vô hạn; tuân theo status stacking hiện có. Passive không còn làm buff DEF mạnh của E sống mãi. R quạt80→110°, tầm260/280/300→340/370/400; damage/stun/CD giữ.
- Khiên xám ở HUD player/pet và thanh máu trên đầu, kèm số Shield. Dùng ShieldAmount thực; tỷ lệ thanh chia theo max(MaxHP,HP+Shield) để khi đầy máu vẫn nhìn thấy khiên. DEF giảm damage trước, khiên hấp thụ tiếp, phần dư vào HP. Khi vỡ/hết hạn phần xám biến mất. Không thêm cơ chế chí mạng mới.

File revision: data/skills.json; SkillSystem/CombatSystem/ElementVfx; VfxRenderer/ElementRenderer/CombatRenderer; UI.h/UI.cpp/HUD.cpp; tests/test_main.cpp và các tài liệu trạng thái. Không sửa Owl/Fox/Cobra hay recipe âm trong lượt này.

Build Release/Debug thành công, CTest **581 checks/bản,0 failures**. Thêm61 checks hỗ trợ/khiên đủ5 rank, hồi có giới hạn HP, tầm450, damage sau DEF tiêu khiên trước, sát thương dư tràn vào HP, hết hạn/không giữ DEF mãi; cập nhật test bão sét nhiều mục tiêu và đủ đợt trong5s.
Đã mở ảnh Debug Otter F/R, Pangolin E/R, Cheetah R tại `Claude outputs/d5-review2/` để kiểm tra hình và khiên. Ban đầu Release EXE bị Windows khóa; sau đó build lại thành công, không còn blocker.
Chưa commit; cần chủ dự án chơi thử mức mạnh và mật độ VFX mới. Không coi kiểm tra này là QA D7.

## 10. Khiên bo tròn liền HP / tăng nhẹ choáng R Pangolin — 2026-11-29

**Review tiếp 2026-11-29:** chủ dự án duyệt các thay đổi ba pet ở §9, yêu cầu khiên liền mạch/bo tròn và R Pangolin choáng lâu hơn một chút. Đã ghép HP/khiên vào cùng silhouette capsule (HUD và thanh trên đầu); tăng Shock R Pangolin lên1/1,2/1,4s (+0,2s/rank). Build Release/Debug và CTest581 checks/bản,0 failures; đã xem ảnh Otter/Pangolin. Chưa commit.

`gfx::FillSplitCapsule` dựng một silhouette bo tròn, chia màu bằng clipping hình học: mép nối phẳng không có khe/cap trong, mép ngoài bo thống nhất. HUD có lớp sáng chạy qua cả HP/khiên; thanh trên đầu dùng cùng helper. Không đổi lượng khiên, công thức sát thương hoặc tỷ lệ hiển thị.

Files: include/gfx/Shapes.h, src/gfx/Shapes.cpp, src/ui/UI.cpp, src/render/CombatRenderer.cpp; data/skills.json chỉ đổi stunDuration của earthen_rupture, tests/test_main.cpp kiểm tra thời lượng mới ở ba rank. Ảnh Release đã mở: Claude outputs/d5-rounded-shield/otter.png và pangolin.png. Các số liệu stun cũ ở §8/§9 là lịch sử.

**Chốt review 2026-11-29:** chủ dự án đã duyệt bản cuối và yêu cầu commit. D5-B/C/D (Otter/Pangolin/Cheetah, VFX/SFX/Ultimate), hỗ trợ hồi máu/khiên/DEF, HUD khiên bo tròn liền HP và R Pangolin choáng1/1,2/1,4s được duyệt để ghi Git. Release/Debug581 checks/bản,0 failures. Các dòng chờ review/chưa commit phía dưới là lịch sử; không tự mở D6/D7.
