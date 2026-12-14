#!/usr/bin/env python3
import collections
import glob
import os
import statistics
import sys

TITLES = collections.OrderedDict([
    ("hello_pie", "hello, PIE"),
    ("hello_static", "hello, static"),
    ("sqlite_o", "SQLite `-O2`"),
    ("sqlite_g", "SQLite `-O2 -g`"),
    ("raddbg", "RAD Debugger unit, `-O0 -g`"),
    ("synth_o", "512 C objects `-O2`"),
    ("synth_g", "512 C objects `-O2 -g`"),
    ("buster_self", "buster's 45 objects, static `-g`"),
    ("synthcpp_o", "128 C++ objects `-O2`"),
    ("synthcpp_g", "128 C++ objects `-O2 -g`"),
])
OTHERS = ("bald", "wild", "mold", "lld")


def medians(path):
    rows = collections.OrderedDict()
    with open(path) as f:
        header = f.readline().rstrip("\n").split("\t")
        for line in f:
            p = dict(zip(header, line.rstrip("\n").split("\t")))
            rows.setdefault(p["name"].replace("_1t", ""), []).append(float(p["wall_us"]) / 1000.0)
    return collections.OrderedDict((n, statistics.median(v)) for n, v in rows.items())


def fmt(v):
    return "%.3f" % v if v < 10 else "%.2f" % v if v < 100 else "%.1f" % v


def main():
    directory = sys.argv[1]
    order = sys.argv[2].split(",") if len(sys.argv) > 2 else ["main", "cur"]
    fresh_dir = sys.argv[3] if len(sys.argv) > 3 else ""
    data = {}
    for path in glob.glob(os.path.join(directory, "*.tsv")):
        name = os.path.basename(path)[:-4]
        data[name] = medians(path)

    for mode, title in (("1t", "One lane, CPU 2"), ("mt", "Default lanes")):
        print("%s:\n" % title)
        print("| Input | " + " | ".join(order) + " | %s / %s | fastest other |" % (order[-1], order[0]))
        print("| --- | " + " | ".join("---:" for _ in order) + " | ---: | --- |")
        for key, text in TITLES.items():
            m = data.get("%s.%s" % (key, mode))
            if not m:
                continue
            best = min(((v, n) for n, v in m.items() if n in OTHERS), default=None)
            cells = [fmt(m[l]) if l in m else "" for l in order]
            ratio = "%+.1f%%" % ((m[order[-1]] / m[order[0]] - 1.0) * 100.0) if order[0] in m and order[-1] in m else ""
            print("| %s | %s | %s | %s |" % (text, " | ".join(cells), ratio, "%s %s" % (best[1], fmt(best[0])) if best else ""))
        print()

    if "main" in order and "cur" in order:
        print("1t -> mt scaling (linkbench medians):\n")
        print("| Input | main 1t | main mt | main scale | cur 1t | cur mt | cur scale | cur vs main (mt) |")
        print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
        for key, text in TITLES.items():
            m1 = data.get(f"{key}.1t")
            mm = data.get(f"{key}.mt")
            if not m1 or not mm or "main" not in m1 or "cur" not in m1:
                continue
            ms = m1["main"] / mm["main"]
            cs = m1["cur"] / mm["cur"]
            pct = (mm["cur"] / mm["main"] - 1.0) * 100.0
            print(f"| {text} | {fmt(m1['main'])} | {fmt(mm['main'])} | {ms:.2f}x | {fmt(m1['cur'])} | {fmt(mm['cur'])} | {cs:.2f}x | {pct:+.1f}% |")
        print()

    if fresh_dir and os.path.isdir(fresh_dir):
        print("Fresh-file output (mt-frsh):\n")
        print("| Input | main mt-frsh | cur mt-frsh | delta |")
        print("| --- | ---: | ---: | ---: |")
        for key, text in TITLES.items():
            p = os.path.join(fresh_dir, f"{key}.mt.tsv")
            if not os.path.exists(p):
                continue
            fm = medians(p)
            if "main" in fm and "cur" in fm:
                pct = (fm["cur"] / fm["main"] - 1.0) * 100.0
                print(f"| {text} | {fmt(fm['main'])} | {fmt(fm['cur'])} | {pct:+.1f}% |")
        print()


if __name__ == "__main__":
    main()
