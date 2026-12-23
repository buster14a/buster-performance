#!/usr/bin/env python3
"""buster#6135, X0.5: what the tables' fresh memory costs the reader. usage: fresh.py budget-fresh-PAD.txt...

The runs whose tables were there before the clock started (ready-*) aren't shown: each came right after one with small pages, so
that the kernel had no free 2 MiB pages for them, unlike in X0.2's rounds."""
import collections
import statistics
import sys

PASSES = ("declarations", "definitions", "plain", "class-instances", "function-instances")
UNITS = ("containers", "regex", "ranges", "llvm", "json")


def main():
    runs = collections.defaultdict(dict)
    key = None
    for path in sys.argv[1:]:
        for line in open(path):
            if line.startswith("= "):
                _, arm, unit, pad, _, r = line.split()
                key = (arm, unit, pad, r)
            elif key and line.split("\t")[0] in PASSES:
                f = line.rstrip("\n").split("\t")
                runs[key][f[0]] = [int(x) for x in f[1:]]
    pads = sorted({k[2] for k in runs}, key=int)
    rounds = sorted({k[3] for k in runs}, key=int)

    def get(arm, unit, passes, column):
        return statistics.median(statistics.median(sum(runs[arm, unit, pad, r][p][column] for p in passes) for r in rounds) for pad in pads)

    print(f"{len(rounds)} rounds at each of {len(pads)} placements. 4 KiB pages on demand, in the prototype's own layout.\n")
    print("| Unit | Method | User, M cycles | Kernel, M cycles | Kernel, of both |")
    print("| --- | --- | ---: | ---: | ---: |")
    for unit in UNITS:
        for method in ("read", "tape"):
            user = get(f"fresh-{method}", unit, PASSES, 1)
            kernel = get(f"fresh-{method}", unit, PASSES, 3)
            print(f"| `{unit}` | {'reading again' if method == 'read' else 'template tape'} | {user / 1e6:.2f} | **{kernel / 1e6:.2f}** | {100 * kernel / (user + kernel):.0f}% |")
    print("\n| Unit | Pass | Tokens | User, cycles a token | Kernel |")
    print("| --- | --- | ---: | ---: | ---: |")
    for unit in UNITS:
        for p in PASSES[:3]:
            n = next(v[p][0] for k, v in runs.items() if k[1] == unit)
            print(f"| `{unit}` | {p} | {n:,} | {get('fresh-tape', unit, (p,), 1) / n:.1f} | {get('fresh-tape', unit, (p,), 3) / n:.1f} |")

main()
