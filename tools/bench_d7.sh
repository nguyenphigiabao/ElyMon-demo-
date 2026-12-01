#!/usr/bin/env bash
# D7 benchmark runner (development only). Runs the scenarios of docs/PERFORMANCE_BENCHMARK.md
# with the Release build and appends one summary line per run to <out>/bench.txt.
# GPU load / VRAM come from nvidia-smi when it exists (sampled every 500 ms during each run).
#
#   bash tools/bench_d7.sh <out-dir> [seconds-per-run] [modes: "capped uncapped"] [scenarios]
# Example: bash tools/bench_d7.sh "Claude outputs/d7/baseline" 15
set -u
OUT="${1:?output directory}"
SECS="${2:-15}"
MODES="${3:-capped uncapped}"
ONLY="${4:-A B C D E F Q}"
EXE="./build/release/ELYMON.exe"
PETS="red_fox snowy_owl otter pangolin cheetah cobra"
mkdir -p "$OUT"
BENCH="$OUT/bench.txt"
GPU="$OUT/gpu.txt"

run() {  # label mode args...
    local label="$1" mode="$2"; shift 2
    local extra=""
    [ "$mode" = "uncapped" ] && extra="--bench-uncapped"
    local smi=""
    if command -v nvidia-smi >/dev/null 2>&1; then
        local before
        before=$(nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits | head -1)
        nvidia-smi --query-gpu=utilization.gpu,memory.used --format=csv,noheader,nounits -lms 500 > "$OUT/smi_tmp.txt" &
        smi=$!
    fi
    timeout $((SECS + 60)) "$EXE" --monitor laptop "$@" $extra --bench-seconds "$SECS" --bench-label "${label}_${mode}" \
        --bench-out "$BENCH" > "$OUT/${label}_${mode}.log" 2>&1 < /dev/null
    local rc=$?
    if [ -n "$smi" ]; then
        kill "$smi" 2>/dev/null; wait "$smi" 2>/dev/null
        awk -F', ' -v l="${label}_${mode}" -v b="$before" '
            {u+=$1; n++; if ($2>m) m=$2}
            END { if (n>0) printf "label=%s gpu_util_avg=%.1f vram_used_peak_mb=%d vram_before_mb=%d samples=%d\n", l, u/n, m, b, n }' \
            "$OUT/smi_tmp.txt" >> "$GPU"
    fi
    echo "$label $mode rc=$rc"
}

for mode in $MODES; do
    for s in $ONLY; do
        case "$s" in
            A) run A_idle "$mode" --quickstart red_fox ;;
            B) run B_walk "$mode" --quickstart red_fox --bench-walk ;;
            C) for p in $PETS; do run "C_skills_$p" "$mode" --vfx-lab "$p" --lab-clean --lab-quality 3 --lab-cast BQEF 150 --lab-period 1.0; done ;;
            D) for p in $PETS; do run "D_ult_$p" "$mode" --vfx-lab "$p" --lab-clean --lab-quality 3 --lab-cast R 150 --lab-period 2.5; done ;;
            E) for p in $PETS; do run "E_multi_$p" "$mode" --vfx-lab "$p" --lab-clean --lab-quality 3 --lab-cast BQEFR 150 --lab-period 0.6; done ;;
            F) for p in $PETS; do run "F_stress_$p" "$mode" --vfx-lab "$p" --lab-clean --lab-quality 3 --lab-cast BQEFR 150 --lab-period 0.1; done ;;
            Q) for q in 0 1 2 3; do run "Q_quality${q}_cobra" "$mode" --vfx-lab cobra --lab-clean --lab-quality "$q" --lab-cast BQEFR 150 --lab-period 0.6; done ;;
        esac
    done
done
rm -f "$OUT/smi_tmp.txt"
