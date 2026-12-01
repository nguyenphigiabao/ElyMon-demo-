#!/usr/bin/env bash
# D7 UI checks (development only): screenshots of the HUD, tooltips, Settings, Starter Select and
# the Graphics Preview at the minimum window size and at the default size.
#   bash tools/ui_shots_d7.sh <out-dir>
set -u
OUT="${1:?output directory}"
EXE="./build/release/ELYMON.exe"
mkdir -p "$OUT"
abs() { echo "$(cd "$(dirname "$1")" && pwd -W)/$(basename "$1")"; }
shot() {  # name args...
    local name="$1"; shift
    local file
    file=$(abs "$OUT/$name.png")
    timeout 60 "$EXE" "$@" --shot "$file" > "$OUT/$name.log" 2>&1 < /dev/null
    echo "$name rc=$?"
}
for size in "1024 576" "default"; do
    tag="min"; win=(--window 1024 576)
    if [ "$size" = "default" ]; then tag="def"; win=(); fi
    shot "hud_demo_$tag" "${win[@]}" --quickstart red_fox --hud-demo 1 --shot-frame 150
    shot "lab_owl_$tag" "${win[@]}" --vfx-lab snowy_owl --lab-clean --lab-cast R 150 --shot-frame 160
    shot "lab_cheetah_$tag" "${win[@]}" --vfx-lab cheetah --lab-clean --lab-cast QEFR 150 --lab-every 40 --shot-frame 330
    shot "settings_$tag" "${win[@]}" --quickstart red_fox --open-settings --shot-frame 60
    shot "starter_$tag" "${win[@]}" --starter-select --shot-frame 60
    shot "gallery_icons_$tag" "${win[@]}" --gallery --gallery-page 5 --shot-frame 60
done
