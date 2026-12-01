# AGENTS.md — ELYMON

**2026-12-01 — Phase 4C-2 đã triển khai, chờ chơi thử.** 4C-1 đã commit tại `f52c91a`. B mở menu xây gai, tường, cối xay gió và rương. G mở rương 16 ô. Công trình và đồ đã cất được giữ khi người chơi chết hoặc biome xoay. Settings → General có Unlock FPS, áp dụng ngay và ghi vào cài đặt. Chi tiết triển khai và kiểm chứng ở `docs/PHASE_4_PLAN.md` §21. Lưu thế giới qua lần thoát game thuộc 4C-3.

**Mới nhất 2026-11-30 — Phase 4C-1 (vật phẩm, túi đồ 33 ô, hotbar 1–9, cung tên, vật phẩm rơi từ thú), chờ chủ dự án duyệt.** 4B đã commit (`24a36e6`, `2169bf8`). Chủ dự án yêu cầu "qua nốt phần tiếp theo" = 4C; 4C chia 4C-1 (lượt này), 4C-2 công trình (Spike, Wall, Windmill, Chest + bảo vệ công trình), 4C-3 Save Foundation — chỉ làm khi chủ dự án yêu cầu. Kèm yêu cầu mới: chạy game test trên màn hình laptop (`--monitor laptop`, luôn dùng). Đã làm: `core/Inventory` (19 vật phẩm, một vùng chứa 33 ô: hotbar 0–8 + ba lô 9–32, Gold riêng, ô nhà của công cụ/táo/nỏ táo/cung, `data/items.json`), hotbar 9 ô (Q7 ô khoá gợi ý), màn hình túi đồ Tab không dừng thế giới (kéo thả, Shift-click, chia đôi, Sort, lọc, tab Statistics), túi đồ rơi trên đất khi đầy (Q6, 10 phút), Meat ăn hồi 30 HP, Bow (Lv 5, 40 Wood + 15 Stone; kéo 0,6 s, 10–22 + Attack Bonus, tầm 700) + Arrow (10 Wood + 2 Stone → 10), tên bay/cắm, 7 vật liệu thú rơi theo loài, Crafting 5 thẻ, 10 icon mới + túi đồ, 3 âm cung. Release/Debug **992 checks/bản, 0 failures**; 779 FPS uncapped / 142 FPS capped. Báo cáo `docs/PHASE_4_PLAN.md` §20, thiết kế `docs/INVENTORY_DESIGN.md`. **Chưa commit.** Các dòng phía dưới là lịch sử.

**Mới nhất 2026-11-30 — Phase 4B-2 (19 loài còn lại, đủ 27 loài ở 6 biome) + tăng EXP, chờ chủ dự án duyệt.** Chủ dự án duyệt review lượt 2 của 4B-1 (chưa commit lượt đó; không yêu cầu commit), yêu cầu tăng EXP và "qua phần tiếp theo". **Tăng EXP:** chặt cây/khúc gỗ 3 → 6 EXP mỗi đơn vị, đào đá 5 → 10, cho pet ăn 25 → 40; hạ thú: player nhận **200%** EXP của con thú (trước 100%), pet hạ đòn cuối **250%** (trước 150%), assist **150%** (trước 90%). **4B-2:** 19 rig SVG (`tools/gen_wildlife2_svg.py`): dạng hoang của Snowy Owl, Pangolin, Cobra, Cheetah, Otter (rig Spirit đổi sang màu tự nhiên, bỏ hiệu ứng nguyên tố); Reindeer, Snow Wolf, Polar Bear, Hyena, Wildcat (từ họ hàng 4B-1, thêm bờm cổ, tai tròn, đốm, chóp tai...); Bat, Spider, Scorpion, Crab, Sea Turtle, Crocodile, Salamander, Magma Beetle, Cinder Toad (dáng mới). Đòn xa mới: **phun than** (Salamander, Cinder Toad) và **bắn tơ làm chậm** (Spider), có vạch ngắm, đạn bay, âm `wild/spit`, `wild/web`; thú bắn xa giữ khoảng cách. Thú elite vùng ngoài theo độ hiếm của gấu/hổ/sư tử (Polar Bear, Crocodile, Magma Beetle: 1 tổ, 5 phút). Tổ thú hung dữ tránh landmark cuối đường mòn. Toàn bản đồ: 283 tổ / 474 con. Release/Debug **955 checks/bản, 0 failures**; 795 FPS uncapped / 142 FPS capped, khởi động ~3 s. Báo cáo `docs/PHASE_4_PLAN.md` §19. **Chưa commit** (review lượt 2 + 4B-2). Các dòng phía dưới là lịch sử.

