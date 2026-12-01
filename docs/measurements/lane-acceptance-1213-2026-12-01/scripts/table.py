#!/usr/bin/env python3
# table.py ROWS.tsv BASE CAND...: per cell, each build's medians over rounds (a round's value: the median of its reps),
# and each candidate against BASE paired by round: the median ratio and in how many rounds it was lower.
import statistics
import sys

FIELDS = ["round", "cell", "build", "rep", "status", "wall", "user", "sys", "rss", "faults", "vcsw", "ivcsw", "tlb", "cal",
          "cyc_u", "cyc_k", "ins_u"]
SHOWN = [("wall", 1e-6, "wall ms"), ("user", 1e-3, "user ms"), ("sys", 1e-3, "system ms"), ("cyc_u", 1e-6, "user Mcyc"),
         ("cyc_k", 1e-6, "kernel Mcyc"), ("ins_u", 1e-6, "user Mins"), ("faults", 1, "faults"), ("tlb", 1, "TLB IPIs"),
         ("rss", 1 / 1024, "peak RSS MiB")]


def load(path):
    rows = {}
    bad = 0
    for line in open(path):
        parts = line.rstrip("\n").split("\t")
        if len(parts) != len(FIELDS) or parts[4] != "0" or parts[0] == "0":
            bad += parts[0] != "0"
            continue
        row = dict(zip(FIELDS, parts))
        key = (row["cell"], row["build"], int(row["round"]))
        rows.setdefault(key, []).append({f: float(row[f]) for f in FIELDS[5:] if row[f] not in ("", "<not counted>")})
    return rows, bad


def per_round(rows):
    out = {}
    for (cell, build, rnd), reps in rows.items():
        out[(cell, build, rnd)] = {f: statistics.median(r[f] for r in reps if f in r) for f, _, _ in SHOWN}
    return out


def main():
    path, base, cands = sys.argv[1], sys.argv[2], sys.argv[3:]
    rows, bad = load(path)
    rounds = per_round(rows)
    cells = []
    for cell, _, _ in rounds:
        if cell not in cells:
            cells.append(cell)
    order = {"musl": 0, "synth": 1, "lua": 2, "sqlite": 3}
    cells.sort(key=lambda c: (order[c.rstrip("0123456789")], int(c[len(c.rstrip("0123456789")):])))
    print(f"# rows failed or malformed (not counted): {bad}")
    for cell in cells:
        print(f"\n## {cell}\n")
        builds = [base] + cands
        head = "| build | rounds | " + " | ".join(name for _, _, name in SHOWN) + " |"
        print(head)
        print("| --- | ---: | " + " | ".join("---:" for _ in SHOWN) + " |")
        for b in builds:
            rs = sorted(r for (c, bb, r) in rounds if c == cell and bb == b)
            if not rs:
                continue
            meds = [statistics.median(rounds[(cell, b, r)][f] for r in rs) * scale for f, scale, _ in SHOWN]
            print(f"| {b} | {len(rs)} | " + " | ".join(f"{m:,.1f}" if m < 1e4 else f"{m:,.0f}" for m in meds) + " |")
        for b in cands:
            cells_out = []
            for f, _, _ in SHOWN:
                ratios = []
                for r in sorted(r for (c, bb, r) in rounds if c == cell and bb == base):
                    if (cell, b, r) in rounds and rounds[(cell, base, r)][f] > 0:
                        ratios.append(rounds[(cell, b, r)][f] / rounds[(cell, base, r)][f])
                if ratios:
                    lower = sum(x < 1 for x in ratios)
                    cells_out.append(f"{(statistics.median(ratios) - 1) * 100:+.1f}% ({lower}/{len(ratios)})")
                else:
                    cells_out.append("-")
            print(f"| {b} / {base} | paired | " + " | ".join(cells_out) + " |")


main()
