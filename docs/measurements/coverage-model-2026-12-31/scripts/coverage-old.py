"""coverage-old.py DIR OUT.tsv [one|later]: the counters that a defect's program (or a later fixture) runs and the base never ran, from
llvm-profdata's text form."""
import collections
import pathlib
import subprocess
import sys


def counters(path):
    text = subprocess.run(["/usr/lib/llvm-23/bin/llvm-profdata", "merge", "-text", str(path)], capture_output=True, text=True).stdout
    out = {}
    for block in text.split("\n\n"):
        lines = [l for l in block.splitlines() if l and not l.startswith((":", "#"))]
        if len(lines) >= 3:
            count = int(lines[2])
            out[(lines[0], lines[1])] = [int(x) for x in lines[3 : 3 + count]]
    return out


where = pathlib.Path(sys.argv[1])
base = counters(where / "base.profdata")
total = sum(len(v) for v in base.values())
rows = ["program\ton\tcounters run\tnew counters\tnew functions\twhere"]
tally = collections.Counter()
kind = sys.argv[3] if len(sys.argv) > 3 else "one"
for path in sorted(where.glob(kind + "-*.profdata")):
    name, on = path.stem[len(kind) + 1 :].rsplit("-", 1)
    ran = new = 0
    functions, places = [], collections.Counter()
    for key, values in counters(path).items():
        old = base.get(key, [0] * len(values))
        fresh = sum(1 for a, b in zip(values, old) if a and not b)
        ran += sum(1 for a in values if a)
        new += fresh
        if fresh:
            places[key[0].split(":")[-1].split(";")[-1]] += fresh
            if not any(old):
                functions.append(key[0].split(":")[-1].split(";")[-1])
    tally["programs"] += 1
    tally["with new counters"] += new > 0
    tally["with new functions"] += bool(functions)
    rows.append("\t".join((name, on, str(ran), str(new), " ".join(functions[:6]), " ".join("%s:%d" % x for x in places.most_common(4)))))
pathlib.Path(sys.argv[2]).write_text("\n".join(rows) + "\n")
print(total, "counters in the functions that the base entered,", sum(1 for v in base.values() for a in v if a), "of them run;", dict(tally))