**Mới nhất 2026-11-30 — Review 4B-1 lượt 2: chủ dự án yêu cầu 4 thay đổi, đã làm, chờ duyệt.** 4B-1 lượt đầu đã commit tạm `24a36e6` theo yêu cầu; lượt này **chưa commit**. (1) Thỏ, hươu, cáo hoang **không chạy khi thấy người chơi/pet**, chỉ chạy khi bị tấn công. (2) Thú lớn cấp cao: **Bear** và **Tiger** ở Verdant, **Lion** ở Golden Dunes (chủ dự án chọn) — elite, HP 850–1100, sát thương 26–30, EXP 360–420, Gold 16–20, Shard 30–35%, mỗi vùng 1 tổ (sói 3, lợn 9), respawn 300 s, tổ cách trại ≥ 3000; hổ có đòn **vồ** (Pounce) với làn cảnh báo; tên vàng + thanh máu lớn luôn hiện; 3 rig SVG mới. (3) EXP pet tăng: hạ đòn cuối **150%** (cũ 100%), assist **90%** (cũ 60%) EXP của con thú (`data/wildlife.json` rules `petKillExp/petAssistExp`). (4) Bản đồ **diện tích ×2** (chủ dự án chọn): 14 400² → **20 400²**, Verdant bán kính 3700 → 5230, khoảng cách vùng ngoài và số hồ/đảo/kênh dung nham/chỗ lội theo tỉ lệ, kích thước hồ/sông giữ nguyên, mật độ prop giữ nguyên (351 cây, 301 đá, 38 hồ, 6 đảo, 23 762 prop; 118 tổ / 189 con). Sửa thêm lỗi cũ: giữa kênh dung nham chưa đủ sâu nên đi xuyên được — nay chặn đúng (R2). Release/Debug **949 checks/bản, 0 failures**; 965 FPS uncapped / 142 FPS capped, khởi động ~2,4 s, RAM ~217 MB. Báo cáo `docs/PHASE_4_PLAN.md` §18. Các dòng phía dưới là lịch sử.

**Mới nhất 2026-11-29 — Phase 4B-1 (hệ thống Wildlife + 5 loài Verdant + Player Death & Respawn), chờ chủ dự án duyệt.** 4A (4A-1, 4A-2, rotation) đã được duyệt và commit `32adebb`; 4B-1 **chưa commit**, trên nhánh `phase-4a-world-biomes`. Đã làm: `data/wildlife.json` (24 loài, 5 loài Verdant bật: Rabbit, Deer, Wild Fox ★, Wild Boar, Wolf; 19 loài còn lại chờ art ở 4B-2), thú hoang là `Unit` loại `Wild` (pet/skill/status đánh trúng như mục tiêu thường), `systems/WildlifeSystem` (tổ theo vùng chỉ tồn tại khi vùng hiển thị biome của loài: 66 tổ / 107 con ở Verdant; AI Idle/Wander/Rest/Flee/Chase/Attack/Return/Leaving; passive bỏ chạy, neutral đánh trả, aggressive săn theo bầy; trại an toàn 900; leash; LOD 2400/4200; sinh lại ngoài tầm nhìn; khi xoay biome thú của biome cũ rời đi an toàn, biome mới sinh dần), đòn cắn/húc có telegraph đỏ, player đánh thú bằng tay/công cụ, thưởng EXP/Gold/Shard (pet kill 100%, assist 60%, không nhận cả hai), Player Death (Lv 1, EXP 0, mất Inventory/Gold/công cụ, phạt một lần) + Death Screen (LOST/KEPT, RESPAWN, nút lưu khoá tới 4C) + hồi sinh ở trại với 5 s bảo vệ, 5 rig SVG mới (`tools/gen_wildlife_svg.py`), 11 âm tổng hợp (`systems/WildlifeAudio`), Graphics Preview trang 8 "Wildlife", cờ `--spawn-wild`, `--die-at-frame`. Release/Debug **917 checks/bản, 0 failures**; 938 FPS uncapped / 142 FPS capped khi đi bộ trong rừng có thú. Mọi số liệu thú là số thử. Báo cáo `docs/PHASE_4_PLAN.md` §17, thiết kế `docs/WILDLIFE_DESIGN.md`. 4B-2 (19 loài còn lại) chỉ làm khi chủ dự án yêu cầu. Các dòng phía dưới là lịch sử.

**Mới nhất 2026-11-29 — Phase 4A: chủ dự án đã duyệt nền tảng Dynamic Biome Rotation ("Duyệt rotation").** Toàn bộ 4A (4A-1, 4A-2, rotation) vẫn chưa commit; 4B chỉ bắt đầu khi chủ dự án yêu cầu. Nội dung lượt rotation: Chủ dự án duyệt R1–R8 theo đề xuất. Đã làm: 6 vùng cố định + bảng gán biome theo seed/chu kỳ (Coast cố định với biển; mỗi lần xoay mọi biome khác đổi vùng), va chạm nước thống nhất và không đổi khi xoay (băng không còn đi được, dung nham chặn như nước sâu), lớp sinh thái dựng lại theo vùng trên luồng phụ trong 60 s cảnh báo, chuyển tiếp 6 s loang theo noise (nền, prop mọc/tàn, ánh sáng, hạt, âm), cây/đá chính của mỗi biome cho Wood/Stone với số liệu node hiện tại (táo chỉ từ cây Verdant), node đang khai thác được giữ lại, prop mới chờ chỗ trống, vùng bảo vệ (trại, Training Ground, landmark), HUD "Next Biome Shift mm:ss" + cảnh báo + "Entering <biome>", minimap/World Map vẽ lại theo bố cục mới, Graphics Preview hàng xem trước bố cục, công cụ dev (F1/F2/F4/F5 ở build dev; `--rotation-interval/-index`, `--rotate-at-frame`, `--rotation-freeze`; F3 hiện bố cục + vùng bảo vệ). Release/Debug **870 checks/bản, 0 failures**. Một lần xoay thật: 142 FPS, frame dài nhất 8,1 ms. Báo cáo `docs/PHASE_4_PLAN.md` §16. **Chưa commit** (4A-1 + 4A-2 + rotation). Các dòng phía dưới là lịch sử.

