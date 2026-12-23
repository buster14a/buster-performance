#!/usr/bin/env python3
"""buster#6135, X0.5: the memory census. usage: memory.py > memory.md   (from tables.tsv, revisits.tsv, pages.tsv, needed.tsv)"""
import collections
import csv
import os

here = os.path.dirname(os.path.abspath(__file__))
UNITS = ("containers", "regex", "ranges", "llvm", "json")


def read(name):
    return list(csv.DictReader(open(os.path.join(here, name)), delimiter="\t"))


GROUPS = (
    ("Text tape", ("tape",)), ("Names", ("names", "locals")), ("Declarations", ("declarations",)), ("Scopes and their search orders", ("scopes", "links", "chains")),
    ("Name lookup", ("lookup",)), ("Types", ("types",)), ("Type lookup", ("type_lookup",)), ("Typed and template tapes", ("typed_entries", "member_types")),
    ("Bodies, classes, specializations", ("bodies", "classes", "specializations")),
)
# templates/results.md and its raw counts: instances made, their members, their entries, tokens read again.
MADE = {"containers": (1527, 856, 6642, 10720, 106430 + 26814), "regex": (2860, 2392, 8279, 24839, 130298 + 67084), "ranges": (2426, 1154, 4565, 29713, 77785 + 69799),
        "llvm": (7077, 3651, 25559, 31727, 401164 + 88707), "json": (5042, 2135, 10903, 41088, 189821 + 98460)}


def main():
    tables = {(r["unit"], r["method"]): {k: int(v) for k, v in (x.split("=") for x in r["tables"].split())} for r in read("tables.tsv")}
    print("## Live bytes at the end of a unit, KiB (template tape)\n")
    print("| Table | " + " | ".join(f"`{u}`" for u in UNITS) + " |")
    print("| --- |" + " ---: |" * len(UNITS))
    totals = collections.Counter()
    for title, names in GROUPS:
        cells = []
        for u in UNITS:
            b = sum(tables[u, "tape"][n] for n in names)
            totals[u] += b
            cells.append(f"{b / 1024:,.0f}")
        print(f"| {title} | " + " | ".join(cells) + " |")
    print("| **All** | " + " | ".join(f"**{totals[u] / 1024:,.0f}**" for u in UNITS) + " |")
    print("| Name lookup: rows in a line of five | " + " | ".join(f"{64 * tables[u, 'tape']['lookup_rows'] / tables[u, 'tape']['lookup']:.1f}" for u in UNITS) + " |")

    pages = {(r["mode"], int(r["MB"])): r for r in read("pages.tsv")}
    print("\n## What fresh memory costs, K cycles a MiB\n")
    print("| Area | 4 KiB pages on demand: kernel | Writing it | At once: kernel | Writing it | 2 MiB pages: kernel | Writing it | Giving 4 KiB pages back | 2 MiB |")
    print("| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    for mb in (2, 4, 8, 16, 32):
        cell = lambda mode, column: f"{int(pages[mode, mb][column]) / mb / 1e3:.0f}"
        print(f"| {mb} MiB | {cell('small', 'kernel_cycles')} | {cell('small', 'user_cycles')} | {cell('populate', 'kernel_cycles')} | {cell('populate', 'user_cycles')} | "
              f"{cell('huge', 'kernel_cycles')} | {cell('huge', 'user_cycles')} | {cell('small', 'unmap_kernel_cycles')} | {cell('huge', 'unmap_kernel_cycles')} |")

    print("\n## How far back the reader's visits to the tapes go (template tape)\n")
    print("| Unit | Pass | Visits to 64-entry blocks | Within 48 KiB (L1D) | To 1 MiB (L2) | Beyond L2 | Median distance, KiB |")
    print("| --- | --- | ---: | ---: | ---: | ---: | ---: |")
    for r in read("revisits.tsv"):
        _, method, unit = r["trace"].split(".")
        if method == "tape" and unit in ("containers", "llvm"):
            n = int(r["visits"]) - int(r["first"])
            near, l2, far = int(r["to_48K"]), int(r["to_256K"]) + int(r["to_1M"]), int(r["to_4M"]) + int(r["over_4M"])
            print(f"| `{unit}` | {r['pass']} | {n:,} | {100 * near / n:.0f}% | {100 * l2 / n:.0f}% | {100 * far / n:.0f}% | {int(r['median_KiB']):,} |")

    needed = {(r["unit"], r["run"]): r for r in read("needed.tsv")}
    print("\n## Bytes moved for each instance that the object needs\n")
    print("| Unit | Classes and functions made | Needed by the object | Reading again, bytes for each needed one | Template tape |")
    print("| --- | ---: | ---: | ---: | ---: |")
    for u in UNITS:
        classes, functions, members, entries, tokens = MADE[u]
        made = [sum(int(needed[u, run][k]) for k in ("class_instances", "body_instances")) for run in ("checked", "unchecked")]
        share = made[1] / made[0]
        useful = (classes + functions) * share
        again = 5 * tokens + 9 * entries + 4 * members
        copied = 18 * entries + 8 * members
        print(f"| `{u}` | {classes + functions:,} | {100 * share:.0f}% | {again / useful:,.0f} | {copied / useful:,.0f} |")

main()
