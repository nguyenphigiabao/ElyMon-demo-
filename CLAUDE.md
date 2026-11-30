# CLAUDE.md — ELYMON (handoff entry point)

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

2D top-down open-world survival RPG (single-player, offline). **C++17 + raylib 6.2 + CMake/Ninja (MSYS2 UCRT64, GCC 16.2)** on Windows. Visual feel inspired by Taming.io but every asset must be original.
Game UI text is **English**. Docs and all conversation with the owner are in **Vietnamese**.

> New session? Read in this order: this file → `docs/PROGRESS.md` (verified state) → `docs/VISUAL_OVERHAUL_PLAN.md` §0.3 and §8 (current round brief) → `docs/ART_DIRECTION.md` (mandatory art rules). `GAME_DESIGN.md` is the full design; `DEVELOPMENT.md` is the historical log.

## Current state (2026-11-28)
- **Mới nhất, báo cáo D5 §7:** chủ dự án đã nghe duyệt Q/E/R Ice fracture; yêu cầu đổi F và đánh thường sang băng nứt. Đã sửa7 recipe Basic/F/status trong IceAudio,26 biến thể còn lại giữ nguyên từng sample. Release/Debug343 checks/bản đạt. Không đổi hình/gameplay/Fox; chờ review Basic/F mới, chưa commit. Các ghi nhận giữ F/QER chờ duyệt bên dưới là lịch sử.
- **Lượt mới nhất:** chủ dự án duyệt R Fox và F Owl. Q/E/R Ice làm lại theo tiếng nứt/vỡ (bỏ nốt ngân), status sound tách riêng để bảo toàn F/Basic; R thêm24 cọc chạm viền, không đổi gameplay. Hai video YouTube tham chiếu không tải được, chưa nghe đối chiếu; bản âm mới chưa được duyệt. Release/Debug343 checks/bản đạt, đã xem ảnh;23 biến thể âm ngoài phạm vi sửa giữ nguyên từng sample. Báo cáo D5 §6. Không sửa Fox/F thêm; dừng review trước D5-B, chưa commit.
- **Revision mới nhất, ưu tiên hơn ghi nhận D5-A bên dưới:** chủ dự án đã duyệt hướng VFX Owl và yêu cầu sửa âm Basic/Q/E, tiếng R băng vỡ mạnh, R tự bung quanh cú; đồng thời đổi R Fox thành cầu lửa bay thẳng/nổ/đốt7s. Đã triển khai: Owl selfArea180/200/220, Fox tầm620/nổ170/190/210; giữ damage/cooldown cũ. Sửa NaN trong bộ lọc Ice (38 biến thể có tín hiệu), làm lại âm R/Freeze. Release + Debug: 328 checks/bản, 0 failures; đã xem hình. Chờ nghe/chơi thử bản chỉnh, dừng trước D5-B. Chi tiết và files: báo cáo D5 §5. Chưa commit/merge/push.
- **D5-A update (takes precedence over the handover snapshot below):** owner requested D5 and approved Glacial Bloom's D1 concept/numbers. Snowy Owl Basic/Passive/Q/E/F/R now have Ice VFX/SFX; awaiting owner visual/audio review. Stop before D5-B. See `docs/D5_REMAINING_PETS_AUDIT.md` for all four pets, approved R, files, evidence and limits. 33 skills / 16 statuses; Release + Debug build and CTest: 276 checks each, zero failures. New `IceVfx.cpp`, `IceRenderer.cpp`, `IceAudio.cpp`, 10 VFX SVGs, R icon. `HasOwnEffects` includes Ice. J replay / Y Freeze and `--lab-speed`, `--lab-quality`, `--lab-clean`, `--lab-profile`. No new CC0 files (Kenney download blocked); 13 original Ice synthesis recipes, listening review pending. No commit, merge or push. Other three Ultimates remain proposals.
- Phases 1–3 done in code (Phase 2.1/3 still await the owner's play-test checklist, `DEVELOPMENT.md` §3D.6).
- **Phase 3.5 visual overhaul** in progress. Owner's round numbering ("Vòng"):
  - Vòng 1 — Visual audit & plan → done (`docs/VISUAL_OVERHAUL_PLAN.md`).
  - Vòng 2 — Pet Soul Redesign → done: all 6 starters are SVG rigs in the approved "Spirit series" style (Red Fox C).
  - Vòng 3 — Skill Icon Overhaul → done and approved, commit `8051222`. 30 illustrated SVG icons on element plates + new Skill HUD (PROGRESS §3.4, ART_DIRECTION §9b).
  - **Vòng 4 — Skill VFX/SFX + Ultimate (3.5H-D)** on branch `phase-3.5h-d-complete-skill-vfx-sfx`.
    - D1 (audit + plan, `docs/SKILL_VFX_SFX_PLAN.md`) is done; the owner's 8 decisions are in §0.
    - D2 (VFX & audio foundation) and D3 (Red Fox: full VFX v2 + synthesized fire SFX + R Inferno with a 0.35 s charge) are committed (`74e47e7`). Plan §9.1 / §9.2.
    - D4 (Cobra: full VFX v2 + 14 synthesized venom SFX + R Petrifying Venom + finished Petrify look/sounds) is done and **approved by the owner** (visuals, animation, SFX, petrify; 2026-11-28). Plan §9.3. The owner commits D4 themselves.
    - Cobra and Red Fox are the quality reference for the remaining pets. D5 only when the owner asks.
    - Per-skill presets live in `systems/VfxLibrary.cpp` (fire + poison sections); renderers for fire/venom projectiles, pools, status looks and the Petrify shell in `render/VfxRenderer.cpp`. `SkillSystem::HasOwnEffects` = elements already on v2 (Fire, Poison); `Execute` branches `fire` / `venom`. Ultimate charge effects dispatch by skill id (`vfx::UltimateChargeStart/UltimateCharge`).
    - Looping sounds tied to game time: `EffectsSystem::SoundLoop(name, pos, seconds)` (Toxic Pool); `SfxSynth::MakeLoopable`.
    - Owner decisions:
      - R ranks at Lv 10/25/40 with no Mythical requirement (done).
      - Mythical waits for Phase 5.
      - Petrify is its own status (done, art finished in D4).
      - R has a real 0.35 s charge (`chargeTime`); interrupt rules (plan §0.2-3) approved in D3.
      - Audio = CC0 files + synthesis, tracked in `docs/AUDIO_ASSET_MANIFEST.md` (no CC0 downloaded yet: owner listens to the synth first).
      - Inferno / Petrifying Venom numbers follow plan §6.3 but still await the owner's play-test approval.
      - Owl/Otter/Pangolin/Cheetah Ultimates are still proposals.
  - Not started: Y-sort, rest of the HUD polish (see PROGRESS §5).
- **Phase 4** is now the owner's new World Expansion / Survival / Building / Taming roadmap (4A–4H, plan in `docs/PHASE_4_PLAN.md`, approved "as proposed" 2026-11-29). 4A (six biomes, World Map, Dynamic Biome Rotation) is approved and committed (`32adebb`, branch `phase-4a-world-biomes`). The owner then asked for 4B ("làm luôn 4B"): **4B-1** (wildlife system + the five Verdant species + Player Death & Respawn + Death Screen, plan §17, `docs/WILDLIFE_DESIGN.md`) was committed as a checkpoint (`24a36e6`); the owner's review round 2 (passive animals flee only when attacked, elite Bear/Tiger in Verdant + Lion in Dunes, pet kill/assist EXP 150 %/90 %, map area doubled to 20 400², plan §18) was approved; then the owner asked for more player/pet EXP and the next part: **4B-2** (all 27 species in six biomes, ranged Spit/Web attacks, EXP pacing, plan §19) is implemented, uncommitted (together with review round 2), awaiting review. Stop for review after each subphase. Phase 5 (Mythical) stays closed.

## Hard rules from the owner
- Work round by round. After each round: build, `ctest`, screenshots, update `docs/PROGRESS.md` (+ the other docs it affects), report changed files, then **stop for review**.
- **The owner decides round order and scope.** Never propose or recommend which round/phase to do next.
- Do not rewrite the project, change engine/language, delete features, or change gameplay / stats / cooldowns / EXP / AI / collision / hitboxes / balance during visual work.
- No pixel art, no 3D, no emoji as assets, no copied Taming.io assets or silhouettes.
- ≥ 60 FPS. (Measured ~140 FPS on AC power; ~70 FPS when the laptop runs on battery — that cap is the OS, not the code.)
- Commit only when the owner asks. Say plainly when a round leaves the game visually unchanged (analysis/plan rounds).

## Build / run / test (project root)
```
cmake --preset mingw-release          # once (build/release); mingw-debug for build/debug
cmake --build --preset release
ctest --preset release                # 955 checks in tests/test_main.cpp
./build/release/ELYMON.exe
```
Rebuild **both** release and debug after code changes (the owner sometimes runs Debug from VS Code).
Dev-tools build: `cmake --preset mingw-debug -DELYMON_DEV_TOOLS=ON` (F6 resources, F7/F8 player levels, F9/F10 pet levels).
`data/*.json` and `assets/` are read from the project root at startup (no rebuild needed for data/SVG edits, just restart).

## Visual verification (never claim a visual result without looking)
```
./build/release/ELYMON.exe --gallery [--gallery-page 0..4] [--gallery-zoom 2] [--gallery-pan X Y] [--gallery-expression 0..3]
./build/release/ELYMON.exe --quickstart <pet>          # red_fox snowy_owl otter pangolin cheetah cobra
./build/release/ELYMON.exe --starter-select
./build/release/ELYMON.exe --pet-variant red_fox=a|b|c|classic
... --shot "<absolute path>.png" --shot-frame 200      # auto screenshot, then quit
```
Gallery pages (`--gallery-page` is 0-based): 0 Characters & Pets (idle + run rows), 1 Environment, 2 Items & Icons, 3 Pet Close-ups, 4 Red Fox design variants, 5 Skill Icons (all 30 icons + real-size HUD slot states; G grayscale test, Z one pet at 256 px, keys 1-6 pet), 6 Biomes - Verdant Forest (real terrain postcards + Phase 4A props). Keys: A/D page, Z zoom 1×/2×/3×, wheel zoom, RMB pan, X expression, ESC exit.
VFX Lab: `--vfx-lab [pet]` (pet Lv 40, all ranks, Training Ground, no cooldowns; `[` `]` pet, X petrify the target near the cursor, V demo, T slow-mo, P pause, M mute, H real ranges), `--lab-demo N` (fire the demo at frame N), `--lab-cast <keys> N` (B/Q/E/F/R in turn on the nearest dummy at frame N, X = petrify it; e.g. `QEFR`), `--lab-every M` (repeat every M frames: stress test), `--open-settings`.
`--shot` runs open the window without keyboard focus (keys typed elsewhere used to leak into captures).
Wildlife (4B): `--quickstart <pet> --spawn-wild rabbit,deer,wild_fox,wild_boar,wolf,bear,tiger,lion` (animals around the player), `--die-at-frame N` (sample Lv 8 death → Death Screen). Gallery page 7 (0-based) = Wildlife.
Rotation dev: `--rotation-interval S`, `--rotation-index K`, `--rotate-at-frame N`, `--rotation-freeze T` (with `--quickstart`); dev builds F1 shift now, F2 reset timer, F4 pause timer, F5 next layout; F3 shows layout + protected areas.
Phase 4A: `--quickstart <pet> --view spawn|lake|ford|river|grove|transition|tundra|shadow|dunes|coast|inferno|island|lava|edge|X,Y` starts at a terrain showcase spot; `--open-map` opens the World Map (M). Gallery page 6 = Biomes (10 real-terrain cards + every scenery piece).
More dev flags: `--gallery-pet n`, `--gallery-gray`, `--quickstart <pet> --hud-demo 1|2` (pet Lv 12, Q/E/F learned, Q+F cooling down; 2 = Q under 1 s), `--ui-mouse X Y` (fixed UI cursor for hover/tooltip shots), `--shot-crop X Y W H [scale]` (close-up of a screen region).
Save evidence screenshots in `Claude outputs/` (git-ignored). Read them back with the Read tool before reporting.
`--shot` and `--bench-*` runs never write `saves/settings.json` (D7: a stray click once set the owner's Master Volume to 0).
Benchmark (D7, dev only): `--bench-seconds S` / `--bench-frames N` (quit + profile), `--bench-uncapped` (no VSync/cap: real frame cost; with the cap FPS always sits at ~142), `--bench-walk`, `--lab-period S` (cast every S s), `--lab-cycle N` (next pet every N frames), `--bench-out file --bench-label name`, `--window W H`. Runner: `bash tools/bench_d7.sh "<dir>" 15`; table: `PYTHONIOENCODING=utf-8 python tools/bench_table.py <before> [<after>] </dev/null`. Don't rebuild Release while a benchmark uses `build/release/ELYMON.exe` (the exe is locked). Sanitizer build (tests + game): `build/qa` with `-fsanitize=undefined -fsanitize-trap=all -D_GLIBCXX_ASSERTIONS` (ASan is not available on MinGW).

Shell notes: `python - <<EOF` heredocs hang in the Bash tool (Python drops into its REPL) — write scripts with the Write tool and run `python file.py </dev/null`. `git commit -F - <<'MSG'` heredocs work. Avoid `cd` into subfolders (it changes the session cwd).

## Architecture
- `core/` Game (loop, states, `LaunchOptions` dev flags, screenshot capture), GameSession (owns gameplay systems), GameWindow, InputManager, AssetManager (sprite registry; `assets/<id>.png` overrides any procedural/SVG sprite), Config (`balance.json`), Paths.
- `entities/` Player, Pet (one class for all species, data-driven). `data/` PetDatabase (`pets.json`, `skills.json`).
- `systems/` Resource, Equipment, Effects (particles/rings/cones/bolts/floating text), Notifications, Audio, Skill, PetController (FSM), Combat (projectiles, zones), Unit (training targets; Phase 4 enemies will reuse it). Gameplay systems call `EffectsSystem` for VFX — visual-only, own RNG.
- Biome rotation (Phase 4A): Terrain holds 6 fixed **regions** (index = home biome; 4 = Coast, pinned) + the current/previous `BiomeAssignment` and shift progress; `BiomeWeight` blends them along a noise front (`LocalShift`). World props = static (camp logs, ford stones) + **ecology** built per region by `World::BuildEcology` (pure, worker-thread safe); `BeginShift/UpdateShift/EndShift/SettleShift` grow/wither props, `PropShift` + `fade`; id changes return a remap for ResourceSystem/CombatSystem. GameSession runs the timer (`config.world.rotation`) and prepares the next layout with `std::async` during the warning. Collision (`Free`) never depends on the layout.
- Wildlife (Phase 4B): `data/wildlife.json` → `data/WildlifeDatabase`; `systems/WildlifeSystem` owns nests (region + species, only while the region shows that biome) and drives `Unit`s of kind `Wild` (AI, LOD, spawns, rotation hand-over). `UnitSystem::Damage(..., DamageSource)` records pet/player touches; deaths come back through `UnitSystem::TakeDeaths()` → `GameSession::RewardKill`. Player death = `Player::TakeDamage(dmg, lethal)` → `GameSession::Die()` (penalty once) → `GameState::Dead` + `ui/DeathScreen` → `GameSession::Respawn`. Wild animals are drawn with the pet SVG rig through a proxy `Pet` per unit slot (`WorldRenderer::DrawWildUnit`, `rigTint_` for fades).
- `world/` World (Phase 4A: 14 400² map, 20 400² since the 4B review — `Terrain::MapScale()` scales outer-ring distances and feature counts, `World` keeps prop density via `AreaScale()`; props placed by terrain rules), Terrain (seeded signed-distance grid: Verdant outline, 6 region weights, world border, lakes/pools per biome, river + fords, sea + islands + sandbars, trails + landmarks, density, collision `Free`; frozen water walkable, lava blocks), Scenery (data table of 26 outer-biome props; `PropKind::Scenery` + `style`, art in `src/gfx/BiomeArt.inc`), Noise, SpatialGrid, Collision (props + terrain push), Camera, Biome (6 Phase 4 biomes). Design: `docs/WORLD_BIOME_DESIGN.md`.
- `render/` WorldRenderer (+ `CombatRenderer.cpp`, `PetRenderer.cpp` members; Phase 4A ambient leaves/butterflies), TerrainRenderer (ground shader, terrain grid as RGBA32F texture), Minimap (temporary, 4A-1), GalleryScene, SpriteDraw.h (`DrawSprite`, `DrawSpriteEx` = squash/stretch + mirror), PetPortrait.h (`DrawPetRigStill`).
- `gfx/` ProceduralArt (environment, player, tools, resource icons), PetArt (classic pets, training targets, items, **skill icons `SkillIconArt`**), PetRig (SVG rig registry), SvgLite (SVG loader/rasteriser), Shapes (vector helpers), Palette.
- `ui/` immediate-mode toolkit (`UI.h` theme) + MainMenu, StarterSelect, HUD, PauseMenu, SettingsMenu, CraftingMenu.
- Rule: gameplay code never draws; renderers only read state. Visual-only state lives in renderers (`PetAnimState`, canopy fade).

## Art pipeline
1. **Procedural painters** (`SpriteDefinition::painter`) — environment, player, tools, items, current skill icons. Baked once at startup into textures (supersample 2–6×, mipmaps, trilinear).
2. **Hand-authored SVG** (`assets/svg/...`) via `gfx/SvgLite` — all 6 pets. Same baking path. raylib on this machine has **no SVG support**; SvgLite is our own:
   - supports `<svg viewBox data-units data-pivot>`, `path` (M L H V C S Q T Z), `circle`, `ellipse`, `polygon/polyline`, `g`, `defs` + `use href`, `transform` (translate/scale/rotate/matrix), fill/stroke/stroke-width/opacity/fill-opacity, `style=""`;
   - **not** supported: `<rect>`, arcs `A`, gradients, holes/even-odd, text → use paths/polygons;
   - elements inside `<g clip-path="...">` are drawn **source-atop** (custom rlgl blend): shading stays inside what is already drawn. Files stay valid SVG (the clipPath references the silhouette) so they preview correctly in a browser/Inkscape;
   - convention: `<defs><path id="sil"/>` → `<use href="#sil" fill>` → `<g clip-path>` shading → `<use href="#sil" stroke="#2B1D1A">` outline last.
   - `<g data-layer="...">` (Vòng 3): each layer is rasterised alone and composited (`svg::RasterizeToImage`), so clip shading only sees that layer — use one layer per body part.
3. **Skill icons** (`gfx/SkillIcons`, registered before `RegisterPetArt`): `assets/svg/icons/plates/<element>_<square|round|basic>.svg` + `assets/svg/icons/skills/<id>.svg`, 128×128, baked 768 → 384 px; missing SVG → procedural fallback. Red Fox icons and the fire plates are hand-written; the rest come from `tools/gen_skill_icons.py` (edit there, re-run). Skill slots are drawn by `ui/SkillSlot` (HUD + gallery).
4. **PNG override**: any sprite id can be replaced by `assets/<id>.png`.
5. **VFX v2** (Vòng 4):
   - `EffectsSystem::Emit/EmitRate/Decal/Shockwave/Shake` with a `VfxSpec`: 3-key colour/alpha curves, size end, pop-in, gravity, stretch, blend, layer, `essential`.
   - Sprites come from one atlas (`render/VfxAtlas`: procedural glow/ring + `assets/svg/vfx/common/*.svg`), drawn per layer Ground/Under/Over/Top by `render/VfxRenderer.cpp`.
   - Per-skill presets go in `systems/VfxLibrary`. Old `Burst/Ring/Cone/Bolt` still work.
   - Screen shake = `CameraController::RenderCamera()`, drawing only.
6. **Audio:**
   - `AudioSystem::Play(name, SoundParams)` with a named bank. Files in `assets/audio/sfx/<group>/<name>[_n].wav|ogg` override synth recipes (`systems/SkillAudio.cpp`, built with `systems/SfxSynth`).
   - Alias polyphony, 16 voices with priority, per-name cooldown, distance attenuation and pan, loops.
   - Volumes come from Settings, which are saved to `saves/settings.json`.
   - Claude cannot listen to audio: report it honestly.
Never load or bake assets inside the game loop.

## SVG pet rigs (Vòng 2 result)
- Parts per pet/variant in `assets/svg/pets/<pet>/<variant>/`: `body, head, ear, tail, crest, paw, wing, eye_open, eye_closed, eye_happy, eye_focus` (optional parts may be absent: owl has `wing` but no `paw`; cobra has no `paw`/`ear`, its `crest` is the tongue).
- Coordinates: pet-centred, facing +X, +Y = pet's right, `data-units="4"` (4 SVG units = 1 art unit; art radius 30), `data-pivot` = the part's rotation point in pet space. Only the left ear/eye/wing is authored; the right one is mirrored.
- Registry/tuning: `gfx/PetRig.cpp` `Variants()` — name, paw layout, `RigMotion` (ear/tail springs, hop, look range, `headLeadMax`, wing flap, `slither`, `crestMode` 0 flame flicker / 1 tongue flick), `tailSegments`, `isDefault`.
- Runtime: `WorldRenderer::DrawRiggedPet` (`render/PetRenderer.cpp`). Draw order: aura → paws → tail (bent strip via `DrawSpriteBent`) → body → wings → ears → head → crest → eyes. `PetAnimState` holds springs — **one per on-screen pet, never shared** (gallery owns its own).
- Variant selection: `WorldRenderer::SetPetVariant` / `--pet-variant`; default = the rig with `isDefault` (`DefaultPetVariant`). `"classic"` = Phase 3.5 procedural art (still in `PetArt.cpp`, used as fallback).
- Pets render at `palette::kPetVisualScale` (1.3) × collision radius; never change `pets.json` radius for visuals.
- Generators: `tools/gen_pangolin_svg.py` (scale rows), `tools/gen_cobra_svg.py` (coil) → `python tools/<file> </dev/null`.

## Key decisions (don't relitigate)
- Overhead key light for creatures: spine/crown lit, flanks shaded (rotation-safe). Static props (trees, bushes, rocks) use top-left light and are drawn unrotated.
- One ink colour `#2B1D1A`/`palette::kInk` for creatures, items and icons; inner detail lines are thin and tinted, not black.
- Approved pet style = **"Spirit series"** (Red Fox C): pale face mask, element markings without outline, one glowing accent, contrasting eye colour (details in ART_DIRECTION §10c).
- VFX direction (owner-approved in Vòng 4, replaces the old "outlined VFX" rule) = **two groups** (ART_DIRECTION §9c): energy/liquids (fire, venom, water, lightning, mist) = 2–3 flat tones + a thin controlled additive glow, **no ink** (a dark element-tinted rim when it must separate from the grass: dark red for fire, violet `#4E2488` for venom); solids (rock, stone shell, crystals, debris) = cel shading + ink.
- Skill icons (Vòng 3) = **illustrated cartoon-fantasy icon, one subject per skill**, layered cel shading on an element plate, readable at 48 px. The owner overrode the earlier "minimal glyph" spec; Red Fox's set is the reference (ART_DIRECTION §9b).
- Screen shake: yes, only for explosive/impact skills, with a Settings on/off toggle + intensity (built in D2).

## Git
- `master`: `ca6c3f6` baseline (Phases 1–3 + Phase 3.5 pass 1).
- `phase-3.5h-b-pet-soul` (not merged, no remote): `f14ab47` plan docs, `eac2b75` SVG pet rigs, `41f609b` handoff docs, `8051222` Vòng 3 icons + HUD.
- `phase-3.5h-d-complete-skill-vfx-sfx` (current, from `8051222`): Vòng 4. `74e47e7` D2 + D3; D4 committed by the owner. Don't merge or push without the owner.
- `.gitattributes` forces LF; `.gitignore` excludes `build/`, `Claude outputs/`, saves, `.claude/settings.local.json`.
- `41f609b` handoff docs after Vòng 2. Local `user.name` is now `NguyenPhiGiaBao`; `f14ab47`/`eac2b75` still carry the old placeholder "Tên của bạn" (history left as is).

## Gotchas
- `LoadImageFromScreen` misses UI unless `rlDrawRenderBatchActive()` is called first (`Game::CaptureScreenshotIfRequested`).
- The window auto-shrinks to 1766×993 on the owner's 1920×1200 screen; screenshots have that size.
- `src/**/*.cpp` is globbed by CMake (`CONFIGURE_DEPENDS`): new files are picked up on the next build.
- Sprite ids are looked up by string each frame in a few renderers — fine at current scale; cache handles if it grows.