**Mới nhất 2026-11-29 — Quyết định bổ sung Phase 4 + phân tích Dynamic Biome Rotation (chỉ tài liệu, chưa sửa code).** Chủ dự án chốt Q3 (chết: Player Lv 1/EXP 0, mất Inventory/Hotbar/trang bị, Gold 0; giữ pet, công trình, Chest, world, timer, settings; Death Screen ở 4B, nút lưu khoá tới 4C), Q8 (Save Foundation ở 4C, mỗi subphase mở rộng save) và **Dynamic Biome Rotation** (xáo vị trí 6 biome mỗi 12 phút, cảnh báo 60 s, chuyển 5–8 s; thay câu "không đổi biome theo thời gian" của prompt gốc). Đã viết phân tích khả thi + thiết kế (vùng cố định + bảng gán theo seed/chu kỳ, địa hình/va chạm không đổi, sinh thái sinh lại rải rác, chuyển tiếp loang) và 8 điểm cần chốt R1–R8: `docs/PHASE_4_PLAN.md` §14–§15; `docs/ROADMAP.md` mới. 4A-2 vẫn chờ duyệt; 4A-1 + 4A-2 chưa commit. Không đổi code/game ở lượt này.

**Mới nhất 2026-11-29 — Phase 4A-2 (5 biome còn lại + World Map), chờ chủ dự án duyệt.** Chủ dự án duyệt 4A-1 (tiếng suối 0,42 → 0,30) và yêu cầu làm tiếp. Đã làm trên cùng nhánh `phase-4a-world-biomes` (4A-1 + 4A-2 **chưa commit**): Frozen Tundra, Shadow Woods, Golden Dunes, Azure Coast, Inferno Highlands với chuyển tiếp mềm (trọng số biome), shader nền 6 biome (tuyết, rừng tối phát quang, cồn cát gợn gió + đất nứt, bãi biển + sóng, bazan khe dung nham), nước theo biome (hồ băng đi được, đầm lầy, ốc đảo, biển + 4 đảo có bãi cạn, hồ/kênh dung nham chặn đường), sông nối từ hồ băng ra biển, đường mòn tới landmark mỗi biome, biên thế giới tự nhiên. 26 loại scenery dữ liệu hoá (`world/Scenery`) với art vector riêng (`src/gfx/BiomeArt.inc`), hạt môi trường (tuyết, đom đóm, bào tử, cát bay, tàn lửa, tro, hải âu), tông ánh sáng từng biome, âm nền + tiếng điểm xuyết từng biome, World Map (M) có sương mù khám phá + thông báo "Discovered", minimap/HUD màu theo biome. Verdant giữ nguyên (175 cây/150 đá/75 khúc gỗ). Release/Debug **832 checks/bản, 0 failures**; 895–1064 FPS uncapped, 140 FPS capped. Báo cáo `docs/PHASE_4_PLAN.md` §13. Các dòng 4A-1 bên dưới là lịch sử.

**Mới nhất 2026-11-29 — Phase 4A-1 (hạ tầng world v2 + Verdant Forest mẫu): chủ dự án đã duyệt ("map đẹp"), chỉ yêu cầu tiếng suối nhỏ hơn một chút → bed `ambient/stream` 0,42 → 0,30 (recipe không đổi). Build + CTest lại 762 checks/bản đạt; âm lượng mới chưa nghe lại.** Chủ dự án duyệt kế hoạch `docs/PHASE_4_PLAN.md` "theo đề xuất" (Q1–Q15; Q3 Player death và Q8 khung save chưa có đề xuất nên vẫn mở, không ảnh hưởng 4A). Nhánh mới `phase-4a-world-biomes` (từ `6f462b9`). Đã làm: bản đồ 14 400², `world/Terrain` (biên Verdant hữu cơ, 3 hồ, sông có 3 chỗ lội, đường mòn + bãi trại, rừng cụm/đồng cỏ, trường 6 biome), va chạm nước sâu/biên, shader nền `render/TerrainRenderer`, prop mới (bạch dương, bụi berry, sậy, lá súng, đá kê, rừng rậm biên), lá rơi + bướm, âm môi trường (gió/suối/chim, pool riêng của mixer), minimap tạm, Graphics Preview trang 7 "Biomes", `--view`. Giữ 175 cây/150 đá/75 khúc gỗ và mọi số liệu gameplay; luật mới duy nhất: nước sâu và biên rừng chặn đường. Release/Debug **762 checks/bản, 0 failures**; 142,5 FPS capped, 914 FPS uncapped (D7: 1109). Chi tiết `docs/PHASE_4_PLAN.md` §12, `docs/WORLD_BIOME_DESIGN.md`. **Chưa commit**; 4A-2 chỉ bắt đầu khi chủ dự án yêu cầu. Các dòng "không mở Phase 4" bên dưới là lịch sử.

