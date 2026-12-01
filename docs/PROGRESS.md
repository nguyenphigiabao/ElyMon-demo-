# PROGRESS.md — Tiến độ thực tế ELYMON

**2026-12-01 — Bản demo Windows x64 v0.4.0-alpha đã đóng gói, chưa thử trên máy sạch.** `bash tools/package_release.sh` → `dist/ELYMON-v0.4.0-alpha-Windows-x64.zip` (2,8 MB; giải nén 7,1 MB, 420 file). Kèm `libraylib.dll`, `glfw3.dll`, `libwinpthread-1.dll`; libstdc++/libgcc tĩnh; không console; README.txt tiếng Anh + LICENSES. Version CMake 0.3.0 → 0.4.0 + hậu tố `alpha`, chân Main Menu "Version 0.4.0-alpha - Playable Demo" (trước: "Phase 1 Prototype"). Đã chạy từ thư mục giải nén ngoài source với PATH không có MSYS2: tìm đúng data, lưu/Continue/đóng cửa sổ lưu đều chạy. Không đổi gameplay. Chi tiết `docs/RELEASE_PACKAGING.md`.

**2026-12-01 — Phase 4C-3 Save/Load cho bản demo đã triển khai, chờ chơi thử.** Một save slot ở `%LOCALAPPDATA%\ELYMON\slot1.json` (version + checksum, ghi nguyên tử, `.bak`, file hỏng được dời sang bên). Lưu Player, túi 33 ô, Gold, pet + rank, seed, bố cục/đồng hồ xoay biome, công trình, rương, cối xay, túi đồ trên đất, sương mù bản đồ, trạng thái chết. Auto-save 60 s, Pause có Save Game và Save & Return to Menu, Main Menu có Continue và cảnh báo New Game, Death Screen mở nút lưu và tự lưu ngay sau hình phạt. Lượt dev không ghi save thật trừ khi có `--save-dir`. Release/Debug **1062 checks/bản, 0 failures**. Chi tiết `docs/SAVE_SYSTEM.md`, báo cáo `docs/PHASE_4_PLAN.md` §22. Chưa commit.

**2026-12-01 — Phase 4C-2 đã triển khai, chờ chơi thử.** 4C-1 đã commit tại `f52c91a`. B mở menu xây gai, tường, cối xay gió và rương. G mở rương 16 ô. Công trình và đồ đã cất được giữ khi người chơi chết hoặc biome xoay. Settings → General có Unlock FPS, áp dụng ngay và ghi vào cài đặt. Chi tiết triển khai và kiểm chứng ở `docs/PHASE_4_PLAN.md` §21. Lưu thế giới qua lần thoát game thuộc 4C-3.

**Mới nhất 2026-11-30 — Phase 4C-1 (vật phẩm, túi đồ 33 ô, hotbar 1–9, cung tên, vật phẩm rơi từ thú), chờ chủ dự án duyệt.** 4B đã commit (`24a36e6`, `2169bf8`). Chủ dự án yêu cầu "qua nốt phần tiếp theo" = 4C; 4C chia 4C-1 (lượt này), 4C-2 công trình (Spike, Wall, Windmill, Chest + bảo vệ công trình), 4C-3 Save Foundation — chỉ làm khi chủ dự án yêu cầu. Kèm yêu cầu mới: chạy game test trên màn hình laptop (`--monitor laptop`, luôn dùng). Đã làm: `core/Inventory` (19 vật phẩm, một vùng chứa 33 ô: hotbar 0–8 + ba lô 9–32, Gold riêng, ô nhà của công cụ/táo/nỏ táo/cung, `data/items.json`), hotbar 9 ô (Q7 ô khoá gợi ý), màn hình túi đồ Tab không dừng thế giới (kéo thả, Shift-click, chia đôi, Sort, lọc, tab Statistics), túi đồ rơi trên đất khi đầy (Q6, 10 phút), Meat ăn hồi 30 HP, Bow (Lv 5, 40 Wood + 15 Stone; kéo 0,6 s, 10–22 + Attack Bonus, tầm 700) + Arrow (10 Wood + 2 Stone → 10), tên bay/cắm, 7 vật liệu thú rơi theo loài, Crafting 5 thẻ, 10 icon mới + túi đồ, 3 âm cung. Release/Debug **992 checks/bản, 0 failures**; 779 FPS uncapped / 142 FPS capped. Báo cáo `docs/PHASE_4_PLAN.md` §20, thiết kế `docs/INVENTORY_DESIGN.md`. **Chưa commit.** Các dòng phía dưới là lịch sử.

**Mới nhất 2026-11-30 — Phase 4B-2 (19 loài còn lại, đủ 27 loài ở 6 biome) + tăng EXP, chờ chủ dự án duyệt.** Chủ dự án duyệt review lượt 2 của 4B-1 (chưa commit lượt đó; không yêu cầu commit), yêu cầu tăng EXP và "qua phần tiếp theo". **Tăng EXP:** chặt cây/khúc gỗ 3 → 6 EXP mỗi đơn vị, đào đá 5 → 10, cho pet ăn 25 → 40; hạ thú: player nhận **200%** EXP của con thú (trước 100%), pet hạ đòn cuối **250%** (trước 150%), assist **150%** (trước 90%). **4B-2:** 19 rig SVG (`tools/gen_wildlife2_svg.py`): dạng hoang của Snowy Owl, Pangolin, Cobra, Cheetah, Otter (rig Spirit đổi sang màu tự nhiên, bỏ hiệu ứng nguyên tố); Reindeer, Snow Wolf, Polar Bear, Hyena, Wildcat (từ họ hàng 4B-1, thêm bờm cổ, tai tròn, đốm, chóp tai...); Bat, Spider, Scorpion, Crab, Sea Turtle, Crocodile, Salamander, Magma Beetle, Cinder Toad (dáng mới). Đòn xa mới: **phun than** (Salamander, Cinder Toad) và **bắn tơ làm chậm** (Spider), có vạch ngắm, đạn bay, âm `wild/spit`, `wild/web`; thú bắn xa giữ khoảng cách. Thú elite vùng ngoài theo độ hiếm của gấu/hổ/sư tử (Polar Bear, Crocodile, Magma Beetle: 1 tổ, 5 phút). Tổ thú hung dữ tránh landmark cuối đường mòn. Toàn bản đồ: 283 tổ / 474 con. Release/Debug **955 checks/bản, 0 failures**; 795 FPS uncapped / 142 FPS capped, khởi động ~3 s. Báo cáo `docs/PHASE_4_PLAN.md` §19. **Chưa commit** (review lượt 2 + 4B-2). Các dòng phía dưới là lịch sử.

