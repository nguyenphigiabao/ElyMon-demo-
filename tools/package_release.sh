#!/usr/bin/env bash
# Builds and packages the portable Windows x64 demo of ELYMON.
#
#   bash tools/package_release.sh [--suffix alpha] [--skip-build]
#
# Output:  dist/ELYMON-v<VERSION>[-<suffix>]-Windows-x64/   and   the same name .zip
# VERSION comes from project(... VERSION x.y.z) in CMakeLists.txt; the suffix defaults to "alpha"
# (pass --suffix "" for a final release).
#
# Needs the MSYS2 UCRT64 toolchain on PATH (gcc, g++, cmake, ninja, objdump), like the normal build.
# The package itself needs none of it: the GCC runtime is linked statically and the remaining
# MinGW DLLs (raylib, GLFW, winpthread) are found by walking the import tables and copied.
# Saves, settings and anything personal are never copied (only data/*.json and assets/).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

SUFFIX="alpha"
SKIP_BUILD=0
while [ $# -gt 0 ]; do
    case "$1" in
        --suffix) SUFFIX="${2-}"; shift 2 ;;
        --skip-build) SKIP_BUILD=1; shift ;;
        *) echo "unknown option: $1" >&2; exit 2 ;;
    esac
done

VERSION="$(sed -n 's/^[[:space:]]*VERSION \([0-9][0-9.]*\)[[:space:]]*$/\1/p' CMakeLists.txt | head -n 1)"
[ -n "$VERSION" ] || { echo "cannot read VERSION from CMakeLists.txt" >&2; exit 1; }
LABEL="v${VERSION}${SUFFIX:+-$SUFFIX}"
NAME="ELYMON-${LABEL}-Windows-x64"
BUILD="build/package"
STAGE="dist/$NAME"
ZIP="dist/$NAME.zip"

GCC="$(command -v gcc || true)"
[ -n "$GCC" ] || { echo "gcc not found: run from the MSYS2 UCRT64 shell (or add C:/msys64/ucrt64/bin to PATH)" >&2; exit 1; }
MINGW_BIN="$(dirname "$GCC")"
MINGW_ROOT="$(dirname "$MINGW_BIN")"
echo "== ELYMON $LABEL  (toolchain: $MINGW_BIN)"

# --- 1. Release build: no tests, no dev shortcuts, no console window -------------------------
if [ "$SKIP_BUILD" -eq 0 ]; then
    EXTRA=()
    # Reuse an already downloaded nlohmann_json (offline packaging) when the normal build has one.
    if [ -d build/release/_deps/nlohmann_json-src ]; then
        EXTRA+=("-DFETCHCONTENT_SOURCE_DIR_NLOHMANN_JSON=$ROOT/build/release/_deps/nlohmann_json-src")
    fi
    cmake -S . -B "$BUILD" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ \
        -DELYMON_BUILD_TESTS=OFF -DELYMON_DEV_TOOLS=OFF -DELYMON_HIDE_CONSOLE=ON \
        -DELYMON_VERSION_SUFFIX="$SUFFIX" "${EXTRA[@]}"
    cmake --build "$BUILD"
fi
EXE="$BUILD/ELYMON.exe"
[ -f "$EXE" ] || { echo "missing $EXE" >&2; exit 1; }

# --- 2. Stage --------------------------------------------------------------------------------
rm -rf "$STAGE" "$ZIP"
mkdir -p "$STAGE/LICENSES"
cp "$EXE" "$STAGE/"
strip --strip-unneeded "$STAGE/ELYMON.exe" 2>/dev/null || true