**Mới nhất 2026-11-29 — D7 Final QA & Optimization (chủ dự án duyệt, đã commit cùng D6):** công cụ đo `--bench-*` + `tools/bench_d7.sh`/`tools/bench_table.py`; baseline A–F 60 lượt (capped 140–144 FPS; uncapped 815–1109 FPS); phiên dài 750 s không tăng RAM; UBSan + `_GLIBCXX_ASSERTIONS` sạch (`build/qa`); test D7 +90. Sửa 5 lỗi: thu nhỏ cửa sổ làm game đứng còn âm lặp vẫn kêu (nay tạm dừng thế giới khi minimize), SFX Volume với âm đang phát/tạm dừng, voice tạm dừng bị giành, lượt `--shot`/`--bench` ghi đè `saves/settings.json`, chú thích Gallery. Tải âm đa luồng 643 → ~354 ms (giống từng sample). Không đổi gameplay/balance/VFX/recipe. Release/Debug **719 checks/bản, 0 failures**. Đọc `docs/D7_QA_REPORT.md` (§1 điểm còn mở, §6 checklist nghe/xem tay) và `docs/PERFORMANCE_BENCHMARK.md`. Không mở Phase 4/Mythical khi chưa được yêu cầu. Các dòng D6 bên dưới là lịch sử.

**2026-11-29 — D6 Combat Synchronization:** chủ dự án xác nhận D5 xong (commit `a633f3c`) và yêu cầu D6. Đã audit, sửa lỗi đồng bộ (âm khi mở menu/pause/về Main Menu, mixer cap + limiter, cue trùng, passive aura, animation tụ lực, KO/hồi sinh, HUD casting, tooltip, Starter Select). Release/Debug 629 checks/bản, 0 failures; 139–142 FPS ở Ultra. **Chưa commit, chờ chủ dự án review; chưa mở D7/Phase 4.** Chi tiết: `docs/SKILL_VFX_SFX_PLAN.md` §9.4. Các ghi nhận "D6 chưa mở" bên dưới là lịch sử.


**Chốt review 2026-11-29:** chủ dự án đã duyệt bản cuối và yêu cầu commit. D5-B/C/D (Otter/Pangolin/Cheetah, VFX/SFX/Ultimate), hỗ trợ hồi máu/khiên/DEF, HUD khiên bo tròn liền HP và R Pangolin choáng1/1,2/1,4s được duyệt để ghi Git. Release/Debug581 checks/bản,0 failures. Các dòng chờ review/chưa commit phía dưới là lịch sử; không tự mở D6/D7.


**Review tiếp 2026-11-29:** chủ dự án duyệt các thay đổi ba pet ở §9, yêu cầu khiên liền mạch/bo tròn và R Pangolin choáng lâu hơn một chút. Đã ghép HP/khiên vào cùng silhouette capsule (HUD và thanh trên đầu); tăng Shock R Pangolin lên1/1,2/1,4s (+0,2s/rank). Build Release/Debug và CTest581 checks/bản,0 failures; đã xem ảnh Otter/Pangolin. Chưa commit.


**Revision chủ dự án 2026-11-29 (§9 báo cáo D5):** tăng bong bóng/sỏi Q/E/F/R theo yêu cầu; F Otter hồi máu kèm khiên, R rộng240/tầm560; E Pangolin chia khiên/DEF cho player trong450, R quạt110° tầm340/370/400; R Cheetah5s,11/13/15 đợt đánh mọi địch trong vùng, damage40/50/60 +30%ATK/đợt, Shock0,55s. HUD/thanh trên đầu hiển thị khiên xám từ lượng hấp thụ thật. Các thông số tăng là bản cân bằng thử theo yêu cầu, chờ review. Release/Debug581 checks/bản,0 failures. Chưa commit.


**Cập nhật 2026-11-29 — D5-B/C/D:** chủ dự án yêu cầu làm trọn Basic/Passive/Q/E/F/R Otter, Pangolin và Cheetah trong cùng lượt, thay giới hạn dừng từng pet trước đây. Ba R đã chốt trong chat; Pangolin đổi thành Earthen Rupture quạt phía trước. Đã triển khai để review, chưa commit. Release/Debug:520 checks/bản,0 failures. Chi tiết báo cáo D5 §8. D5-A đã commit `14e77d5`; các dòng chờ commit/không mở D5-B bên dưới là lịch sử. D6/D7 chưa mở.


**Chốt review 2026-11-28:** chủ dự án xác nhận âm Basic/F mới đạt ("Oke perfect r") và yêu cầu commit. Q/E/R Ice và R Fox đã được duyệt ở các lượt trước. D5-A được duyệt để ghi Git; không mở D5-B/C/D/D6/D7. Release/Debug:343 checks/bản,0 failures. Các dòng chờ review/chưa commit bên dưới giữ lịch sử từng lượt.

Phase 4: kế hoạch `docs/PHASE_4_PLAN.md` (đã duyệt theo đề xuất), thiết kế world `docs/WORLD_BIOME_DESIGN.md`.
4A-1 nằm trên nhánh `phase-4a-world-biomes`, chưa commit; chỉ làm 4A-2 khi chủ dự án duyệt Verdant.

Hướng dẫn tiếp nối dự án cho Codex và coding agent. Được tạo khi bàn giao ngày
2026-11-28, đối chiếu `CLAUDE.md`, tài liệu, source và Git tại `a742d55`.
Đây là dự án đang hoạt động; không khởi tạo lại hoặc viết lại các hệ thống đã có.

