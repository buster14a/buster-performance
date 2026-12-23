#!/usr/bin/env python3
"""buster#6135, X0.5: where the dispatch slots go, and what fetching ahead gives. usage: split.py budget-split-PAD.txt...

Zen 5 dispatches up to 8 ops a cycle. AMD's counters give the slots that the front end left empty (L1I and op-cache misses, and
the restart behind a mispredict), those that the back end stopped (data that isn't there yet, full queues) and the retired ops;
the rest went to ops of a wrong path. The back end's part is split by whether the oldest op was waiting for a load."""
import collections
import statistics
import sys

TEXT = ("lex", "intern", "pp", "structure")
PASSES = ("declarations", "definitions", "plain", "class-instances", "function-instances")
READER_UNITS = ("containers", "regex", "ranges", "llvm", "json")
C_UNITS = ("sqlite3.c", "raddbg_main.c", "radbin_main.c")


def read(paths):
    # (kind, unit, pad, set, round) -> row -> [units, counters...]
    runs = collections.defaultdict(dict)
    share = 100.0
    key = None
    for path in paths:
        for line in open(path):
            if line.startswith("= "):
                key = tuple(line.split()[1:6])
            elif line.startswith("#") or key is None:
                continue
            else:
                f = line.rstrip("\n").split("\t")
                if f[0] in TEXT + ("other", "tape"):
                    runs[key][f[0]] = [0] + [int(x) for x in f[1:]]
                elif f[0] in PASSES:
                    runs[key][f[0]] = [int(x) for x in f[1:]]
                elif f[0] == "tokens":
                    runs[key]["tokens"] = int(f[1])
                elif f[0] == "running":
                    share = min(share, float(f[1]))
                elif f[0] == "counts":
                    share = min(share, float(dict(x.split("=") for x in f[1:] if "=" in x)["running"]))
    return runs, share


def main():
    runs, share = read(sys.argv[1:])
    pads = sorted({k[2] for k in runs}, key=int)
    rounds = sorted({k[4] for k in runs}, key=int)

    def get(kind, unit, events, rows, column):
        """The median over rounds, then over placements, of a counter summed over rows."""
        values = []
        for pad in pads:
            per = [sum(runs[kind, unit, pad, events, r][x][column] for x in rows) for r in rounds if (kind, unit, pad, events, r) in runs]
            values.append(statistics.median(per))
        return statistics.median(values)

    def slots(name, members, rows, tokens):
        cycles = sum(get(k, u, "C", rows, 1) for k, u in members)
        front = sum(get(k, u, "C", rows, 3) for k, u in members)
        back = sum(get(k, u, "C", rows, 4) for k, u in members)
        ops = sum(get(k, u, "C", rows, 5) for k, u in members)
        stalled = sum(get(k, u, "D", rows, 3) for k, u in members)
        loads = sum(get(k, u, "D", rows, 4) for k, u in members)
        code = sum(get(k, u, "D", rows, 5) for k, u in members)
        all_slots = 8 * cycles
        memory = back * loads / stalled if stalled else 0
        wrong = all_slots - front - back - ops
        per = cycles / tokens
        print(f"| {name} | {per:.1f} | {100 * ops / all_slots:.0f}% | **{100 * front / all_slots:.0f}%** | {100 * memory / all_slots:.0f}% | {100 * (back - memory) / all_slots:.0f}% | "
              f"{100 * wrong / all_slots:.0f}% | {per * front / all_slots:.1f} | {per * memory / all_slots:.1f} | {1000 * code / tokens:.0f} |")

    print(f"{len(rounds)} rounds at each of {len(pads)} placements. The counters ran {share:.2f}% of the time.\n")
    print("## Where the dispatch slots go\n")
    head = "| Work | Cycles a token | Retired | Front end | Loads | Rest of the back end | Wrong path | Front end, cycles a token | Loads, cycles a token | Code lines from beyond L2, 1,000 tokens |"
    print(head)
    print("| --- |" + " ---: |" * 9)
    texts = [u for u in dict.fromkeys(k[1] for k in runs if k[0] == "text") if not u.startswith("empty")]
    token = {u: next(v["tokens"] for k, v in runs.items() if k[0] == "text" and k[1] == u) for u in texts}
    cxx = [u for u in texts if u not in C_UNITS]
    slots("Text, 17 C++ units", [("text", u) for u in cxx], TEXT, sum(token[u] for u in cxx))
    for stage in TEXT:
        slots(f"… {stage}", [("text", u) for u in cxx], (stage,), sum(token[u] for u in cxx))
    for u in ("containers", "llvm") + C_UNITS:
        slots(f"Text, `{u}`", [("text", u)], TEXT, token[u])
    for method, title in (("read", "Reader"), ("tape", "Template tape")):
        for p in PASSES:
            if method == "tape" and p in ("declarations", "plain"):
                continue
            n = sum(next(v[p][0] for k, v in runs.items() if k[0] == method and k[1] == u) for u in READER_UNITS)
            slots(f"{title}: {p}, 5 units", [(method, u) for u in READER_UNITS], (p,), n)

    print("\n## Fetching the lines of a name further on\n")
    print("| Pass | Unit | Cycles a token | With fetching | Ratio | Placements | From L2, 1,000 tokens | From L3 | Memory | With fetching: L2 | L3 | Memory |")
    print("| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    for p in PASSES[:3]:
        for u in READER_UNITS:
            ratios, base, ahead = [], [], []
            for pad in pads:
                a = [runs["plain", u, pad, "A", r][p][1] for r in rounds]
                b = [runs["ahead", u, pad, "A", r][p][1] for r in rounds]
                ratios.append(statistics.median(y / x for x, y in zip(a, b)))
                base.append(statistics.median(a))
                ahead.append(statistics.median(b))
            n = next(v[p][0] for k, v in runs.items() if k[0] == "plain" and k[1] == u)
            fills = [[1000 * get(arm, u, "B", (p,), c) / n for c in (3, 4, 5)] for arm in ("plain", "ahead")]
            print(f"| {p} | `{u}` | {statistics.median(base) / n:.1f} | {statistics.median(ahead) / n:.1f} | **{statistics.median(ratios):.3f}** | {min(ratios):.3f} to {max(ratios):.3f} | "
                  + " | ".join(f"{x:.0f}" for x in fills[0] + fills[1]) + " |")


main()
