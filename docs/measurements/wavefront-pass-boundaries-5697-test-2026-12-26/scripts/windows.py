"""Make a frozen, greedy schedule and count two proxies for a matcher's rules."""
from collections import Counter
from pathlib import Path
from statistics import median

sizes = [list(map(int, row.split())) for row in Path('bin/sizes').read_text().splitlines()]
assert len(sizes) == 2544 and sum(s[1] for s in sizes) == 282115
limit = 1 << 20
windows = []
first = keep = peak = nrows = 0


def finish(end):
    assert end > first
    assert keep + peak <= limit or end == first + 1
    windows.append((first, end, end - first, nrows, keep, peak, keep + peak))


for i, (fi, rows, data, scratch, ra) in enumerate(sizes):
    assert i == fi
    if fi > first and keep + data + scratch + max(peak, ra) > limit:
        finish(fi)
        first = fi
        keep = peak = nrows = 0
    keep += data + scratch
    peak = max(peak, ra)
    nrows += rows
finish(len(sizes))
width = max(w[2] for w in windows)
with open("bin/windows.h", "w") as f:
    print("#define MAX_COUNT", width, file=f)
    print("static const uint32_t ends[] = {", ",".join(str(w[1]) for w in windows), "};", file=f)
with open("out/windows.tsv", "w") as f:
    print("first", "end", "functions", "rows", "retained_B", "max_ra_B", "total_B", sep="\t", file=f)
    for w in windows:
        print(*w, sep="\t", file=f)
print("windows", len(windows), "max_fns", width, "oversize", sum(w[6] > limit for w in windows),
      "singleton_fns", sum(w[2] == 1 for w in windows),
      "singleton_rows", sum(w[3] for w in windows if w[2] == 1))

# These counts are from an untimed, separate instrumented build.
visits = [tuple(map(int, line.split())) for line in Path('bin/visits').read_text().splitlines()]
assert sum(len(row) - 3 for row in visits) == 213705
print("dispatches", len(visits), "virtual_mops", sum(len(r) - 3 for r in visits))
with open("out/batches.tsv", "w") as f:
    print("functions", "proxy", "windows", "visits", "batches", "mean", "median", "singletons", sep="\t", file=f)
    for span in (1, 16, 64, 256, "1MiB"):
        ids = ([n for n, w in enumerate(windows) for _ in range(w[2])] if span == "1MiB"
               else [i // span for i in range(len(sizes))])
        for name, key in [("opcode", lambda row: row[1]), ("opcode_type", lambda row: row[1:3]),
                          ("opcode_type_emit", lambda row: row[1:])]:
            groups = Counter((ids[r[0]], key(r)) for r in visits)
            print(span, name, len(set(ids)), len(visits), len(groups), round(len(visits)/len(groups), 3),
                  median(groups.values()), sum(v == 1 for v in groups.values()), sep="\t", file=f)
print(Path("out/batches.tsv").read_text())
