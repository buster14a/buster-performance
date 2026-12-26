"""Reproduce the two sets of five, per-placement results and paired checks."""
import csv
from pathlib import Path
from statistics import mean, median

out = Path(__file__).resolve().parents[1] / "out"
records = list(csv.DictReader((out / "pmu.csv").open()))
events = ["cycles:u", "instructions:u", "branches:u", "branch-misses:u", "r02aa:u", "r01aa:u"]
assert len(records) == 2 * 5 * 3 * 8
p = {(int(r["block"]), int(r["rep"]), int(r["pad"]), r["arm"], r["mode"]):
     [int(r[k]) for k in events] for r in records}
assert len(p) == len(records)
assert min(float(r[field]) for r in records for field in ("running_pct", "oc_running_pct")) >= 99.9
assert all(r["sink"] == r["oc_sink"] for r in records)
pads = (0, 512, 1024)
terms = {"stock": ("stock", "all", "load"), "control": ("control", "all", "load"),
         "stage": ("stage", "all", "load"), "K-Match": ("stock", "match", "live")}
rows = 282115


def estimate(block, pad, term, e):
    arm, a, b = terms[term]

    def count(mode):
        def avg(at):
            return mean(p[block, i, at, arm, mode][e] for i in range(5))
        return avg(pad) if pad != "all" else median(map(avg, pads))
    return (count(a) - count(b)) / 10


def single(block, rep, pad, term):
    arm, a, b = terms[term]
    return (p[block, rep, pad, arm, a][0] - p[block, rep, pad, arm, b][0]) / 10


with (out / "summary.tsv").open("w") as f, (out / "paired.tsv").open("w") as g:
    print("block", "pad", "term", *events, "cycles/row", "bmiss/row", "op_cache_pct", sep="\t", file=f)
    print("block", "pad", "control_minus_stage", "median_paired", "min_paired", "max_paired",
          "wins", "pairs", "prediction_error_pct", sep="\t", file=g)
    for block in (1, 2):
        for pad in (*pads, "all"):
            cyc = {}
            for name in terms:
                vals = [estimate(block, pad, name, e) for e in range(len(events))]
                cyc[name] = vals[0]
                print(block, pad, name, *(round(x, 2) for x in vals), round(vals[0]/rows, 4),
                      round(vals[3]/rows, 5), round(100*vals[4]/(vals[4]+vals[5]), 3), sep="\t", file=f)
            pairs = [single(block, i, at, "control") - single(block, i, at, "stage")
                     for at in (pads if pad == "all" else (pad,)) for i in range(5)]
            error = abs(47.95e6 - cyc["stage"]) / cyc["stage"]
            print(block, pad, round(cyc["control"]-cyc["stage"], 2), round(median(pairs), 2),
                  round(min(pairs), 2), round(max(pairs), 2), sum(x > 0 for x in pairs), len(pairs),
                  round(100*error, 3), sep="\t", file=g)
pooled = [single(b, i, at, "control") - single(b, i, at, "stage")
          for b in (1, 2) for i in range(5) for at in pads]
print("all pairs: min/median/max cycles saved", min(pooled), median(pooled), max(pooled))
print((out / "paired.tsv").read_text())
print("\n".join(row for row in (out / "summary.tsv").read_text().splitlines() if row.split("\t")[1] in ("pad", "all")))
