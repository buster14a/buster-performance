#!/usr/bin/env python3
# Summarizes the linker comparison's results directory: per list, each configuration's median wall time, its
# interquartile range, median user and system CPU, median peak RSS, failures; and the check pass's link and run status.
# usage: analyze.py RESULTS_DIR > summary.md
import csv
import glob
import os
import statistics
import sys

results = sys.argv[1]


def quantile(values, q):
    values = sorted(values)
    if not values:
        return float("nan")
    position = (len(values) - 1) * q
    low = int(position)
    high = min(low + 1, len(values) - 1)
    return values[low] + (values[high] - values[low]) * (position - low)


def read_time(path):
    rows = {}
    with open(path) as handle:
        for row in csv.DictReader(handle, delimiter="\t"):
            rows.setdefault(row["name"], []).append(row)
    summary = {}
    for name, runs in rows.items():
        ok = [r for r in runs if r["status"] == "0"]
        wall = [float(r["wall_us"]) for r in ok]
        summary[name] = {
            "runs": len(runs),
            "failures": len(runs) - len(ok),
            "median_ms": statistics.median(wall) / 1000 if wall else float("nan"),
            "q1_ms": quantile(wall, 0.25) / 1000,
            "q3_ms": quantile(wall, 0.75) / 1000,
            "user_ms": statistics.median([float(r["user_us"]) for r in ok]) / 1000 if ok else float("nan"),
            "sys_ms": statistics.median([float(r["sys_us"]) for r in ok]) / 1000 if ok else float("nan"),
            "maxrss_mb": statistics.median([float(r["maxrss_kb"]) for r in ok]) / 1024 if ok else float("nan"),
        }
    return summary


def read_check(path):
    rows = {}
    if os.path.exists(path):
        with open(path) as handle:
            for line in handle:
                fields = line.rstrip("\n").split("\t")
                if len(fields) >= 6:
                    rows[fields[0]] = {"link": fields[1], "seconds": fields[2], "bytes": fields[3], "run": fields[4], "sha": fields[5]}
    return rows


def fmt(value):
    if value != value:
        return "—"
    if value >= 100:
        return "%.0f" % value
    if value >= 10:
        return "%.1f" % value
    return "%.2f" % value


FORKING = ("mold", "wild", "bald")


def competitor(name):
    return not name.startswith("buster") and not name.startswith("bald_default") and not name.startswith("bald_incremental")


def headline():
    # One row per input and thread mode: buster's default and equal-work configurations against the fastest full link
    # by another linker (bald's output reuse and incremental modes are reported apart: they skip the link).
    rows = []
    for path in sorted(glob.glob(os.path.join(results, "time", "*.tsv"))):
        list_name = os.path.basename(path)[:-4]
        if ".eq" in list_name or ".one" in list_name or list_name.startswith("edit_"):
            continue
        summary = read_time(path)
        mode = list_name.rsplit(".", 1)[1]
        reuse = summary.get("bald_default", {}).get("median_ms", float("nan"))
        # Where the input was timed again with one output at a time (scripts/queue-one.sh), that list replaces it.
        one_path = path.replace("." + mode + ".tsv", ".one" + mode + ".tsv")
        if os.path.exists(one_path):
            summary = read_time(one_path)
            list_name = os.path.basename(one_path)[:-4]
        others = [(s["median_ms"], n) for n, s in summary.items() if competitor(n) and s["median_ms"] == s["median_ms"]]
        if not others:
            continue
        best_ms, best = min(others)
        eq_path = path.replace("." + mode + ".tsv", ".eq" + mode + ".tsv")
        eq = read_time(eq_path) if os.path.exists(eq_path) else {}
        suffix = "_1t" if mode == "1t" else ""
        mine = summary.get("buster" + suffix, {}).get("median_ms", float("nan"))
        mine_eq = summary.get("buster_eq" + suffix, eq.get("buster_eq" + suffix, {})).get("median_ms", float("nan"))
        # Where the equal-work row is in a later short list, compare it with the fastest other linker of that list.
        eq_best_ms, eq_best = best_ms, best
        if "buster_eq" + suffix not in summary and eq:
            eq_others = [(s["median_ms"], n) for n, s in eq.items() if competitor(n) and s["median_ms"] == s["median_ms"]]
            eq_best_ms, eq_best = min(eq_others)
        rows.append((list_name, best, best_ms, mine, mine_eq, eq_best, eq_best_ms, reuse))
    print("## Headline\n")
    print("| list | fastest other linker | its ms | buster ms | ratio | buster equal-work ms | against | ratio | bald output reuse ms |")
    print("| --- | --- | ---: | ---: | ---: | ---: | --- | ---: | ---: |")
    for (list_name, best, best_ms, mine, mine_eq, eq_best, eq_best_ms, reuse) in rows:
        print("| %s | %s | %s | %s | %s | %s | %s %s | %s | %s |" % (list_name, best, fmt(best_ms), fmt(mine), fmt(best_ms / mine) + "×",
                                                              fmt(mine_eq), eq_best, fmt(eq_best_ms), fmt(eq_best_ms / mine_eq) + "×", fmt(reuse)))
    print("\nratio: the other linker's median over buster's; above 1 buster is faster.\n")


