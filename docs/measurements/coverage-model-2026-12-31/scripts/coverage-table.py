#!/usr/bin/env python3
"""coverage-table.py DIR: DIR/files.tsv and a summary from the llvm-cov summaries that coverage.sh wrote: functions, regions and branches of
src/buster/compiler/ that nothing ran, by file and by part of the tests."""
import json
import pathlib
import sys

where = pathlib.Path(sys.argv[1])
KINDS = ("functions", "regions", "branches")


def read(path):
    files = {}
    for f in json.loads(path.read_text())["data"][0]["files"]:
        name = f["filename"]
        if "/src/buster/compiler/" in name:
            files[name.split("/src/buster/compiler/")[1]] = {k: (f["summary"][k]["count"], f["summary"][k]["covered"]) for k in KINDS}
    return files


parts = {p.stem: read(p) for p in sorted(where.glob("*.json"))}
everything = parts["all"]
with open(where / "files.tsv", "w") as out:
    out.write("file\t" + "\t".join("%s\t%s not run" % (k, k) for k in KINDS) + "\n")
    for name, f in sorted(everything.items(), key=lambda item: item[1]["regions"][1] - item[1]["regions"][0]):
        out.write(name + "\t" + "\t".join("%d\t%d" % (f[k][0], f[k][0] - f[k][1]) for k in KINDS) + "\n")
print("%-10s %s" % ("part", "".join("%26s" % (k + " not run") for k in KINDS)))
for part, files in parts.items():
    row = ""
    for k in KINDS:
        count = sum(f[k][0] for f in files.values())
        missed = count - sum(f[k][1] for f in files.values())
        row += "%26s" % ("%d of %d, %.1f%%" % (missed, count, 100 * missed / count))
    print("%-10s %s" % (part, row))
for title, keep in (("the optimizer (opt/)", lambda n: n.startswith("opt/")), ("C++ (cxx/)", lambda n: n.startswith("cxx/")), ("the rest", lambda n: not n.startswith(("opt/", "cxx/")))):
    chosen = [f for n, f in everything.items() if keep(n)]
    if chosen:
        print("%-22s" % title + "".join("%26s" % ("%d of %d, %.1f%%" % (sum(f[k][0] - f[k][1] for f in chosen), sum(f[k][0] for f in chosen), 100 * sum(f[k][0] - f[k][1] for f in chosen) / max(1, sum(f[k][0] for f in chosen)))) for k in KINDS))