## Cập nhật D5-A — 2026-11-28 (ưu tiên hơn snapshot bàn giao bên dưới)

- **Cập nhật mới nhất ở báo cáo D5 §7:** chủ dự án đã nghe và duyệt âm Q/E/R
  fracture, yêu cầu đổi tiếp F/Basic sang băng nứt. Đã sửa7 recipe Basic/F và
  status đi kèm trong IceAudio;26 biến thể còn lại giữ nguyên từng sample.
  Release/Debug343 checks/bản đạt. Chỉ đổi âm, không hình/gameplay; chờ nghe
  review Basic/F mới. Những câu F giữ nguyên/QER chưa duyệt bên dưới là lịch sử.

- **Mới nhất: đọc báo cáo D5 §6 trước.** Chủ dự án duyệt R Fox và F Owl, yêu cầu
  làm lại âm Q/E/R Ice (bỏ tiếng piano) và cọc R chạm sát viền. Đã có bản sửa:
  noise fracture không nốt ngân, ba âm status riêng bảo toàn F/Basic; thêm24 cọc
  viền, không đổi gameplay. Release/Debug343 checks/bản đạt. Hai video YouTube
  tham chiếu không truy cập được âm, chưa đối chiếu; bản âm mới chờ review.
  Không sửa Red Fox thêm; không tự chuyển D5-B hoặc coi audio đã được duyệt.

- Chủ dự án đã yêu cầu D5 và duyệt **Glacial Bloom cùng số liệu D1** trong chat.
  D5-A Snowy Owl đã triển khai để review; dừng trước D5-B theo text D5 §15/§19.
- Đọc `docs/D5_REMAINING_PETS_AUDIT.md`: kiểm kê bốn pet, thứ tự Owl → Otter →
  Pangolin → Cheetah, dữ liệu R, assets, kiểm thử và giới hạn. Ba R còn lại chưa duyệt.