**Mới nhất 2026-11-30 — Review 4B-1 lượt 2: chủ dự án yêu cầu 4 thay đổi, đã làm, chờ duyệt.** 4B-1 lượt đầu đã commit tạm `24a36e6` theo yêu cầu; lượt này **chưa commit**. (1) Thỏ, hươu, cáo hoang **không chạy khi thấy người chơi/pet**, chỉ chạy khi bị tấn công. (2) Thú lớn cấp cao: **Bear** và **Tiger** ở Verdant, **Lion** ở Golden Dunes (chủ dự án chọn) — elite, HP 850–1100, sát thương 26–30, EXP 360–420, Gold 16–20, Shard 30–35%, mỗi vùng 1 tổ (sói 3, lợn 9), respawn 300 s, tổ cách trại ≥ 3000; hổ có đòn **vồ** (Pounce) với làn cảnh báo; tên vàng + thanh máu lớn luôn hiện; 3 rig SVG mới. (3) EXP pet tăng: hạ đòn cuối **150%** (cũ 100%), assist **90%** (cũ 60%) EXP của con thú (`data/wildlife.json` rules `petKillExp/petAssistExp`). (4) Bản đồ **diện tích ×2** (chủ dự án chọn): 14 400² → **20 400²**, Verdant bán kính 3700 → 5230, khoảng cách vùng ngoài và số hồ/đảo/kênh dung nham/chỗ lội theo tỉ lệ, kích thước hồ/sông giữ nguyên, mật độ prop giữ nguyên (351 cây, 301 đá, 38 hồ, 6 đảo, 23 762 prop; 118 tổ / 189 con). Sửa thêm lỗi cũ: giữa kênh dung nham chưa đủ sâu nên đi xuyên được — nay chặn đúng (R2). Release/Debug **949 checks/bản, 0 failures**; 965 FPS uncapped / 142 FPS capped, khởi động ~2,4 s, RAM ~217 MB. Báo cáo `docs/PHASE_4_PLAN.md` §18. Các dòng phía dưới là lịch sử.

**Mới nhất 2026-11-29 — Phase 4B-1 (hệ thống Wildlife + 5 loài Verdant + Player Death & Respawn), chờ chủ dự án duyệt.** 4A (4A-1, 4A-2, rotation) đã được duyệt và commit `32adebb`; 4B-1 **chưa commit**, trên nhánh `phase-4a-world-biomes`. Đã làm: `data/wildlife.json` (24 loài, 5 loài Verdant bật: Rabbit, Deer, Wild Fox ★, Wild Boar, Wolf; 19 loài còn lại chờ art ở 4B-2), thú hoang là `Unit` loại `Wild` (pet/skill/status đánh trúng như mục tiêu thường), `systems/WildlifeSystem` (tổ theo vùng chỉ tồn tại khi vùng hiển thị biome của loài: 66 tổ / 107 con ở Verdant; AI Idle/Wander/Rest/Flee/Chase/Attack/Return/Leaving; passive bỏ chạy, neutral đánh trả, aggressive săn theo bầy; trại an toàn 900; leash; LOD 2400/4200; sinh lại ngoài tầm nhìn; khi xoay biome thú của biome cũ rời đi an toàn, biome mới sinh dần), đòn cắn/húc có telegraph đỏ, player đánh thú bằng tay/công cụ, thưởng EXP/Gold/Shard (pet kill 100%, assist 60%, không nhận cả hai), Player Death (Lv 1, EXP 0, mất Inventory/Gold/công cụ, phạt một lần) + Death Screen (LOST/KEPT, RESPAWN, nút lưu khoá tới 4C) + hồi sinh ở trại với 5 s bảo vệ, 5 rig SVG mới (`tools/gen_wildlife_svg.py`), 11 âm tổng hợp (`systems/WildlifeAudio`), Graphics Preview trang 8 "Wildlife", cờ `--spawn-wild`, `--die-at-frame`. Release/Debug **917 checks/bản, 0 failures**; 938 FPS uncapped / 142 FPS capped khi đi bộ trong rừng có thú. Mọi số liệu thú là số thử. Báo cáo `docs/PHASE_4_PLAN.md` §17, thiết kế `docs/WILDLIFE_DESIGN.md`. 4B-2 (19 loài còn lại) chỉ làm khi chủ dự án yêu cầu. Các dòng phía dưới là lịch sử.

**Mới nhất 2026-11-29 — Phase 4A: chủ dự án đã duyệt nền tảng Dynamic Biome Rotation ("Duyệt rotation").** Toàn bộ 4A (4A-1, 4A-2, rotation) vẫn chưa commit; 4B chỉ bắt đầu khi chủ dự án yêu cầu. Nội dung lượt rotation: Chủ dự án duyệt R1–R8 theo đề xuất. Đã làm: 6 vùng cố định + bảng gán biome theo seed/chu kỳ (Coast cố định với biển; mỗi lần xoay mọi biome khác đổi vùng), va chạm nước thống nhất và không đổi khi xoay (băng không còn đi được, dung nham chặn như nước sâu), lớp sinh thái dựng lại theo vùng trên luồng phụ trong 60 s cảnh báo, chuyển tiếp 6 s loang theo noise (nền, prop mọc/tàn, ánh sáng, hạt, âm), cây/đá chính của mỗi biome cho Wood/Stone với số liệu node hiện tại (táo chỉ từ cây Verdant), node đang khai thác được giữ lại, prop mới chờ chỗ trống, vùng bảo vệ (trại, Training Ground, landmark), HUD "Next Biome Shift mm:ss" + cảnh báo + "Entering <biome>", minimap/World Map vẽ lại theo bố cục mới, Graphics Preview hàng xem trước bố cục, công cụ dev (F1/F2/F4/F5 ở build dev; `--rotation-interval/-index`, `--rotate-at-frame`, `--rotation-freeze`; F3 hiện bố cục + vùng bảo vệ). Release/Debug **870 checks/bản, 0 failures**. Một lần xoay thật: 142 FPS, frame dài nhất 8,1 ms. Báo cáo `docs/PHASE_4_PLAN.md` §16. **Chưa commit** (4A-1 + 4A-2 + rotation). Các dòng phía dưới là lịch sử.