def scaling():
    # Each linker's one-thread median over its own-threads median, per input with both lists.
    families = [("buster", "buster", "buster_1t"), ("buster equal-work", "buster_eq", "buster_eq_1t"), ("bald", "bald", "bald_1t"),
                ("wild", "wild", "wild_1t"), ("mold", "mold", "mold_1t"), ("lld", "lld", "lld_1t"), ("gold", "gold_mt", "gold_1t")]
    inputs = sorted({os.path.basename(p)[:-7] for p in glob.glob(os.path.join(results, "time", "*.mt.tsv"))})
    print("## Scaling\n")
    print("One-thread median / own-threads median (ms), and the speedup. An input timed again with one output at a time")
    print("(`.onemt`, `.one1t`) is shown from those lists.\n")
    print("| input | " + " | ".join(f[0] for f in families) + " |")
    print("| --- |" + " ---: |" * len(families))
    for name in inputs:
        mt_path = os.path.join(results, "time", name + ".mt.tsv")
        one_path = os.path.join(results, "time", name + ".1t.tsv")
        if os.path.exists(os.path.join(results, "time", name + ".onemt.tsv")):
            mt_path = os.path.join(results, "time", name + ".onemt.tsv")
            one_path = os.path.join(results, "time", name + ".one1t.tsv")
        if name.startswith("synth_pe") or not os.path.exists(one_path):
            continue
        mt = read_time(mt_path)
        one = read_time(one_path)
        cells = []
        for (_, m, o) in families:
            a = one.get(o, {}).get("median_ms", float("nan"))
            b = mt.get(m, {}).get("median_ms", float("nan"))
            cells.append("—" if a != a or b != b else "%s / %s = %.2f×" % (fmt(a), fmt(b), a / b))
        print("| %s | %s |" % (name, " | ".join(cells)))
    print()


print("# Linker comparison summary\n")
headline()
scaling()
for path in sorted(glob.glob(os.path.join(results, "time", "*.tsv"))):
    list_name = os.path.basename(path)[:-4]
    summary = read_time(path)
    check = read_check(os.path.join(results, "check", list_name + ".tsv"))
    shas = {}
    for name, c in check.items():
        shas.setdefault(c["sha"], []).append(name)
    print("## %s\n" % list_name)
    print("| config | median ms | IQR ms | user ms | sys ms | peak RSS MB | output bytes | link/run | output sha | runs (fail) |")
    print("| --- | ---: | --- | ---: | ---: | ---: | ---: | --- | --- | ---: |")
    best = min((s["median_ms"] for s in summary.values() if s["median_ms"] == s["median_ms"]), default=float("nan"))
    for name, s in sorted(summary.items(), key=lambda item: (item[1]["median_ms"] != item[1]["median_ms"], item[1]["median_ms"])):
        c = check.get(name, {})
        print("| %s | %s | %s–%s | %s | %s | %s | %s | %s/%s | %s | %d (%d) |" % (
            name, fmt(s["median_ms"]), fmt(s["q1_ms"]), fmt(s["q3_ms"]), fmt(s["user_ms"]), fmt(s["sys_ms"]),
            fmt(s["maxrss_mb"]), c.get("bytes", "?"), c.get("link", "?"), c.get("run", "?"), c.get("sha", "?"),
            s["runs"], s["failures"]))
    print()