# Runtime DLLs: every import found in the MinGW bin folder is bundled (recursively); everything
# else must be a Windows system DLL (KERNEL32, USER32, GDI32, WINMM, OPENGL32, api-ms-win-crt-*).
declare -A SEEN=()
BUNDLED=()
SYSTEM=()
scan() {
    local file="$1" dll
    while IFS= read -r dll; do
        local key="${dll,,}"
        [ -n "${SEEN[$key]-}" ] && continue
        SEEN[$key]=1
        if [ -f "$MINGW_BIN/$dll" ]; then
            cp "$MINGW_BIN/$dll" "$STAGE/"
            BUNDLED+=("$dll")
            scan "$MINGW_BIN/$dll"
        elif [ -f "/c/Windows/System32/$dll" ] || [[ "$key" == api-ms-win-* ]]; then
            SYSTEM+=("$dll")
        else
            echo "ERROR: $file imports $dll, which is neither bundled nor a Windows system DLL" >&2
            exit 1
        fi
    done < <(objdump -p "$file" | sed -n 's/^[[:space:]]*DLL Name: //p' | tr -d '\r')
}
scan "$EXE"

cp -r data "$STAGE/data"
find "$STAGE/data" -type f ! -name '*.json' -delete
cp -r assets "$STAGE/assets"
find "$STAGE/assets" -name '.gitkeep' -delete
find "$STAGE/assets" -type d -empty -delete

sed "s/@VERSION@/$LABEL/g" tools/release/README.txt | sed 's/$/\r/' > "$STAGE/README.txt"
sed 's/$/\r/' tools/release/THIRD_PARTY_NOTICES.txt > "$STAGE/LICENSES/THIRD_PARTY_NOTICES.txt"
LIC="$MINGW_ROOT/share/licenses"
license() {  # license <destination name> <candidate files...>
    local dest="$1"; shift
    for f in "$@"; do
        if [ -f "$f" ]; then sed 's/\r\{0,1\}$/\r/' "$f" > "$STAGE/LICENSES/$dest"; return; fi
    done
    echo "ERROR: no license file for $dest" >&2; exit 1
}
license raylib-LICENSE.txt "$LIC/raylib/LICENSE"
license glfw-LICENSE.txt "$LIC/glfw/LICENSE"
license winpthreads-COPYING.txt "$LIC/winpthreads/COPYING" "$LIC/libwinpthread/COPYING"
license gcc-COPYING.RUNTIME.txt "$LIC/gcc/COPYING.RUNTIME" "$LIC/libgcc/COPYING.RUNTIME"
license gcc-COPYING3.txt "$LIC/gcc/COPYING3" "$LIC/libgcc/COPYING3"
license nlohmann-json-LICENSE.MIT.txt "$BUILD/_deps/nlohmann_json-src/LICENSE.MIT" \
    "build/release/_deps/nlohmann_json-src/LICENSE.MIT" "$LIC/nlohmann-json/LICENSE.MIT"

# --- 3. Checks: nothing personal, nothing machine-specific ------------------------------------
if find "$STAGE" \( -iname 'settings.json' -o -iname 'slot1*' -o -iname '*.bak' -o -iname '.env' \
        -o -iname '*.log' -o -ipath '*/saves*' \) | grep -q .; then
    echo "ERROR: personal files found in the package:" >&2
    find "$STAGE" \( -iname 'settings.json' -o -iname 'slot1*' -o -iname '*.bak' -o -ipath '*/saves*' \) >&2
    exit 1
fi
[ -f "$STAGE/data/balance.json" ] || { echo "ERROR: data/balance.json missing (the game locates its folder by it)" >&2; exit 1; }

# --- 4. Zip (Windows' built-in tar writes a standard .zip with forward-slash paths) ----------
WINTAR="/c/Windows/System32/tar.exe"
(cd dist && "$WINTAR" -a -c -f "$NAME.zip" "$NAME")

echo
echo "Bundled DLLs : ${BUNDLED[*]:-none}"
echo "System DLLs  : $(printf '%s\n' "${SYSTEM[@]}" | sort -f | tr '\n' ' ')"
echo "Folder       : $STAGE ($(du -sh "$STAGE" | cut -f1), $(find "$STAGE" -type f | wc -l) files)"
echo "ZIP          : $ZIP ($(du -h "$ZIP" | cut -f1))"
echo "SHA-256      : $(sha256sum "$ZIP" | cut -d' ' -f1)"
