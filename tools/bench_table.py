"""D7 benchmark tables (development only).

    python tools/bench_table.py <before-dir> [<after-dir>]  </dev/null

Reads <dir>/bench.txt and <dir>/gpu.txt written by tools/bench_d7.sh and prints Markdown tables:
one per mode (capped / uncapped), and a before/after comparison when two directories are given.
"""
import sys


def load(directory):
    rows = {}
    for name in ("bench.txt", "gpu.txt"):
        try:
            with open(f"{directory}/{name}", encoding="utf-8") as f:
                for line in f:
                    fields = dict(part.split("=", 1) for part in line.split() if "=" in part)
                    if "label" in fields:
                        rows.setdefault(fields["label"], {}).update(fields)
        except FileNotFoundError:
            pass
    return rows


def num(row, key, digits=1):
    try:
        return f"{float(row[key]):.{digits}f}"
    except (KeyError, ValueError):
        return "—"


def table(rows, mode):
    print(f"\n#### {mode}\n")
    print("| Kịch bản | FPS TB | 1% low | p99 ms | max ms | update ms | CPU % 1 nhân | RAM WS đầu→cuối MB | Particle đỉnh | Voice đỉnh | GPU % | VRAM đỉnh MB |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|")
    for label, r in rows.items():
        if not label.endswith("_" + mode):
            continue
        print(f"| {label[: -len(mode) - 1]} | {num(r, 'avg_fps')} | {num(r, 'low1_fps')} | {num(r, 'p99_ms', 2)} | "
              f"{num(r, 'max_ms', 2)} | {num(r, 'update_ms', 3)} | {num(r, 'cpu_pct_one_core')} | "
              f"{num(r, 'ram_ws_start')}→{num(r, 'ram_ws_end')} | {r.get('peak_particles', '—')} | "
              f"{r.get('peak_voices', '—')} | {num(r, 'gpu_util_avg')} | {r.get('vram_used_peak_mb', '—')} |")


def compare(before, after, mode):
    print(f"\n#### Trước → sau ({mode})\n")
    print("| Kịch bản | FPS TB | 1% low | p99 ms | RAM WS cuối MB | Particle đỉnh | Voice đỉnh |")
    print("|---|---|---|---|---|---|---|")
    for label, b in before.items():
        if not label.endswith("_" + mode) or label not in after:
            continue
        a = after[label]
        def pair(key, digits=1):
            return f"{num(b, key, digits)} → {num(a, key, digits)}"
        print(f"| {label[: -len(mode) - 1]} | {pair('avg_fps')} | {pair('low1_fps')} | {pair('p99_ms', 2)} | "
              f"{pair('ram_ws_end')} | {b.get('peak_particles', '—')} → {a.get('peak_particles', '—')} | "
              f"{b.get('peak_voices', '—')} → {a.get('peak_voices', '—')} |")


def main():
    before = load(sys.argv[1])
    if len(sys.argv) < 3:
        for mode in ("capped", "uncapped"):
            table(before, mode)
        return
    after = load(sys.argv[2])
    for mode in ("capped", "uncapped"):
        compare(before, after, mode)


if __name__ == "__main__":
    main()
