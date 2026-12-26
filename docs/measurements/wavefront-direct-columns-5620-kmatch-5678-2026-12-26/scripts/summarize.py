"""Summarize complete Latin squares only. Positive deltas mean cycles saved."""
import csv
from collections import defaultdict
from pathlib import Path
from statistics import median, quantiles
import sys

N = 282115
pads = [0, 512, 1024]
cols = ["stock", "post", "stock_early", "early", "direct", "restore"]
bat = ["ready", "opcode", "key", "scalar", "compress", "hist"]


def read(name, arms, regions):
    data = defaultdict(dict)
    positions = defaultdict(list)
    with open(f"out/{name}.csv") as f:
        for row in csv.DictReader(f):
            rep, pad, arm, r = int(row["round"]), int(row["pad"]), row["arm"], row["region"]
            assert rep in range(24) and pad in pads and arm in arms and r in regions
            assert row["enabled_ns"] == row["running_ns"] and int(row["running_ns"]) > 0
            key = (rep, pad)
            assert key not in data[arm, r]
            scale = 32 if r == "repeat32" else 1
            u, inst, miss, k = [int(row[e]) / scale for e in
                                 ("cycles:u", "instructions:u", "branch-misses:u", "cycles:k")]
            data[arm, r][key] = (u, inst, miss, k, u+k)
            positions[arm, r, pad].append(int(row["position"]))
    for arm in arms:
        for region in regions:
            assert len(data[arm, region]) == len(pads) * 24
            for pad in pads:
                assert sorted(positions[arm, region, pad]) == sorted(4 * list(range(6)))
    return data


def stats(series):
    by_pad = [median(v for (rep, p), v in series.items() if p == pad) for pad in pads]
    values = list(series.values())
    q1, _, q3 = quantiles(values, n=4, method="inclusive")
    return [median(by_pad), *by_pad, q1, median(values), q3]


def table(test, data, arms, region, dest):
    for arm in arms:
        metrics = data[arm, region]
        u, ins, mis, k, both = [stats({key: vals[j] for key, vals in metrics.items()}) for j in range(5)]
        assert all(q > 0 for q in u)
        numerics = [u[0], k[0], both[0], ins[0], mis[0], ins[0]/u[0], u[0]/N, ins[0]/N, mis[0]/N]
        per_row = [v[0] / N for v in metrics.values()]
        print(test, region, arm, *[round(v,5) for v in numerics], *[round(v/N,4) for v in u[1:]],
              round(min(per_row),4), round(max(per_row),4), sep="\t", file=dest)


def contrast(data, base, test, f, before="total", after="total"):
    for j, which in ((0,"user"), (4,"user+kernel")):
        d = {key: a[j] - data[test,after][key][j] for key,a in data[base,before].items()}
        row = stats(d)
        print(base+"."+before, test+"."+after, which, *[round(v,1) for v in row],
              sum(v > 0 for v in d.values()), len(d), sep="\t", file=f)


def summarize(test):
    arms, regions = (cols, ["producer","total"]) if test == "columns" else (bat, ["first","repeat32"])
    data = read(test, arms, regions)
    path = Path(f"out/{test}-summary.tsv")
    with path.open("w") as f:
        print("test", "region", "arm", "cycles:u", "cycles:k", "u+k", "insns:u", "misses:u", "IPC",
              "cyc:u/row", "insns:u/row", "misses:u/row", "u/row@0", "u/row@512", "u/row@1024",
              "q1:u/row", "p50:u/row", "q3:u/row", "min:u/row", "max:u/row", sep="\t", file=f)
        for r in regions:
            table(test, data, arms, r, f)
    print(path.read_text())
    if test == "columns":
        path = Path("out/paired.tsv")
        with path.open("w") as f:
            print("base", "test", "scope", "saving", "@0", "@512", "@1024", "q1", "median", "q3",
                  "wins", "pairs", sep="\t", file=f)
            for a in ("stock","post"):
                contrast(data, a, a, f, "total", "producer")
            for base, alt in [("stock","post"), ("stock","stock_early"), ("stock","direct"),
                              ("stock","restore"), ("stock_early","early"), ("stock_early","direct"),
                              ("stock_early","restore"), ("post","direct"), ("early","direct"),
                              ("early","restore"), ("restore","direct")]:
                contrast(data, base, alt, f)
        print(path.read_text())


for test in sys.argv[1:] or ["columns","match"]:
    summarize(test)
