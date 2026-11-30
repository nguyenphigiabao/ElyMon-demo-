# ROADMAP.md — ELYMON

Mục lục lộ trình (một trang). Chi tiết và quyết định nằm ở `docs/PHASE_4_PLAN.md`; thiết kế gốc và Design Change Log ở `GAME_DESIGN.md`.
Cập nhật: 2026-11-29.

| Phase | Nội dung | Trạng thái |
|---|---|---|
| 1–3 | Core engine, tài nguyên & trang bị, 6 starter pet | Xong |
| 3.5 | Visual overhaul: pet SVG, icon, VFX/SFX + Ultimate, đồng bộ combat, QA D7 | Xong (commit `6f462b9`) |
| **4** | **World Expansion, Survival, Building & Pet Taming** (thay Phase 4/6/7 + phần Save của Phase 8 cũ) | Đang làm |
| 4A | 6 biome, địa hình, World Map; **Dynamic Biome Rotation (nền tảng)** | Xong, duyệt, commit `32adebb` |
| 4B | Wildlife + AI + phần thưởng; wildlife theo biome xoay; **Player Death & Respawn + Death Screen** | Xong, commit `24a36e6` + `2169bf8` (§17–§19) |
| 4C | Item/Inventory/Hotbar, Bow, Building (Spike, Wall, Windmill, Chest); **Building Protection + Save Foundation** | 4C-1 (vật phẩm, túi đồ, hotbar, cung tên) đã làm, chờ duyệt (§20); 4C-2 công trình, 4C-3 save chưa làm |
| 4D | Gold economy & Shop (+ save; Windmill khi xoay biome) | Chưa bắt đầu |
| 4E | Pet Taming, Elemental Bond (+ save; tương tác thuần hoá khi xoay) | Chưa bắt đầu |
| 4F | Pet Collection & Swap (+ save) | Chưa bắt đầu |
| 4G | 6 boss biome (+ save; boss encounter khi xoay) | Chưa bắt đầu |
| 4H | Tích hợp, save/load hoàn chỉnh + migration, regression, hiệu năng | Chưa bắt đầu |
| 5 | Mythical Evolution | Không mở khi chưa được yêu cầu |

Quy tắc: mỗi subphase dừng để chủ dự án duyệt; chủ dự án quyết định thứ tự và phạm vi.