**Mới nhất 2026-11-29 — Quyết định bổ sung Phase 4 + phân tích Dynamic Biome Rotation (chỉ tài liệu, chưa sửa code).** Chủ dự án chốt Q3 (chết: Player Lv 1/EXP 0, mất Inventory/Hotbar/trang bị, Gold 0; giữ pet, công trình, Chest, world, timer, settings; Death Screen ở 4B, nút lưu khoá tới 4C), Q8 (Save Foundation ở 4C, mỗi subphase mở rộng save) và **Dynamic Biome Rotation** (xáo vị trí 6 biome mỗi 12 phút, cảnh báo 60 s, chuyển 5–8 s; thay câu "không đổi biome theo thời gian" của prompt gốc). Đã viết phân tích khả thi + thiết kế (vùng cố định + bảng gán theo seed/chu kỳ, địa hình/va chạm không đổi, sinh thái sinh lại rải rác, chuyển tiếp loang) và 8 điểm cần chốt R1–R8: `docs/PHASE_4_PLAN.md` §14–§15; `docs/ROADMAP.md` mới. 4A-2 vẫn chờ duyệt; 4A-1 + 4A-2 chưa commit. Không đổi code/game ở lượt này.

**Mới nhất 2026-11-29 — Phase 4A-2 (5 biome còn lại + World Map), chờ chủ dự án duyệt.** Chủ dự án duyệt 4A-1 (tiếng suối 0,42 → 0,30) và yêu cầu làm tiếp. Đã làm trên cùng nhánh `phase-4a-world-biomes` (4A-1 + 4A-2 **chưa commit**): Frozen Tundra, Shadow Woods, Golden Dunes, Azure Coast, Inferno Highlands với chuyển tiếp mềm (trọng số biome), shader nền 6 biome (tuyết, rừng tối phát quang, cồn cát gợn gió + đất nứt, bãi biển + sóng, bazan khe dung nham), nước theo biome (hồ băng đi được, đầm lầy, ốc đảo, biển + 4 đảo có bãi cạn, hồ/kênh dung nham chặn đường), sông nối từ hồ băng ra biển, đường mòn tới landmark mỗi biome, biên thế giới tự nhiên. 26 loại scenery dữ liệu hoá (`world/Scenery`) với art vector riêng (`src/gfx/BiomeArt.inc`), hạt môi trường (tuyết, đom đóm, bào tử, cát bay, tàn lửa, tro, hải âu), tông ánh sáng từng biome, âm nền + tiếng điểm xuyết từng biome, World Map (M) có sương mù khám phá + thông báo "Discovered", minimap/HUD màu theo biome. Verdant giữ nguyên (175 cây/150 đá/75 khúc gỗ). Release/Debug **832 checks/bản, 0 failures**; 895–1064 FPS uncapped, 140 FPS capped. Báo cáo `docs/PHASE_4_PLAN.md` §13. Các dòng 4A-1 bên dưới là lịch sử.

**Mới nhất 2026-11-29 — Phase 4A-1 (hạ tầng world v2 + Verdant Forest mẫu): chủ dự án đã duyệt ("map đẹp"), chỉ yêu cầu tiếng suối nhỏ hơn một chút → bed `ambient/stream` 0,42 → 0,30 (recipe không đổi). Build + CTest lại 762 checks/bản đạt; âm lượng mới chưa nghe lại.** Chủ dự án duyệt kế hoạch `docs/PHASE_4_PLAN.md` "theo đề xuất" (Q1–Q15; Q3 Player death và Q8 khung save chưa có đề xuất nên vẫn mở, không ảnh hưởng 4A). Nhánh mới `phase-4a-world-biomes` (từ `6f462b9`). Đã làm: bản đồ 14 400², `world/Terrain` (biên Verdant hữu cơ, 3 hồ, sông có 3 chỗ lội, đường mòn + bãi trại, rừng cụm/đồng cỏ, trường 6 biome), va chạm nước sâu/biên, shader nền `render/TerrainRenderer`, prop mới (bạch dương, bụi berry, sậy, lá súng, đá kê, rừng rậm biên), lá rơi + bướm, âm môi trường (gió/suối/chim, pool riêng của mixer), minimap tạm, Graphics Preview trang 7 "Biomes", `--view`. Giữ 175 cây/150 đá/75 khúc gỗ và mọi số liệu gameplay; luật mới duy nhất: nước sâu và biên rừng chặn đường. Release/Debug **762 checks/bản, 0 failures**; 142,5 FPS capped, 914 FPS uncapped (D7: 1109). Chi tiết `docs/PHASE_4_PLAN.md` §12, `docs/WORLD_BIOME_DESIGN.md`. **Chưa commit**; 4A-2 chỉ bắt đầu khi chủ dự án yêu cầu. Các dòng "không mở Phase 4" bên dưới là lịch sử.

**Mới nhất 2026-11-29 — D7 Final QA & Optimization (chủ dự án duyệt và yêu cầu commit):** baseline A–F 60 lượt (capped 140–144 FPS mọi kịch bản; uncapped 815–1109 FPS ≈ 0,9–1,2 ms/frame; không có nút cổ chai), phiên dài 750 s không tăng RAM, UBSan + `_GLIBCXX_ASSERTIONS` sạch. Sửa 5 lỗi: thu nhỏ cửa sổ làm game đứng còn âm lặp vẫn kêu, SFX Volume chưa tác động âm đang phát/tạm dừng, voice tạm dừng bị giành, lượt `--shot`/`--bench` ghi đè `saves/settings.json`, chú thích Gallery. Tối ưu: tổng hợp âm đa luồng (643 → ~354 ms, giống từng sample). Không đổi gameplay/balance/VFX/recipe. Release/Debug **719 checks/bản, 0 failures**. Chưa chạy lại đủ A–F sau sửa (chủ dự án dừng để commit). Chi tiết: `docs/D7_QA_REPORT.md`, `docs/PERFORMANCE_BENCHMARK.md`. Không mở Phase 4/Mythical. Các dòng D6 "chờ review" bên dưới là lịch sử.


**Mới nhất 2026-11-29 — D6 Combat Synchronization:** chủ dự án xác nhận D5 xong (commit `a633f3c`) và yêu cầu D6. Đã audit, sửa lỗi đồng bộ (âm khi mở menu/pause/về Main Menu, mixer cap + limiter, cue trùng, passive aura, animation tụ lực, KO/hồi sinh, HUD casting, tooltip, Starter Select). Release/Debug 629 checks/bản, 0 failures; 139–142 FPS ở Ultra. **Chưa commit, chờ chủ dự án review; chưa mở D7/Phase 4.** Chi tiết: `docs/SKILL_VFX_SFX_PLAN.md` §9.4. Các ghi nhận "D6 chưa mở" bên dưới là lịch sử.


