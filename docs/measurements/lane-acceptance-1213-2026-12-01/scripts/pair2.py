#!/usr/bin/env python3
# pair2.py ROWS.tsv CAND BASE BASE2: per cell, CAND against the geometric mean of the two copies of the base in the same
# round (the A/A pair), median change over rounds and how many rounds were lower; and the A/A pair's own spread
# (the median |log ratio| of BASE2 against BASE, as a percentage).
import math
import statistics
import sys

sys.argv, rest = sys.argv[:2], sys.argv[2:]
exec(open(__file__.replace("pair2.py", "table.py")).read().split("\ndef main():")[0])
cand, base, base2 = rest
rows, _ = load(sys.argv[1])
rounds = per_round(rows)
cells = sorted({c for c, _, _ in rounds}, key=lambda c: ({"musl": 0, "synth": 1, "lua": 2, "sqlite": 3}[c.rstrip("0123456789")], int(c[len(c.rstrip("0123456789")):])))
fields = [("wall", "wall"), ("user", "user"), ("sys", "system"), ("cyc_k", "kernel cycles"), ("faults", "faults"), ("tlb", "TLB IPIs"), ("rss", "peak RSS")]
print("| cell | " + " | ".join(f"{name}: {cand} vs base pair" for _, name in fields) + " |")
print("| --- | " + " | ".join("---:" for _ in fields) + " |")
for cell in cells:
    out = []
    for f, _ in fields:
        ratios, spread = [], []
        for r in sorted({rr for c, b, rr in rounds if c == cell}):
            try:
                a, a2, x = rounds[(cell, base, r)][f], rounds[(cell, base2, r)][f], rounds[(cell, cand, r)][f]
            except KeyError:
                continue
            if a > 0 and a2 > 0 and x > 0:
                ratios.append(x / math.sqrt(a * a2))
                spread.append(abs(math.log(a2 / a)))
        lower = sum(x < 1 for x in ratios)
        out.append(f"{(statistics.median(ratios) - 1) * 100:+.1f}% ({lower}/{len(ratios)}; A/A ±{(math.exp(statistics.median(spread)) - 1) * 100:.1f}%)")
    print(f"| {cell} | " + " | ".join(out) + " |")
