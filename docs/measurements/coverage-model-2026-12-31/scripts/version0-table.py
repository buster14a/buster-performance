#!/usr/bin/env python3
"""version0-table.py RUN ATTRIBUTION/*.tsv: PROTOCOL.md, B3. Which defects of the development set each seed found, on each revision.

A find belongs to a defect if the merge that makes it pass is the defect's fix and pilot/version0-matches.tsv, written by hand, says that the find's
behaviour is the defect's. (A merge often fixes more than one thing.) Prints a line for each revision and seed, the spread, the finds by
merge, and what was found outside the development set."""
import collections
import json
import pathlib
import re
import statistics
import sys

here = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(here))
sys.dont_write_bytecode = True
import intervals

record = here.parent
REVISIONS = {"07992c42": "23 Dec", "703deb72": "27 Dec", "a59d6f22": "29 Dec"}


def table(path):
    lines = path.read_text().splitlines()
    head = lines[0].split("\t")
    return [dict(zip(head, l.split("\t"))) for l in lines[1:] if not l.startswith("#")]


defects = [d for d in table(record / "development/defects.tsv") if d["kind"] == "compiler"]
matches = record / "pilot/version0-matches.tsv"
judged = table(matches) if matches.exists() else []
finds = [f for name in sys.argv[2:] for f in table(pathlib.Path(name))]
done = [json.loads(p.read_text()) for p in pathlib.Path(sys.argv[1]).glob("*/*/*/done.json")]
print("revision  seed  CPU min  defects of the set  found  share  95% interval  finds attributed")
for rev, day in REVISIONS.items():
    has = {d["id"] for d in defects if d[day] == "wrong"}
    shares, union = [], set()
    for seed in sorted({d["seed"] for d in done if d["revision"] == rev}):
        mine = [f for f in finds if f["revision"] == rev and f["seed"] == str(seed)]
        found = set()
        for f in mine:
            for m in judged:
                if m["merge"] == f["merge"] and m["tool"] == f["tool"] and m["mode"] in ("any", f["mode"]) and re.search(m["reason"], f["reason"]):
                    found |= set(m["defects"].split()) & has
        cpu = sum(d["cpu"] for d in done if d["revision"] == rev and d["seed"] == seed) / 60
        low, high = intervals.wilson(len(found), len(has))
        shares.append(len(found) / len(has))
        union |= found
        print("%s  %d  %.1f  %d  %d  %.1f%%  %.1f%% to %.1f%%  %d   %s" % (rev, seed, cpu, len(has), len(found), 100 * shares[-1], 100 * low, 100 * high, len(mine), " ".join(sorted(found))))
    if len(shares) > 1:
        print("%s  all  found by any seed %d of %d, mean %.1f%%, from %.1f%% to %.1f%%, standard deviation %.1f points" % (rev, len(union), len(has), 100 * statistics.mean(shares), 100 * min(shares), 100 * max(shares), 100 * statistics.stdev(shares)))
by = collections.Counter((f["merge"], f["tool"], f["mode"], f["result"] if f["tool"] != "calls" else "") for f in finds)
# What the finds are. The second number counts those that attribute.py leaves out: another wording, or references that differ.
print("\nwhat the finds are: revision, all lines, no find by B3 (wording, references differ), refused by name (a known gap), a defect of the set, another fixed fault, still fails and not refused by name")
NAMED = re.compile(r"is not supported|unknown builtin|incompatible with -O0 fallback|takes -O0's code")
set_merges = {d["merge"] for d in defects if d["merge"]}
for rev in REVISIONS:
    mine = [f for f in finds if f["revision"] == rev]
    every = sum(d["finds"] for d in done if d["revision"] == rev and any(f["seed"] == str(d["seed"]) for f in mine))
    kind = collections.Counter()
    others = set()
    for f in mine:
        hit = any(m["merge"] == f["merge"] and m["tool"] == f["tool"] and m["mode"] in ("any", f["mode"]) and re.search(m["reason"], f["reason"]) for m in judged)
        named = NAMED.search(f["reason"]) and f["result"] not in ("wrong", "crash", "beside", "split")
        what = "set" if hit else "named" if named else "still" if f["merge"] in ("fails on H", "can't be judged", "passes on its own revision") else "other"
        kind[what] += 1
        if what == "other":
            others.add(f["merge"])
    print("%s  %d  %d  %d  %d  %d (%d merges)  %d" % (rev, every, every - len(mine), kind["named"], kind["set"], kind["other"], len(others), kind["still"]))
print("\nCPU seconds and finds by tool")
for tool in ("gen", "calls", "tokfuzz", "csmith", "fuzz"):
    d = [x for x in done if x["share"].startswith(tool)]
    print("%-8s %7.0f s  %8d programs  %6d lines" % (tool, sum(x["cpu"] for x in d), sum(x["programs"] for x in d), sum(x["finds"] for x in d)))
print("\nfinds by merge")
fixes = collections.defaultdict(list)
for d in defects:
    fixes[d["merge"]].append(d["id"])
if len(finds):  # pilot/version0-finds.tsv: one line for all finds of a seed that say the same
    rows = {}
    for f in sorted(finds, key=lambda f: float(f["cpu"])):
        message = re.sub(r"0x[0-9a-f]+|\d+", "N", re.sub(r"/tmp/\S+ (error: )?|status \d+: ", "", f["reason"]))[:110] if f["result"] not in ("wrong", "beside") else ""
        key = (f["revision"], f["seed"], f["tool"], f["mode"], f["driver"], f["result"][:60], f["merge"], message)
        rows.setdefault(key, [0, f["cpu"], f["case"]])[0] += 1
    lines = ["revision\tseed\ttool\tmode\tdriver\tresult\tmerge\tmessage\tfinds\tfirst after CPU s\tfirst case"]
    lines += ["\t".join(k + (str(v[0]), v[1], v[2])) for k, v in sorted(rows.items())]
    (record / "pilot/version0-finds.tsv").write_text("\n".join(lines) + "\n")
for (merge, tool, mode, result), n in by.most_common():
    print("%6d  %-28s %-8s %-7s %-10s %s" % (n, merge, tool, mode, result, " ".join(fixes.get(merge, []))))
