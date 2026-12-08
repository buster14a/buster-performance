#!/usr/bin/env python3
# summarize.py RESULTS_DIR: one table of a directory of linkbench's .tsv files: an input a row, and for each mode (1t:
# one lane on CPU 2; mt: default lanes) the median wall ms of each buster configuration (the names without their _1t)
# and of the fastest other linker of the same list.
import collections, glob, os, statistics, sys

titles = collections.OrderedDict([
    ("hello_pie", "hello, PIE"), ("hello_static", "hello, static"), ("sqlite_o", "SQLite `-O2`"), ("sqlite_g", "SQLite `-O2 -g`"),
    ("raddbg", "RAD Debugger unit, `-O0 -g`"), ("synth_o", "512 C objects `-O2`"), ("synth_static", "512 C objects `-O2`, static"),
    ("synth_g", "512 C objects `-O2 -g`"), ("buster_self", "buster's 45 objects, static `-g`"), ("synthcpp_o", "128 C++ objects `-O2`"),
    ("synthcpp_g", "128 C++ objects `-O2 -g`")])
others = ("bald", "wild", "mold", "lld")

def medians(path):
    rows = collections.OrderedDict()
    with open(path) as f:
        header = f.readline().rstrip("\n").split("\t")
        for line in f:
            p = dict(zip(header, line.rstrip("\n").split("\t")))
            rows.setdefault(p["name"].replace("_1t", ""), []).append(float(p["wall_us"]) / 1000)
    return collections.OrderedDict((n, statistics.median(v)) for n, v in rows.items())

def fmt(v):
    return "%.3f" % v if v < 10 else "%.2f" % v if v < 100 else "%.1f" % v

def main():
    directory = sys.argv[1]
    data = {}
    labels = []
    for path in glob.glob(os.path.join(directory, "*.tsv")):
        name = os.path.basename(path)[:-4]
        data[name] = medians(path)
        for label in data[name]:
            if label not in others and label not in labels:
                labels.append(label)
    order = sys.argv[2].split(",") if len(sys.argv) > 2 else labels
    for mode, title in (("1t", "One lane, CPU 2"), ("mt", "Default lanes")):
        print("%s:\n" % title)
        print("| Input | " + " | ".join(order) + " | %s / %s | fastest other |" % (order[-1], order[0]))
        print("| --- | " + " | ".join("---:" for _ in order) + " | ---: | --- |")
        for key, text in titles.items():
            m = data.get("%s.%s" % (key, mode))
            if not m:
                continue
            best = min(((v, n) for n, v in m.items() if n in others), default=None)
            cells = [fmt(m[l]) if l in m else "" for l in order]
            ratio = "%+.1f%%" % ((m[order[-1]] / m[order[0]] - 1) * 100) if order[0] in m and order[-1] in m else ""
            print("| %s | %s | %s | %s |" % (text, " | ".join(cells), ratio, "%s %s" % (best[1], fmt(best[0])) if best else ""))
        print()

main()