**Chốt review 2026-11-29:** chủ dự án đã duyệt bản cuối và yêu cầu commit. D5-B/C/D (Otter/Pangolin/Cheetah, VFX/SFX/Ultimate), hỗ trợ hồi máu/khiên/DEF, HUD khiên bo tròn liền HP và R Pangolin choáng1/1,2/1,4s được duyệt để ghi Git. Release/Debug581 checks/bản,0 failures. Các dòng chờ review/chưa commit phía dưới là lịch sử; không tự mở D6/D7.


**Review tiếp 2026-11-29:** chủ dự án duyệt các thay đổi ba pet ở §9, yêu cầu khiên liền mạch/bo tròn và R Pangolin choáng lâu hơn một chút. Đã ghép HP/khiên vào cùng silhouette capsule (HUD và thanh trên đầu); tăng Shock R Pangolin lên1/1,2/1,4s (+0,2s/rank). Build Release/Debug và CTest581 checks/bản,0 failures; đã xem ảnh Otter/Pangolin. Chưa commit.


**Revision chủ dự án 2026-11-29 (§9 báo cáo D5):** tăng bong bóng/sỏi Q/E/F/R theo yêu cầu; F Otter hồi máu kèm khiên, R rộng240/tầm560; E Pangolin chia khiên/DEF cho player trong450, R quạt110° tầm340/370/400; R Cheetah5s,11/13/15 đợt đánh mọi địch trong vùng, damage40/50/60 +30%ATK/đợt, Shock0,55s. HUD/thanh trên đầu hiển thị khiên xám từ lượng hấp thụ thật. Các thông số tăng là bản cân bằng thử theo yêu cầu, chờ review. Release/Debug581 checks/bản,0 failures. Chưa commit.


**Cập nhật 2026-11-29 — D5-B/C/D:** chủ dự án yêu cầu làm trọn Basic/Passive/Q/E/F/R Otter, Pangolin và Cheetah trong cùng lượt, thay giới hạn dừng từng pet trước đây. Ba R đã chốt trong chat; Pangolin đổi thành Earthen Rupture quạt phía trước. Đã triển khai để review, chưa commit. Release/Debug:520 checks/bản,0 failures. Chi tiết báo cáo D5 §8. D5-A đã commit `14e77d5`; các dòng chờ commit/không mở D5-B bên dưới là lịch sử. D6/D7 chưa mở.


**Chốt review 2026-11-28:** chủ dự án xác nhận âm Basic/F mới đạt ("Oke perfect r") và yêu cầu commit. Q/E/R Ice và R Fox đã được duyệt ở các lượt trước. D5-A được duyệt để ghi Git; không mở D5-B/C/D/D6/D7. Release/Debug:343 checks/bản,0 failures. Các dòng chờ review/chưa commit bên dưới giữ lịch sử từng lượt.

Tiến độ **đã kiểm tra trên mã nguồn và bản build thật**, đối chiếu roadmap `GAME_DESIGN.md` §30 và Design Update 1 §9.
Nhật ký chi tiết các phase cũ: `DEVELOPMENT.md`. Kế hoạch đồ họa: `docs/VISUAL_OVERHAUL_PLAN.md`. Quy tắc mỹ thuật: `docs/ART_DIRECTION.md`.

