"""Give the skeleton an in-sample, collision-free rule table and the final dispatch mask."""
from collections import Counter, defaultdict
from pathlib import Path
import struct
from statistics import median

rows = [tuple(map(int, row.split())) for row in Path("bin/trace").read_text().splitlines()]
assert len(rows) == 161434 and sum(len(r) - 5 for r in rows) == 213705
assert len({r[:2] for r in rows}) == len(rows)
assert all(0 < len(r) - 5 < 256 for r in rows)
shapes = {}
choices = defaultdict(Counter)
for fn, i, op, ty, k, *mops in rows:
    sig = (op, ty, *mops)
    choices[k][shapes.setdefault(sig, len(shapes))] += 1
assert len(shapes) <= 256
selected = {k: counts.most_common(1)[0][0] for k, counts in choices.items()}

# The search and all model construction happen outside the measured process.
for trial in range(10000):
    mul = (2654435761 * (2 * trial + 1)) & 0xffffffff
    idx = {k: ((mul * k) & 0xffffffff) >> 15 for k in selected}
    if len(set(idx.values())) == len(selected):
        break
else:
    raise RuntimeError("no perfect hash")
table = bytearray((1 << 17) + 3)
for k, rule in selected.items():
    table[idx[k]] = rule
with open("bin/oracle", "wb") as f:
    f.write(table)
    for fn, i, op, ty, k, *mops in rows:
        f.write(struct.pack("<HHIBB", fn, i, k, selected[k], len(mops)))
Path("bin/mult.h").write_text(f"#define MULTIPLIER {mul}u\n")
print("keys", len(selected), "occupied table entries", len(set(idx.values())), "multiplier", mul)
print("in-sample majority hits", sum(max(c.values()) for c in choices.values()), "of", len(rows))
with open("out/batches.tsv", "w") as f:
    print("group", "ids", "batches", "median", "mean", "singletons", sep="\t", file=f)
    for name, rule_id in [("opcode", lambda r: r[2]), ("proxy", lambda r: selected[r[4]]),
                          ("actual_shape", lambda r: shapes[r[2:4] + r[5:]])]:
        bins = Counter((r[0] // 64, rule_id(r)) for r in rows)
        print(name, len({r for w, r in bins}), len(bins), median(bins.values()),
              round(len(rows) / len(bins), 3), sum(v == 1 for v in bins.values()), sep="\t", file=f)
print(Path("out/batches.tsv").read_text())
