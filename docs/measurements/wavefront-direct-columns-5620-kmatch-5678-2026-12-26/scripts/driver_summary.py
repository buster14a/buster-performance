"""Read the actual wf_bench output. Compare the two modes at each matching pad."""
from collections import defaultdict
from pathlib import Path
from statistics import median, quantiles

data = defaultdict(dict)
for line in Path("out/driver.raw").read_text().splitlines():
    if not line.startswith("sample "):
        continue
    rec = dict(token.split("=") for token in line.split()[1:])
    index = rec["state"], rec["label"]
    round_id = int(rec["round"])
    assert round_id not in data[index]
    data[index][round_id] = int(rec["wall_ns"])

assert len(data) == 12
with open("out/driver.tsv", "w") as out:
    print("state", "pad", "original_ns", "vector_ns", "vector/original", "saved_percent",
          "paired_q1_ns", "paired_median_ns", "paired_q3_ns", "wins", "pairs", sep="\t", file=out)
    for state in ("self", "other"):
        for pad in (0, 1056, 2112):
            a, b = [data[state, f"p{pad}a{arm}"] for arm in (0, 1)]
            assert set(a) == set(b) == set(range(1, 32))
            baseline, candidate = median(a.values()), median(b.values())
            ratio = candidate / baseline
            diff = [a[i] - b[i] for i in a]
            q = quantiles(diff, n=4, method="inclusive")
            print(state, pad, baseline, candidate, round(ratio, 6), round(100 * (1-ratio), 4),
                  *q, sum(v > 0 for v in diff), len(diff), sep="\t", file=out)
print(Path("out/driver.tsv").read_text())