- Hiện có 33 skills, 16 status. Fire/Poison/**Ice** dùng VFX v2. Ice presets,
  renderer, audio ở `IceVfx.cpp`, `IceRenderer.cpp`, `IceAudio.cpp`; 10 SVG + icon R.
- **Revision theo yêu cầu tiếp của chủ dự án:** R Owl bung quanh chính pet, bán kính
  180/200/220; tâm theo pet trong lúc tụ và chốt tại vị trí pet khi phát. R Fox đổi
  thành cầu lửa bay thẳng tầm620, nổ170/190/210, đốt mục tiêu/đất/vật cản7s.
  Vật cản chỉ có hình cháy, không tự phá hoặc cấp tài nguyên. Chi tiết ở báo cáo D5 §5.
- R Owl dùng `GroundZone.visual=3`, `mistDelay` là pha
  tinh thể, sau đó sương3s Slow40% không damage. `iceChillVisual` chỉ cho trình bày,
  giữ hình Slow cũ của Cobra. Basic/Passive/QEF và dữ liệu pet cũ không đổi.
- Build Release/Debug + CTest revision: **328 checks/bản, 0 failures**. Chủ dự án
  đã khen/duyệt hướng VFX Owl; bản chỉnh R và âm mới chờ review. Sửa bộ lọc Ice
  tạo NaN làm mất tiếng; cả38 biến thể nay hữu hạn/có năng lượng, đã xuất WAV.
  Kiểm thử tín hiệu không thay thế nghe chất lượng. Chưa có CC0:
  Kenney đã xác minh giấy phép, endpoint tải trả forbidden; xem audio manifest.
- Preview thêm J replay, Y Freeze; CLI `--lab-speed`, `--lab-quality`, `--lab-clean`,
  `--lab-profile`. Số đo stress và bằng chứng trong báo cáo D5, không thay thế D7.
- Chưa commit/merge/push. Chờ chủ dự án review Owl; không tự làm D5-B/C/D/D6/D7.

Các mục sau giữ snapshot bàn giao tại `a742d55` để tra lịch sử; con số/trạng thái
D5 hiện tại lấy ở cập nhật này và báo cáo D5.

## 1. Đọc tài liệu và xác định phạm vi

- Đọc cả `CLAUDE.md`; file này vẫn chứa quy tắc kỹ thuật có hiệu lực. Không xóa,
  ghi đè hoặc bỏ qua vì đổi coding agent.
- Đọc `docs/PROGRESS.md`, `docs/SKILL_VFX_SFX_PLAN.md` (§0 và §9),
  `docs/ART_DIRECTION.md`, rồi tài liệu liên quan đến yêu cầu cụ thể.
- `GAME_DESIGN.md` chứa nguyên văn Master Prompt (§1–32), Design Update 1,
  roadmap (§30 và Update §9), phụ lục và Design Change Log. Không có file riêng
  `MASTER_PROMPT.md` hoặc `ROADMAP.md` trong repo tại thời điểm bàn giao.
- `DEVELOPMENT.md` là nhật ký; `docs/VISUAL_OVERHAUL_PLAN.md` chứa cả kế hoạch cũ.
  Phân biệt lịch sử/đề xuất với quyết định đã duyệt và implementation hiện tại.
- Các thay đổi đã duyệt trong Design Change Log và kế hoạch §0 thay thế những
  quy tắc cũ được chỉ rõ (R, icon, VFX). Nếu còn mâu thuẫn chưa được giải quyết,
  báo chủ dự án; không tự chọn cách hiểu rồi sửa gameplay.
- Trao đổi và tài liệu bằng tiếng Việt; UI game bằng tiếng Anh. Tên code và
  comment dùng tiếng Anh theo quy ước hiện có.

## 2. Phạm vi và quy tắc bắt buộc

- Chủ dự án quyết định vòng, thứ tự và phạm vi. Không tự đề xuất thứ tự vòng/phase.
- Bàn giao này chỉ phân tích, kiểm tra môi trường và tạo `AGENTS.md`.
  **Không bắt đầu D5 hoặc Phase 4 trước yêu cầu tiếp theo của chủ dự án.**
- Giữ Red Fox và Cobra làm chuẩn chất lượng; không redesign trong bước bàn giao.
- Không đổi engine/ngôn ngữ, bỏ tính năng, thay kiến trúc đang hoạt động chỉ vì
  agent khác đã viết. Không đổi stats, cooldown, EXP, AI, collision, hitbox hoặc
  balance trong công việc thuần hình ảnh; chỉ làm gameplay đã được yêu cầu/duyệt.
- Sau một vòng triển khai: build Release + Debug, chạy CTest, kiểm tra hình ảnh
  liên quan, cập nhật `docs/PROGRESS.md` và tài liệu bị ảnh hưởng, báo file thay đổi
  và giới hạn kiểm chứng, rồi dừng để chủ dự án review. Vòng phân tích không đổi
  hình ảnh phải nói rõ điều đó.
- Chỉ commit khi được yêu cầu. Không tự reset/discard, xóa branch, merge, push.
  Kiểm tra Git trước/sau, bảo toàn thay đổi của người dùng.
- Không tự nâng compiler, raylib hay dependency. Mục tiêu hiệu năng >= 60 FPS;
  không lấy số đo lịch sử làm số đo của phiên hiện tại.

## 3. Snapshot đã đối chiếu ngày 2026-11-28

- Phase 1–3 có code; checklist chơi thử Phase 2.1/3 vẫn còn mở trong tài liệu.
- Phase 3.5H-D: D1 xong (kế hoạch), D2+D3 commit `74e47e7`, D4 commit `a742d55`.
  Cobra được ghi nhận đã duyệt hình, animation, âm thanh và Petrify. D5/D6/D7
  chưa hoàn thành; không suy diễn test xanh thành đã hoàn tất QA hoặc cân bằng.
- Có **6 starter, 32 skill records, 16 status types** (bao gồm Petrify).

| Pet ID | Pet / nguyên tố | R hiện có | Trạng thái VFX/SFX |
|---|---|---|---|
| `red_fox` | Red Fox / Fire | Inferno | v2, D3 |
| `cobra` | Cobra / Poison | Petrifying Venom | v2, D4 |
| `snowy_owl` | Snowy Owl / Ice | Chưa có | D5, hiệu ứng cũ |
| `otter` | Otter / Water | Chưa có | D5, hiệu ứng cũ |
| `pangolin` | Pangolin / Earth | Chưa có | D5, hiệu ứng cũ |
| `cheetah` | Cheetah / Lightning | Chưa có | D5, hiệu ứng cũ |

- Bốn R Glacial Bloom, Tidal Surge, Earthen Bastion, Thunderstorm vẫn là đề xuất
  trong kế hoạch §6.3, cần chủ dự án duyệt trước phần triển khai tương ứng.
- Inferno và Petrifying Venom đã có số liệu trong JSON; số liệu cân bằng cuối
  vẫn chờ chủ dự án chơi thử và chốt.
- Chưa có tiến hóa thật, quái/boss Phase 4, hoặc save/load tiến trình chơi.
  `Pet::Stage()` chỉ suy nhãn theo level; không đồng nghĩa đã tiến hóa.
  **Settings đã lưu riêng** vào `saves/settings.json`; Music Volume có UI nhưng
  chưa có nhạc nền. Không đánh đồng các mục này với save game hoàn chỉnh.

## 4. Gameplay đã duyệt cần giữ

- Base học và dùng R bằng Skill Point; rank 1/2/3 ở level pet **10/25/40**,
  không yêu cầu Mythical. Giữ ngân sách 18 điểm, Q/E/F tối đa 5, R tối đa 3;
  không tự cộng điểm và không reset cooldown khi nâng rank.
- Mythical Ultimate Enhancement chờ Phase 5; không bật theo nhãn level 40.
- Hai R hiện có tụ lực thật `chargeTime = 0.35` giây, chưa gây damage lúc tụ.
  Cooldown bắt đầu khi tụ; Freeze/Shock/Petrify/Silence hủy R, cooldown 2 giây;
  KnockedOut hủy R, cooldown 0. Q/E/F bị từ chối khi tụ; lệnh di chuyển/recall
  chờ sau tụ; knockback không hủy. Quy tắc nhắm: kế hoạch §0.2-3.
- Cobra R là quạt 80 độ, tầm 320/340/360, Petrify 1.2/1.4/1.6 giây.
  Petrify là status riêng, chặn move/act/cast; tối đa 3 giây trên mục tiêu thường,
  boss giảm 70% thời lượng hard CC.
- Giữ công thức giáp, status stacking và các chỉ số Basic/Passive/Q/E/F hiện có.
  Diff dữ liệu từ `8051222` đến `a742d55` chỉ thêm hai R, gán chúng cho pet và
  thay mốc học R; các số liệu kỹ năng cũ không đổi trong diff này.

## 5. Bản đồ kiến trúc

- `core/Game`: vòng lặp, state/UI, flags preview; `GameSession`: sở hữu player,
  pet, equipment, resources, skills, pet controller, units, combat, effects;
  chuyển sound cue sang mixer. `Config` và `PetDatabase` đọc `data/*.json`.
- Một class `entities/Pet` cho mọi loài. `PetController` có FSM bảy trạng thái;
  `SkillSystem` xử lý basic/passive, upgrade/cast/charge và behavior dùng chung.
- `CombatSystem`: projectile homing/pierce/explosion, hit circle/cone, ground
  zone; `HitPayload` mang damage/status. `combat/StatusEffects` quản lý status;
  `UnitSystem` hiện phục vụ Training Ground, có hook Petrify vào/ra và tick DoT.
- Gameplay không vẽ. Renderer đọc state; `PetAnimState` riêng cho từng pet được
  vẽ, không chia sẻ spring giữa game/gallery. `WorldRenderer`, `PetRenderer`,
  `CombatRenderer`, `VfxRenderer` phụ trách render.
- `gfx/PetRig` đăng ký bộ phận SVG và motion từng loài; Red Fox mặc định C
  Spirit Ember. `DrawRiggedPet` ghép chân/đuôi/thân/cánh/tai/đầu/crest/mắt,
  spring, squash/stretch, blink, head lead, slither và hood charge Cobra.
- `gfx/SvgLite` là parser/rasterizer của repo. SVG được bake lúc khởi động,
  supersample + mipmap. Clip shading dùng source-atop; `data-layer` raster riêng
  rồi composite. Không load/bake asset trong game loop; giữ PNG override/fallback.
- `gfx/SkillIcons` ghép plate + SVG minh họa; `ui/SkillSlot` dùng chung HUD/gallery.
  Icon sinh tự động sửa ở `tools/gen_skill_icons.py`; kiểm tra diff khi sinh lại.
- `world/`: Green Forest, spatial grid, collision và camera. Rung chỉ tác động
  `RenderCamera`, không đổi camera ngắm/hitbox/gameplay.

## 6. VFX, SFX và asset có thể tái sử dụng

- `EffectsSystem`: pool mặc định 3000 particle, `VfxSpec`, `Emit/EmitRate`, curves
  màu/alpha/size, gravity/drag/stretch, flipbook và `playOnce`, decal (64),
  shockwave (32), shake, sound cue; RNG hình ảnh tách khỏi gameplay.
- `render/VfxAtlas` bake SVG/procedural vào atlas; `VfxRenderer` vẽ bốn lớp
  Ground/Under/Over/Top, alpha và additive. Low/Medium/High/Ultra chỉ đổi VFX.
- `systems/VfxLibrary`: preset Fire và Poison theo sự kiện cast/travel/impact/
  aftermath/status. `SkillSystem::HasOwnEffects` hiện chỉ Fire và Poison;
  `UltimateChargeStart/UltimateCharge` dispatch theo skill ID với `ChargeArea`.
  API cũ `Burst/Ring/Cone/Bolt` vẫn phục vụ bốn pet còn lại.
- Red Fox: Flame Shot, Burn, Fireball sao chổi/nổ, Flame Wave, Blazing Dash,
  Inferno + vùng cháy, icon R, **11 recipe âm lửa**.
- Cobra: Venom Shot, Poison theo stack, Poison Orb, Toxic Pool, Venom Curse,
  Petrifying Venom, vỏ đá/tinh thể/nứt/vỡ Petrify, icon R, **14 recipe âm nọc/đá**.
- `AudioSystem`: named bank, biến thể + aliases, priority/cooldown, volume/pitch
  jitter, attenuation/pan, loops/fade, Master/SFX/Music. `SkillAudio` đăng ký
  recipe; `SfxSynth` có tone/noise/filter/envelope/crackle/bubbles/echo/normalize,
  Tremolo và MakeLoopable. `SoundLoop` giữ thời lượng theo gameplay dt.
- File `assets/audio/sfx/<group>/<name>[_n].wav|ogg` override recipe cùng tên.
  Hiện chỉ có audio tổng hợp, chưa có file CC0. Chỉ dùng CC0 được kiểm chứng hoặc
  âm nguyên bản; ghi URL tác phẩm, tác giả, license, ngày tải và chỉnh sửa trong
  `docs/AUDIO_ASSET_MANIFEST.md`. Không rip asset từ Taming.io/LoL/game khác.
- Art: 2D Cartoon Vector, Spirit series; không pixel art, 3D hay emoji làm asset.
  Năng lượng/chất lỏng: 2–3 tông + glow vừa phải, không viền ink; vật rắn có
  cel shading + ink. Chi tiết theo `docs/ART_DIRECTION.md` §9b/9c/10c.
- SvgLite không hỗ trợ rect, arc A, gradient, even-odd holes hoặc text.
  Pet SVG dùng `data-units="4"`, pivot trong pet space, hướng +X; viền silhouette
  vẽ cuối. Scale hình pet bằng `palette::kPetVisualScale`, không sửa radius JSON.

## 7. Build, test và preview

Môi trường xác minh: MSYS2 UCRT64 GCC 16.2.0, CMake 4.5.1, Ninja 1.13.2,
raylib 6.2.0 cài trên máy; nlohmann/json 3.11.3 đã có trong `build/*/_deps` qua
FetchContent (không phải package cài hệ thống). Giữ nguyên dependency hiện có.
Preset cần CMake >= 3.21 dù `CMakeLists.txt` khai báo minimum 3.16.

Chạy từ project root trong PowerShell:

```powershell
cmake --preset mingw-release
cmake --build --preset release
ctest --preset release
cmake --preset mingw-debug
cmake --build --preset debug
ctest --preset debug
.\build\release\ELYMON.exe
```

- Cache hiện tại: Release `ELYMON_DEV_TOOLS=OFF`, Debug `ON`. Không đổi âm thầm.
  Bật có chủ đích bằng `cmake --preset mingw-debug -DELYMON_DEV_TOOLS=ON`.
- CMake dùng `elymon_engine` chung cho game và test, glob `src/**/*.cpp` với
  `CONFIGURE_DEPENDS`; dependency thiếu sẽ tải fallback raylib 5.5/json 3.11.3.
- Test là **một CTest target** `elymon_tests`, chứa **223 checks**. Có test dữ liệu,
  world/collision, progression, mọi Q/E/F, R charge/cancel và Petrify; không thay
  thế việc xem animation, nghe âm, kiểm FPS hoặc chơi thử cân bằng.
- Bàn giao: build hai preset thành công (`ninja: no work to do`, incremental,
  không clean rebuild); CTest Release và Debug mỗi bản 223 checks, 0 failures.
- Preview: `--gallery` (trang 0–5), `--gallery-page 3` cận pet,
  `--gallery-page 5` icon, `--quickstart <pet_id>`, `--starter-select`.
- VFX/SFX Lab: `--vfx-lab red_fox` / `--vfx-lab cobra`; `[`/`]` đổi pet,
  Q/E/F/R cast, chuột phải basic, X Petrify, V demo, T slow motion, P pause,
  M mute, H ranges. `--lab-cast QEFR 300 --lab-every 60` hỗ trợ kiểm tra lặp.
- Lab dùng pet Lv 40 và tiêu Skill Point hợp lệ, không tự cho mọi kỹ năng max
  rank. Đây là lượt chơi tạm; không có save tiến trình.
- Ảnh: thêm `--shot "<absolute-path>.png" --shot-frame 420`; dùng thư mục
  `Claude outputs/` (git-ignored). Phải mở ảnh kiểm tra trước khi kết luận hình.
  Đã xem ảnh D3 Inferno và D4 Petrify lưu từ trước trong bước bàn giao; chưa chạy
  GUI/đo FPS/nghe âm mới trong phiên này.

## 8. Điểm chưa đồng bộ cần giữ lại để review

Đây là ghi nhận bàn giao, **không phải phê duyệt sửa gameplay**:

1. `PROGRESS.md` §2 vẫn ghi R luôn khóa; README còn ghi 30 skills/15 status.
   Thực tế là 32/16, R có ở Fox/Cobra. Các bảng cũ của Visual Overhaul và nhật ký
   còn chứa hướng minimal icon, outlined VFX và R/Mythical đã bị thay thế.
2. Tài liệu Git còn nói chủ dự án sẽ commit D4; thực tế HEAD là `a742d55`.
   Đoạn giới hạn cuối kế hoạch §9.3 nói âm chưa ai nghe, mâu thuẫn với xác nhận
   duyệt Cobra ngay đầu mục; không yêu cầu chủ dự án duyệt lại phần đã duyệt.
3. Kế hoạch §6.3 ghi Cobra R "Poison 3 stack". Code `Payload` -> `ApplyHit` ->
   `StatusEffects::Apply` áp dụng một lần, thêm một stack, giới hạn ba; mục tiêu
   chưa có Poison nhận một stack. Chưa tự quyết đây là lỗi code hay mô tả cũ.
4. Tài liệu ghi tối đa 16 voice toàn cục. Code giới hạn 16 one-shot và 8 loop
   riêng; `StartLoop` không qua `MakeRoom`, âm legacy cũng ngoài `active_`.
   Không coi stress log 18 voice là bằng chứng cap toàn cục hoạt động.
5. Quy tắc khóa hướng R cần đối chiếu khi pet đổi vị trí trong lúc tụ: code lưu
   điểm `chargeAim`, rồi tính lại hướng từ vị trí pet hiện tại. VFX quạt phun
   xuất phát ở miệng (offset radius * 0.8), hit cone xuất phát ở tâm pet.
   Đây là quan sát source để review đồng bộ D6; chưa tái hiện gameplay/đo sai lệch.
6. Chưa có QA D7 mới, save/load tiến trình, Y-sort thực thể hay polish HUD đầy đủ.
   Không coi ảnh cũ hoặc CTest xanh là xác nhận hết các giới hạn này.

Trước bàn giao Git sạch, không untracked, không remote. Nhánh hiện tại:
`phase-3.5h-d-complete-skill-vfx-sfx`; `master` ở `ca6c3f6`, nhánh
`phase-3.5h-b-pet-soul` ở `8051222`. File mới duy nhất của bước bàn giao là
`AGENTS.md`; chưa commit. Luôn kiểm tra lại Git ở phiên sau.
