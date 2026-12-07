#!/usr/bin/env python3
# forms.py: each form's gate against main, as the least and greatest ratio of ticks below capacity 345 (where main's
# bounded writer took some form) and from 345 (where main wrote every form in place), and its benchmark's medians.
import re, statistics, glob, sys
def gate(directory, name, rounds):
    table = {}
    for r in range(1, rounds + 1):
        for line in open(f"{directory}/{name}-{r}.txt"):
            m = re.match(r"format gate: capacity (\d+) ticks ([\d.]+)", line)
            if m:
                table.setdefault(int(m.group(1)), []).append(float(m.group(2)))
    return {c: statistics.median(v) for (c, v) in table.items()}
def bench(pattern, phase):
    values = []
    for f in sorted(glob.glob(pattern)):
        m = re.search(re.escape(phase) + r" *ns/insn=([\d.]+) \[[\d.,]+\] cycles=([\d.]+) instructions=([\d.]+)", open(f).read())
        if m:
            values.append((float(m.group(1)), float(m.group(3))))
    return (statistics.median(v[0] for v in values), values[0][1], len(values)) if values else None
print("| Form | Gate, capacities 1 to 344 | Gate, 345 to 560 | decode+format ns, main | change | Instructions, main | change |")
print("| --- | --- | --- | ---: | ---: | ---: | ---: |")
for (label, directory, name, rounds, bm, bc) in [("first", "f1", "dh", 7, "bd/dm-*.txt", "bd/df-*.txt"), ("second", "f2", "d2", 7, "bd2/dm-*.txt", "bd2/d2-*.txt"), ("third", "f3", "d3", 7, "bd3/dm-*.txt", "bd3/d3-*.txt"), ("fourth", "f4", "d4", 6, "sh4/dm-*.txt", "sh4/d4-*.txt"), ("fifth", "f5", "d5", 6, "sh5/dm-*.txt", "sh5/d5-*.txt")]:
    try:
        main, head = gate(directory, "dm", rounds), gate(directory, name, rounds)
    except FileNotFoundError as e:
        print(label, "missing", e); continue
    low = [head[c] / main[c] for c in main if 1 <= c < 345]
    high = [head[c] / main[c] for c in main if c >= 345]
    m, c = bench(bm, "decode+format"), bench(bc, "decode+format")
    print(f"| {label} | {min(low):.3f} to {max(low):.3f} | {min(high):.3f} to {max(high):.3f} | {m[0]:.2f} | {c[0]:.2f} | {m[1]:.1f} | {c[1]:.1f} |" if m and c else f"| {label} | {min(low):.3f} to {max(low):.3f} | {min(high):.3f} to {max(high):.3f} | | | | |")