**Cập nhật:** 2026-11-28.
- **Mới nhất — âm Basic/F Owl:** chủ dự án đã nghe và duyệt Q/E/R ở lượt trước, yêu cầu F và đánh thường cũng là tiếng băng nứt. Đã sửa7 recipe Basic/F và status đi kèm;26 biến thể Q/E/R/nền dùng chung giữ nguyên từng sample. Chỉ đổi `IceAudio.cpp` và tài liệu, không đổi hình/gameplay/Fox. Release/Debug343 checks/bản đạt; mẫu WAV/bằng chứng ở báo cáo D5 §7. Chờ review Basic/F mới, chưa commit.
- **Lượt mới nhất — chỉ Q/E/R Ice + cọc băng R:** chủ dự án duyệt R Fox và F Owl; không chỉnh hai phần này. Đã thay lớp nốt ngân Q/E/R bằng các tiếng nứt/vỡ/vụn bất quy tắc, tách âm status để bảo toàn F; R thêm24 cọc chạm sát viền, không đổi radius/hitbox. Release/Debug **343 checks/bản, 0 failures**, đã xem ảnh. Đối chiếu sample xác nhận23 biến thể F/Basic/status cũ giữ nguyên. Hai video YouTube tham chiếu không tải được, **chưa nghe/đối chiếu**, âm mới vẫn chờ review. Chi tiết và files: báo cáo D5 §6. Chưa commit; dừng trước D5-B.
- **Revision Owl + Fox theo phản hồi mới của chủ dự án:** đã sửa mất tiếng Basic/Q/E Ice do filter tạo NaN; R/Freeze có tiếng nứt/vỡ nhiều lớp riêng. Glacial Bloom bung quanh cú, bán kính180/200/220. Inferno phóng cầu lửa thẳng tầm620, nổ170/190/210 và đốt mục tiêu/đất/vật cản7s. Vật cản cháy về hình ảnh, không bị phá/hái tự động. Build Release/Debug và CTest **328 checks/bản, 0 failures**; đã xem hình R tự tâm, đạn bay/nổ, lửa trên vật cản và vùng cháy cuối vòng đời. VFX Owl trước revision đã được chủ dự án đánh giá đạt; âm và hai R chỉnh sửa chờ chơi/nghe review. [Thông số, file và bằng chứng](D5_REMAINING_PETS_AUDIT.md#5-revision-theo-phản-hồi-chủ-dự-án--2026-11-28). Các kết quả276 checks/số đo D5-A bên dưới thuộc bản trước revision. Chưa commit/merge/push.
- **D5-A Snowy Owl: bản triển khai chờ chủ dự án review.** Basic/Passive/Q/E/F VFX/SFX mới và R Glacial Bloom với số liệu đã duyệt trong chat; 10 SVG VFX, icon R, 13 recipe Ice, replay/Freeze/profile trong Lab. Release + Debug: 276 checks mỗi bản, 0 failures. Đã xem hình; chưa nghe SFX. Chưa có file CC0. [Báo cáo và kiểm kê bốn pet](D5_REMAINING_PETS_AUDIT.md). Dừng trước D5-B; D6/D7 chưa bắt đầu. Snapshot bảng Phase 3/5 bên dưới là lịch sử: hiện 33 skills/16 status, R có ở Fox/Cobra/Owl, Base học Lv10/25/40.
- Vòng 3 (Skill Icon Overhaul) đã được duyệt và commit (`8051222`).
- **Vòng 4 (3.5H-D, Skill VFX/SFX + Ultimate):**
  - D1 (audit + kế hoạch) xong; chủ dự án đã chốt 8 quyết định.
  - D2 (VFX & Audio Foundation) và D3 (Red Fox) xong, commit `74e47e7`.
  - **D4 (Cobra) xong và được chủ dự án duyệt (2026-11-28):** "chiêu thức rất đẹp", "sound effect rất hay, hiệu ứng hóa đá cũng rất hay".
  - Còn mở: số liệu Petrifying Venom (và Inferno) chờ chủ dự án chơi thử rồi chốt.
**Việc tiếp theo:** do chủ dự án quyết định.

---

## 1. Môi trường đã kiểm chứng (máy Windows của chủ dự án)

| Thành phần | Trạng thái |
|---|---|
| Compiler / build | GCC 16.2.0 (MSYS2 UCRT64), CMake 4.5.1, Ninja; preset `mingw-release` và `mingw-debug` |
| raylib | 6.2 (gói MSYS2, **không hỗ trợ SVG** → dự án có `gfx/SvgLite` riêng) |
| Build | release + debug: 0 lỗi, 0 cảnh báo (`-Wall -Wextra -Wpedantic`) |
| Test | `ctest --preset release` và `--preset debug` đạt (223 kiểm tra, `tests/test_main.cpp`) |
| Chạy | Cửa sổ 1766×993 trên màn 1920×1200. ~140 FPS khi cắm sạc; ~70 FPS khi chạy pin (do Windows giới hạn, không phải code) |
| Git | `master` = baseline `ca6c3f6`. Nhánh `phase-3.5h-b-pet-soul`: `f14ab47`, `eac2b75`, `41f609b`, `8051222` (Vòng 3). **Nhánh hiện tại `phase-3.5h-d-complete-skill-vfx-sfx`** (Vòng 4, tách từ `8051222`): `74e47e7` (D2 + D3); D4 do chủ dự án commit. Chưa merge, chưa có remote |

## 2. Đối chiếu roadmap

| Phase | Trong code | Trạng thái |
|---|---|---|
| 1 Core Engine | Đủ (window, loop, camera, Green Forest, collision, AssetManager, menu) | 🟢 |
| 2 Resources & Equipment | Đủ (gathering, respawn, crafting, hotbar, EXP/Level, tier) | 🟢 |
| 2.1 Design Update 1 (Apple, Apple Crossbow) | Đủ | 🟡 chờ chủ dự án chơi thử |
| 3 Starter Pets + DU1 (Skill Point, Pet EXP, feeding) | Đủ: FSM 7 trạng thái, 30 kỹ năng, 15 status, Training Ground | 🟡 checklist `DEVELOPMENT.md` §3D.6 chờ xác nhận |
| **3.5 Visual Overhaul** | Xem §3 | 🟡 đang làm |
| 4 Combat & Bosses | Chưa có quái/boss; chỉ có mục tiêu Training Ground (`UnitSystem`). `Unit::isBoss`, `Pet::KnockOut` đã sẵn | ⚪ **không bắt đầu khi chưa được yêu cầu** |
| 5 Evolution | Chỉ có nhãn giai đoạn theo level; R luôn khóa | ⚪ |
| 6 Extended Pets | Chưa có (phím P đã khai báo) | ⚪ |
| 7 World Expansion | Chỉ Green Forest (phím M đã khai báo) | ⚪ |
| 8 Final Polish | Chưa có Save/Load; HP player không xuống dưới 1; audio tổng hợp bằng code | ⚪ |

## 3. Phase 3.5 — Visual Overhaul

### 3.1 Lượt 1 (subphase 3.5A/B/C/E) — 🟢 xong
- **Nền tảng (3.5A):**
  - `docs/ART_DIRECTION.md`.
  - Helpers vector trong `gfx/Shapes`: `MakeEllipse`, `SmoothClosed`, `OffsetPolygon`, `ScaleAbout`, `ShadowTone`, `LightTone`.
  - `palette::kInk / kShadowTint / kPetVisualScale`; `DrawSpriteEx`.
  - **Graphics Preview** (`--gallery`) và các tham số dev; chụp màn hình tự động (`--shot`).
- **Player (3.5B):** tóc mái, mầm 2 lá, mắt to, ba lô + cuộn chăn xanh, tay màu da có vòng cổ tay xanh vẽ đè lên đầu, thân nhấp nhô khi đi.
- **Môi trường (3.5E):**
  - Cây là tán cụm lá có bóng riêng (3 biến thể: táo, hoa, sồi); bụi dạng cụm lá.
  - Đá là cụm nhiều mặt (biến thể có rêu).
  - Cây/bụi/đá không xoay; bóng đổ màu rừng.
- **Pet lượt 1 (3.5C):** bản procedural "classic", nay đã được thay ở Vòng 2 (vẫn giữ làm fallback `--pet-variant <pet>=classic`).

### 3.2 Vòng 1 — Visual Audit & Design Planning (3.5H-A) — 🟢 xong
- `docs/VISUAL_OVERHAUL_PLAN.md`:
  - nguyên nhân pet/icon/Fireball/particle/nguyên tố trông thiếu chuyên nghiệp;
  - kiểm kê 6 pet, 30 kỹ năng, 6 nguyên tố;
  - phân tích 3 ảnh tham khảo; các quyết định của chủ dự án.
- Git: khởi tạo repo, `.gitattributes` (LF), `.gitignore`, baseline commit.

### 3.3 Vòng 2 — Pet Soul Redesign (3.5H-B) — 🟢 xong, chờ chủ dự án duyệt 5 pet còn lại
- **Phương pháp mới:** pet vẽ bằng **SVG tự thiết kế** (Bézier, nhiều lớp cel shading clip theo silhouette), nướng thành texture ×6 lúc khởi động, ghép thành **rig nhiều bộ phận** và chạy animation procedural.
- **Red Fox:** làm 3 biến thể (A Ember Kit, B Blaze Runner, C Spirit Ember). **Chủ dự án chọn C**; C là mặc định (A/B vẫn xem được ở Graphics Preview trang 5).
- **"Spirit series" cho 6 pet** (mỗi loài một cấu trúc cơ thể riêng):

| Pet | Thiết kế | Chuyển động riêng |
|---|---|---|
| Red Fox – Spirit Ember (Fire) | Lông vàng hổ phách, mặt nạ kem, vạch đỏ trên má, đốm lửa trên trán, mắt ngọc lam, tai trong phát sáng, đuôi chẻ đôi đầu đỏ | Ngọn lửa trán chập chờn, tai lò xo, đuôi uốn |
| Snowy Owl – Frost Spirit (Ice) | Thân tròn không chân, túm tai tinh thể băng, chevron sương, đĩa mặt hình tim, mắt vàng, cánh rời đầu xanh băng | Cánh vỗ khi chạy, xòe khi cast; xoay đầu ±55° |
| Otter – Tide Spirit (Water) | Thân dài xanh, mặt nạ trắng, đệm ria lớn, mũi xanh đậm, vạch sóng aqua, giọt nước trên trán, mắt mật ong | Nảy tưng; đuôi bánh lái có giọt nước ở chóp |
| Pangolin – Grove Spirit (Earth) | Vảy xếp lớp với khe phát sáng hổ phách, rêu và hoa nhỏ, mõm dài, mắt ngọc bích, móng kem | Nặng, chậm; đuôi vảy 5 đốt |
| Cheetah – Storm Spirit (Lightning) | Thon, đốm, vệt điện xanh hai sườn, tia sét trên trán, vạch nước mắt, mắt xanh điện | Nhanh; đuôi 6 đốt quất mạnh, đầu đuôi có tia điện |
| Cobra – Venom Spirit (Poison) | Cuộn hai tầng, chevron vàng chanh, hoa văn "kính" phát sáng sau mang, mắt khe vàng chanh | Uốn lượn thay vì nảy; lưỡi thè định kỳ (nhanh hơn khi tấn công) |

- **Animation chung (chỉ hình ảnh):**
  - Thở, chớp mắt (đôi khi chớp đôi); đầu xoay trước, thân theo sau; ngó quanh khi đứng yên.
  - Tai lò xo: cụp khi chạy, dựng khi đánh, giật ngẫu nhiên.
  - Đuôi là chuỗi lò xo vẽ uốn cong; chân bước chéo; nảy và co giãn; đầu vươn khi đánh/cast.
  - Mắt focus khi tấn công/cast, happy khi lên cấp.
- **HUD và màn chọn pet** dùng rig mới (`render/PetPortrait.h`, `DrawPetRigStill`).
- **Gameplay không đổi** (bán kính va chạm, AI, kỹ năng, chỉ số). `ctest` đạt.
- **Ảnh** (trong `Claude outputs/`, không nằm trong git):
  - `p35hb_spirit_pets_closeup.png`, `p35hb_spirit_pets_1x.png`, `p35hb_starter_select.png`;
  - `p35hb_ingame_{fox_a,fox_b,fox_c,snowy_owl,cobra}.png`;
  - `p35hb_fox_variants_overview.png`, `p35hb_fox_3x_*.png`.

### 3.4 Vòng 3 — Skill Icon Overhaul (3.5H-C) — 🟢 xong, chờ chủ dự án duyệt
- **Yêu cầu mới của chủ dự án** (thay cho hướng "glyph minimal" cũ):
  - Icon minh họa cartoon fantasy vector: cel shading nhiều lớp, viền ink, một chủ thể rõ cho mỗi kỹ năng.
  - Không dùng hình hình học sơ sài.
  - Làm lại cả khu Skill HUD.
- **Quy trình:**
  - Red Fox làm trước và chủ dự án đã khen: "đẹp, có hồn, chỉn chu".
  - Sau đó làm 5 pet còn lại cùng phong cách.
- **Kỹ thuật:**
  - `gfx/SvgLite` có thêm **layer** (`<g data-layer>`): mỗi bộ phận được vẽ ra target riêng rồi ghép lại, nên bóng clip không lem sang bộ phận khác. Thêm hàm `RasterizeToImage`. SVG pet cũ không bị ảnh hưởng.
  - `gfx/SkillIcons` ghép **plate** nền (`assets/svg/icons/plates/<nguyên tố>_<square|round|basic>.svg`) với hình minh họa (`assets/svg/icons/skills/<id>.svg`).
    - Vẽ ở 768 px rồi thu nhỏ còn 384 px để khử răng cưa.
    - Vẫn dùng id sprite `icons/skills/<id>`, nên HUD, màn chọn pet, tooltip và gallery tự nhận icon mới.
    - Kỹ năng không có SVG thì dùng icon procedural cũ làm fallback.
  - Icon Red Fox và plate lửa được vẽ tay. 25 icon còn lại và 15 plate do `tools/gen_skill_icons.py` sinh ra (sửa trong script rồi chạy lại).
- **Hình dạng ô:** Q/E/F/R vuông bo góc, Passive tròn, Basic vát góc.
- **30 icon:**

| Pet | Basic | Passive | Q | E | F |
|---|---|---|---|---|---|
| Red Fox | Tia lửa hình giọt | Dấu chân cáo trên ngọn lửa | Cầu lửa có đuôi sao chổi 3 lưỡi | Quạt lửa có dải nhiệt | Đầu cáo Spirit Ember lao + vệt lửa |
| Snowy Owl | Lông vũ băng đầu tinh thể | Tinh thể tuyết 6 cánh | Mũi băng nhiều mặt + mảnh vụn | Luồng gió xoắn ốc | Nền băng lục giác nứt + 3 cột tinh thể |
| Otter | Bong bóng nước | Giọt nước mang dấu cộng | Cầu nước + đuôi sóng | Sóng cuộn có bọt + dấu cộng | Khiên nước |
| Pangolin | Cục đá có bụi | Các hàng vảy giáp có khe hổ phách | Tảng đá rêu + mây bụi | Khiên đá nhiều lớp + ngọc hổ phách | Mặt đất nứt, đá bắn lên |
| Cheetah | 3 vết vuốt điện | Tia sét + vệt tốc độ | Đầu báo lao + vệt sét | Tia sét nối 3 điểm | Lõi điện bung tia |
| Cobra | Giọt nọc bay | 2 nanh nhỏ nọc | Cầu độc nhỏ giọt | Vũng độc sủi bọt | Mắt rắn khe dọc |

- **Skill HUD** (module mới `ui/SkillSlot`, dùng chung cho HUD và Graphics Preview):
  - Khung bezel 2 tông có viền ink. Nhãn phím Q/E/F/R ở góc trên trái.
  - Rank hiện bằng các vạch dưới ô. Nút + là đồng vàng.
  - Ô kỹ năng chưa học hiện màu xám (shader), kèm chip "Lv N" nếu chưa đủ level.
  - Ô R khóa có ổ khóa vẽ mới.
  - Rê chuột vào ô thì ô nhô lên và phát sáng theo màu nguyên tố. Khi đang ngắm, viền chuyển vàng và nhấp nháy.
  - Tooltip có icon và đường kẻ theo màu nguyên tố.
- **Cooldown:**
  - Lớp tối quét theo chiều kim đồng hồ.
  - Icon chỉ bị khử màu một phần nên vẫn nhận ra được.
  - Số đếm ngược; dưới 1 giây thì hiện số thập phân màu vàng.
  - Lúc hết cooldown có hiệu ứng chớp sáng.
- **Giữ nguyên:** phím, vùng bấm nút +, nâng rank, gameplay, `skills.json`.
- **Graphics Preview trang 6 "Skill Icons"** (`--gallery-page 5`):
  - Đủ 6 pet × 5 icon, kèm ô HUD cỡ thật ở các trạng thái Q sẵn sàng, E cooldown, F chưa học, R khóa.
  - Phím **G**: grayscale test. Phím **Z**: xem một pet ở 256 px và 48 px. Phím **1–6**: chọn pet.
- **Cờ dev mới:**
  - `--hud-demo 1|2`: pet Lv 12, Q/E/F đã học, Q và F đang cooldown; số `2` để Q còn dưới 1 giây.
  - `--ui-mouse X Y`: cố định vị trí chuột của UI để chụp hover/tooltip.
  - `--shot-crop X Y W H [k]`: chỉ chụp một vùng màn hình, phóng to k lần.
  - `--gallery-pet n`, `--gallery-gray`: chọn pet và bật grayscale test cho trang Skill Icons.
- **Kiểm tra:**
  - Build release và debug không lỗi, không cảnh báo. `ctest` đạt ở cả hai bản.
  - 143 FPS trong game.
  - Grayscale test: cả 30 icon vẫn phân biệt được khi tắt màu.
- **Ảnh** (trong `Claude outputs/`):
  - Toàn bộ icon: `p35hc_icons_all.png`, `p35hc_icons_grayscale.png`.
  - Từng pet ở 256 px: `p35hc_focus_0..5.png`.
  - Cận cảnh HUD: `p35hc_hud_fresh.png` (chưa học/Lv/+), `p35hc_hud_cooldown.png`, `p35hc_hud_cooldown_tenths.png`, `p35hc_hud_hover_tooltip.png`.
  - Toàn màn hình: `p35hc_ingame_cobra.png`, `p35hc_starter_select.png`.
  - So sánh với trước: `p35hc_before_hud.png`, `p35hc_before_icons.png`.

### 3.5 Vòng 4 — Skill VFX, SFX & Ultimate (3.5H-D) — 🟡 D1–D4 xong
**D4 — Cobra (chi tiết: kế hoạch §9.3) — 🟢 đã duyệt hình, animation, âm thanh và hiệu ứng hóa đá (2026-11-28):**
- **R Petrifying Venom** (dạng Base, Lv 10/25/40): tụ lực 0.35 s (cùng quy tắc hủy như Inferno), rồi phun quạt nọc 80°, tầm 320/340/360; sát thương 70/105/140 + 70% ATK, Petrify 1.2/1.4/1.6 s, Poison; cooldown 60/54/48 s. Số liệu theo bảng §6.3, **chờ bạn chơi thử rồi duyệt**.
- **Petrify hoàn chỉnh:** vỏ đá nhiều mặt có viền ink, tinh thể mọc lên, rêu nọc ở chân; đá rung và nứt phát sáng nọc trong 0.5 s cuối; vỡ thành mảnh đá + bụi + tinh thể; âm hóa đá và âm đá vỡ. Gameplay Petrify giữ nguyên như D2.
- **VFX v2 cho cả bộ Cobra** (nhóm "chất lỏng": nọc xanh chanh, viền tím đậm để tách khỏi nền cỏ, bọt tím, sương nhiều lớp):
  - Venom Shot: giọt nọc rung lắc + vệt giọt thu nhỏ, trúng thì bắn tóe + giọt + vết nọc.
  - Toxic Touch / Poison: bọt độc nổi lên, phồng rồi vỡ (số bọt theo stack), giọt nọc nhỏ dưới mục tiêu.
  - Poison Orb: cầu nọc sóng sánh có bọt tím bên trong, nhỏ giọt khi bay; nổ = bắn tóe nở easeOutBack, vòng nhầy, giọt và dòng nọc văng tới đúng bán kính, sương, bọt, vũng nọc.
  - Toxic Pool: vũng nọc nở ra đúng bán kính, mặt "thở" như chất lỏng, gợn lan, bọt sủi/vỡ, sương bò sát đất; âm lặp sủi bọt suốt thời gian vũng tồn tại.
  - Venom Curse: dòng nọc từ miệng tới mục tiêu, mắt rắn khe dọc mở trên mục tiêu, sương tím quấn quanh trong suốt thời gian nguyền.
  - Petrifying Venom: Cobra ngóc đầu bành mang khi tụ, nọc bị hút từ cả quạt về miệng; khi phun: 3 dòng nọc chính + dòng phụ lấp quạt, màn sương, giọt, bắn tóe dọc mép quạt thật, vũng nọc, rung mạnh.
- **SFX:** 14 âm Cobra tổng hợp riêng (rít rắn có rung, giọt nhầy, bọt, sủi, đá kết tinh, đá vỡ). Không dùng lại âm lửa. Chủ dự án đã nghe và duyệt, nên không cần thay bằng CC0.
- Kiểm tra:
  - 223 test đạt (thêm 14); build release và debug 0 cảnh báo.
  - Stress test (Q+E+F+R mỗi giây): Cobra 142 FPS / 551 hạt, Red Fox 140 FPS / 372 hạt.
  - Red Fox không đổi (ảnh so sánh).
  - Ảnh: `Claude outputs/d4/`.
  - Chủ dự án đã xem animation và nghe âm trong VFX Lab.

**D3 — Red Fox (chi tiết: kế hoạch §9.2):**
- **R Inferno** (dạng Base): tụ lực 0.35 s theo quy tắc đã duyệt (hard CC → hủy, cooldown 2 s; hạ gục → hủy, cooldown 0); phun trào vòng lửa + đất cháy 3 s.
- **VFX v2 cho cả bộ Red Fox:**
  - Flame Shot (cầu lửa nhỏ), Burn trên mục tiêu (ngọn lửa sprite), Fireball (sao chổi nhiều lớp + nổ bông lửa + vết cháy).
  - Flame Wave (nón lưỡi lửa đúng tầm), Blazing Dash (vệt lửa + đất cháy), Inferno (tụ, phun trào, vòng cháy).
  - Sprite lửa đủ màu, 3 khung chập chờn.
- **SFX:** 11 âm lửa tổng hợp riêng, không còn tiếng `Swing` chung. **Chưa tải CC0**: chờ bạn nghe bản tổng hợp trước.
- Kiểm tra:
  - 209 test đạt; build release và debug 0 cảnh báo; ~140 FPS.
  - Ảnh: `Claude outputs/d3/`.
  - Animation chỉ xem qua ảnh tĩnh, âm thanh chưa ai nghe.

**D2:**
**D2 (chi tiết: kế hoạch §9.1):**
- **Gameplay đã duyệt:**
  - R mở khóa ở **Lv 10 / 25 / 40**, không cần Mythical.
  - Status mới **Petrify** (hard CC, tối đa 3 s, boss ngắn hơn 70%).
  - Khóa dữ liệu `chargeTime`.
- **VFX v2:**
  - Hạt có texture từ atlas, blend alpha/additive, đường cong màu/alpha/size, trọng lực, kéo giãn, pop-in.
  - Emitter burst và liên tục, decal mặt đất, shockwave, 4 lớp vẽ, pool 3 000 hạt.
  - VFX Quality Low → Ultra.
- **Rung màn hình:** chỉ khi vẽ, Settings On/Off + Intensity.
- **Âm thanh:**
  - Sound bank theo tên (file CC0 hoặc tổng hợp), biến thể, alias đa âm, 16 voice có ưu tiên.
  - Cooldown theo tên, âm theo khoảng cách + pan, âm lặp có fade, mute.
  - Master / SFX / Music; bộ tổng hợp `SfxSynth`.
  - `docs/AUDIO_ASSET_MANIFEST.md`.
- **Settings:** 2 cột, thanh trượt, **lưu `saves/settings.json`**.
- **VFX Lab:** `--vfx-lab [pet]`.
- Kiểm tra:
  - 200 test đạt (thêm 13). Build release và debug 0 cảnh báo. 141 FPS trong VFX Lab.
  - Ảnh: `Claude outputs/p35hd_d2_lab_demo_a.png`, `_b.png`, `p35hd_d2_settings.png`.
- **Kỹ năng trong game vẫn dùng hiệu ứng và âm cũ** cho đến khi từng pet được làm lại (D3: Red Fox).

**D1:**
- Kế hoạch đầy đủ: `docs/SKILL_VFX_SFX_PLAN.md`.
- **Kết quả audit:**
  - Hạt chỉ có hình tròn hoặc vuông, mọi kỹ năng dùng chung `Burst` và chỉ đổi màu.
  - Không có blend additive, emitter, trail hay decal.
  - **Mọi lần dùng Q/E/F phát cùng tiếng `Swing`**. Đòn đánh thường, va chạm và vùng đất không có âm thanh.
  - R chưa có kỹ năng nào (`"R": ""`) và bị chặn bởi `NeedsMythical`. Mốc R hiện là 40/45/50.
- **Đề xuất chờ duyệt:**
  - 6 Ultimate: Inferno, Petrifying Venom, Glacial Bloom, Tidal Surge, Earthen Bastion, Thunderstorm.
  - Mốc mở khóa R (đề xuất 15/30/45, không cần Mythical).
  - Phong cách VFX hai nhóm: năng lượng/chất lỏng không viền ink + glow; vật rắn có viền ink.
  - Nguồn âm thanh, Settings mới.
- Ảnh tham khảo của chủ dự án được phân tích ở §3 của kế hoạch.
- **Game không thay đổi ở D1.**

## 4. Kiến trúc đồ họa hiện tại (tóm tắt)
- `gfx/SvgLite`: parser + rasterizer SVG con. Lớp trong `<g clip-path>` vẽ source-atop (cel shading gọn trong silhouette). `<g data-layer>` + `RasterizeToImage` ghép từng layer riêng.
- `gfx/SkillIcons`: icon kỹ năng = plate nguyên tố + hình minh họa SVG; `ui/SkillSlot`: vẽ ô kỹ năng (HUD + gallery).
- `gfx/PetRig`: registry rig, đọc `assets/svg/pets/<pet>/<variant>/*.svg`, pivot từ `data-pivot`, tham số chuyển động `RigMotion`.
- `render/PetRenderer.cpp`: `DrawRiggedPet` (lò xo trong `PetAnimState`), `DrawSpriteBent` (đuôi uốn trên dải quad), `DrawPetRigStill` (HUD/thẻ chọn pet).
- Chi tiết và quy ước: `CLAUDE.md` mục "Art pipeline" và "SVG pet rigs".

## 5. Còn thiếu / chưa làm (đồ họa)
| Hạng mục | Ghi chú |
|---|---|
| VFX + SFX + Ultimate R của Snowy Owl, Otter, Pangolin, Cheetah | Vòng 4 — kế hoạch `SKILL_VFX_SFX_PLAN.md` (D5–D7 chưa làm; R của 4 pet này còn là đề xuất) |
| Y-sort thực thể | Pet có thể vẽ sai lớp khi chồng lên player (kế hoạch §3.7) |
| Thanh HP trên đầu làm lại | Hiện vẫn là que màu phẳng |
| Hiệu ứng pet: hit-flash, nhận EXP, ăn táo, hồi sinh, cộng Skill Point | Hiện chỉ dùng effects chung Phase 3 |
| Mục tiêu Training Ground | Vẫn là bia tròn phẳng |
| HUD/hotbar/icon vật phẩm | Giữ nguyên Phase 3 |
| Mặt đất, khúc gỗ, nước, hạt môi trường | Mặt đất vẫn như lượt 1 |
| Dạng Mythical / Awakened của pet | Thuộc Phase 5 |

## 6. Vấn đề cần lưu ý
1. Checklist Phase 3 (`DEVELOPMENT.md` §3D.6) vẫn chờ chủ dự án chơi thử xác nhận.
2. `git config user.name` nay là `NguyenPhiGiaBao`. Hai commit cũ `f14ab47`, `eac2b75` vẫn mang tên mẫu "Tên của bạn" (giữ nguyên lịch sử).
3. Chữ "Training Ground" bị bảng tài nguyên góc phải che khi đứng ở spawn (có từ trước).
4. `GalleryScene.cpp` dùng biến tĩnh cấp file cho pose player (chỉ chế độ dev).
5. Màu ink trong SVG là `#2B1D1A`; `palette::kInk` trong code là `#2B211E`. Hai màu gần như trùng nhau; giữ nguyên.
