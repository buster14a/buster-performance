#!/usr/bin/env python3
# summary.py ROWS.tsv BASE BASE2 CAND: one line a cell: the medians of BASE and CAND (wall ms, system ms, kernel M cycles,
# TLB IPIs, peak RSS MiB), and CAND against the A/A pair's geometric mean, paired by round (median change, rounds lower).
import math
import statistics
import sys

sys.argv, rest = sys.argv[:2], sys.argv[2:]
exec(open(__file__.replace("summary.py", "table.py")).read().split("\ndef main():")[0])
base, base2, cand = rest
rows, _ = load(sys.argv[1])
rounds = per_round(rows)
cells = sorted({c for c, _, _ in rounds}, key=lambda c: ({"musl": 0, "synth": 1, "lua": 2, "sqlite": 3}[c.rstrip("0123456789")], int(c[len(c.rstrip("0123456789")):])))
fields = [("wall", 1e-6, "wall ms"), ("sys", 1e-3, "system ms"), ("cyc_k", 1e-6, "kernel M cycles"), ("tlb", 1, "TLB IPIs"), ("rss", 1 / 1024, "peak RSS MiB")]
print("| command, lanes | " + " | ".join(f"{n}: {base} → {cand} (change, rounds lower)" for _, _, n in fields) + " |")
print("| --- | " + " | ".join("---" for _ in fields) + " |")
for cell in cells:
    out = []
    rs = sorted({r for c, b, r in rounds if c == cell and b == base})
    for f, scale, _ in fields:
        mb = statistics.median(rounds[(cell, base, r)][f] for r in rs) * scale
        mc = statistics.median(rounds[(cell, cand, r)][f] for r in rs if (cell, cand, r) in rounds) * scale
        ratios = []
        for r in rs:
            a, a2, x = rounds[(cell, base, r)][f], rounds.get((cell, base2, r), {}).get(f, 0), rounds.get((cell, cand, r), {}).get(f, 0)
            if a > 0 and a2 > 0 and x > 0:
                ratios.append(x / math.sqrt(a * a2))
        fmt = (lambda v: f"{v:,.0f}") if f in ("tlb",) else (lambda v: f"{v:,.1f}")
        change = f"{(statistics.median(ratios) - 1) * 100:+.1f}%, {sum(x < 1 for x in ratios)}/{len(ratios)}" if ratios else "-"
        out.append(f"{fmt(mb)} → {fmt(mc)} ({change})")
    name = cell.rstrip("0123456789")
    print(f"| {name}, {cell[len(name):]} | " + " | ".join(out) + " |")
