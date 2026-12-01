# RELEASE_PACKAGING.md — Đóng gói bản demo Windows x64 (2026-12-01)

## Lệnh

```
bash tools/package_release.sh                 # build + đóng gói, hậu tố "alpha"
bash tools/package_release.sh --skip-build    # chỉ đóng gói lại từ build/package
bash tools/package_release.sh --suffix beta   # hậu tố khác ("" = bản chính thức)
```

Chạy từ shell có toolchain MSYS2 UCRT64 trên PATH (gcc, cmake, ninja, objdump) — như build thường.
Phiên bản lấy từ `project(ELYMON VERSION x.y.z)` trong `CMakeLists.txt` + `ELYMON_VERSION_SUFFIX` (mặc định `alpha`);
chuỗi này hiện ở góc Main Menu ("Version 0.4.0-alpha - Playable Demo"). Bản sau: tăng VERSION rồi chạy lại script.

Kết quả: `dist/ELYMON-v<VERSION>-<suffix>-Windows-x64/` và `.zip` cùng tên (`dist/` bị git bỏ qua).

## Script làm gì

1. Cấu hình `build/package`: Release, `ELYMON_HIDE_CONSOLE=ON` (không có cửa sổ console), không test, không
   phím dev. Dùng lại nlohmann_json đã tải ở `build/release` nếu có (đóng gói không cần mạng).
2. Chép `ELYMON.exe` (strip), rồi đi theo bảng import bằng `objdump`: DLL nào nằm trong thư mục bin của MinGW thì
   chép kèm (đệ quy), còn lại phải là DLL hệ thống Windows — nếu không, script dừng với lỗi.
3. Chép `data/*.json` và `assets/` (bỏ `.gitkeep`, thư mục rỗng). Không bao giờ chép `saves/`, settings, save.
4. `README.txt` (tiếng Anh, từ `tools/release/README.txt`), `LICENSES/` (THIRD_PARTY_NOTICES + bản license của
   raylib, GLFW, nlohmann/json, winpthreads, GCC Runtime Library Exception).
5. Kiểm tra không có file cá nhân, có `data/balance.json`; nén bằng `tar.exe` có sẵn của Windows.

## Runtime dependencies (v0.4.0-alpha)

- Kèm theo: `libraylib.dll` (raylib 6.2 MSYS2), `glfw3.dll` (raylib cần), `libwinpthread-1.dll`.
- libstdc++/libgcc link tĩnh vào exe (`-static-libgcc -static-libstdc++`, đã có sẵn trong CMake).
- Hệ thống Windows: KERNEL32, USER32, GDI32, SHELL32, WINMM, `api-ms-win-crt-*` (Universal CRT, có sẵn trên
  Windows 10/11); OpenGL32 do GLFW nạp lúc chạy (driver card đồ hoạ).
- Font: Segoe UI của Windows (không kèm file font).

Không chọn link tĩnh toàn bộ raylib/GLFW: phải đổi cách link của `elymon_engine` cho mọi build; kèm 3 DLL an toàn
hơn và không đụng build dev.

## Đường dẫn khi chạy

- Game tìm thư mục chứa `data/balance.json` từ thư mục exe đi lên → chạy được ở bất kỳ đâu, không phụ thuộc
  working directory, không có đường dẫn tuyệt đối trong exe (đã `strings` kiểm tra).
- Save: `%LOCALAPPDATA%\ELYMON\`. Settings: `saves/settings.json` cạnh exe (giải nén vào chỗ chỉ đọc như
  Program Files thì settings không được giữ — README có ghi).

## Kiểm thử đã làm / chưa làm

- Đã: giải nén ZIP vào thư mục tạm ngoài source, PATH chỉ còn `C:\Windows\System32;C:\Windows` (không MSYS2),
  working directory khác thư mục game, `LOCALAPPDATA` trỏ sang thư mục tạm. Game tìm đúng `data/`, nạp 3 DLL từ thư
  mục gói, render đủ (pet SVG, công trình, HUD, font), lưu → mở lại bằng Continue → đóng cửa sổ thì lưu.
- Chưa: Windows sạch / máy khác (Windows 11 Home không có Windows Sandbox; chưa có VM), card đồ hoạ khác,
  SmartScreen khi tải từ Internet, tên user có dấu. File tải về từ Internet (Drive, Discord...) bị Windows đánh
  dấu nên SmartScreen có thể cảnh báo vì exe chưa ký số (README hướng dẫn "More info → Run anyway").
