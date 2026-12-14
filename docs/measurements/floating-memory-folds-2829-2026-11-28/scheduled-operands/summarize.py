import csv
import re
import sys
from pathlib import Path
from statistics import median

root = Path(sys.argv[1])
writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
writer.writerow(["target", "padding", "metric", "base_median", "candidate_median", "paired_change_pct", "pairs_lower", "pairs"])
for pad in ("ordinary", "0", "16", "32", "48"):
    data = (root / (pad + ".timing")).read_text()
    assert "time-runs: done, 0 failed processes" in data
    pairs = {}
    for line in data.splitlines():
        m = re.match(r"^run (\d+) list 1 (base|head)-(znver5|x86-64): ([\d.]+) ms wall, .*?, (\d+) user cycles, (\d+) instructions, status 0$", line)
        if m:
            pairs[int(m[1]), m[2], m[3]] = tuple(float(m[i]) for i in (4, 5, 6))
    assert len(pairs) == 32
    for arch in ("znver5", "x86-64"):
        for side in ("base", "head"):
            assert "Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739" in (root / f"{side}-{arch}-{pad}.verify").read_text()
        for i, metric in enumerate(("wall_ms", "user_cycles", "instructions")):
            base = [pairs[n, "base", arch][i] for n in range(1, 9)]
            head = [pairs[n, "head", arch][i] for n in range(1, 9)]
            change = [(h / b - 1) * 100 for b, h in zip(base, head)]
            writer.writerow([arch, pad, metric, median(base), median(head), f"{median(change):+.4f}", sum(x < 0 for x in change), len(change)])
