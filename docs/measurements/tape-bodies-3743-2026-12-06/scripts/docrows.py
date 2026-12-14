#!/usr/bin/env python3
"""docrows.py TRACES: the design document's tables as markdown rows, from the traces' medians (tables.py makes the
JSON files first). M is millions of user-mode cycles; ms is wall time inside the process; one thread, CPU 3."""
import json
import os
import sys

UNITS = ["sqlite3", "metagen_main", "raddbg_server_main", "radbin_main", "lnk", "raddbg_main"]
NAMES = {"sqlite3": "`sqlite3.c`", "metagen_main": "metagen", "raddbg_server_main": "server", "radbin_main": "radbin", "lnk": "radlink", "raddbg_main": "GUI"}
traces = sys.argv[1]


def load(unit, mode):
    path = os.path.join(traces, f"{unit}.{mode}.cycles.json")
    return json.load(open(path)) if os.path.exists(path) else None


def M(value, digits=2):
    return f"{value / 1e6:.{digits}f}"


def share(part, whole):
    return f"{part / whole * 100:.1f}%"


def thousands(value):
    return f"{value:,}"


print("Q1")
print("| | tokens | bodies | their tokens | ms | M cycles | the front | file scope | bodies | layout and file | bodies' share of the generator |")
print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
for unit in UNITS:
    marks = load(unit, "marks")
    if marks is None:
        continue
    parts = marks["parts_counter"]
    total = marks["total_counter"]
    rest = parts["pairs"] + parts["finish"] + parts["tail"] + parts["write"] + parts["open"]
    generator = parts["file"] + parts["body"] + parts["pairs"] + parts["finish"] + parts["tail"] + parts["write"]
    print(f"| {NAMES[unit]} | {thousands(marks['counts']['tokens'])} | {thousands(len(marks['bodies']))} | {thousands(sum(b['tokens'] for b in marks['bodies']))} | {marks['ns'] / 1e6:.2f} | {M(total)} | "
          f"{M(parts['front'])} ({share(parts['front'], total)}) | {M(parts['file'])} ({share(parts['file'], total)}) | {M(parts['body'])} ({share(parts['body'], total)}) | "
          f"{M(rest)} ({share(rest, total)}) | {share(parts['body'], generator)} |")
print()
print("Q1 wall ms: unit | front | file scope | bodies | rest")
for unit in UNITS:
    marks = load(unit, "marks")
    if marks is None:
        continue
    wall = marks["parts_ns"]
    rest = wall["pairs"] + wall["finish"] + wall["tail"] + wall["write"] + wall["open"]
    print(f"{unit} | {wall['front'] / 1e6:.3f} | {wall['file'] / 1e6:.3f} | {wall['body'] / 1e6:.3f} | {rest / 1e6:.3f}")

print()
print("Q2")
print("| | body tokens | passed: M cycles | a token | a body | passed and recorded: M cycles | a token | a body | the walk alone, M cycles | of it the front | the walk less the front, ms |")
print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
for unit in UNITS:
    skip = load(unit, "skip")
    keyed = load(unit, "deferkeyed-0-x-1") or load(unit, "deferkeyed-0")
    if skip is None:
        continue
    tokens = sum(s["tokens"] for s in skip["skips"])
    bodies = len(skip["skips"])
    parts = skip["parts_counter"]
    wall = skip["parts_ns"]
    record = keyed["parts_counter"]["skip"] if keyed else 0
    print(f"| {NAMES[unit]} | {thousands(tokens)} | {M(parts['skip'])} | {parts['skip'] / tokens:.2f} | {parts['skip'] / bodies:.0f} | {M(record)} | {record / tokens:.2f} | {record / bodies:.0f} | "
          f"{M(skip['total_counter'])} | {M(parts['front'])} | {(wall['pairs'] + wall['file'] + wall['skip']) / 1e6:.2f} |")
    if keyed:
        print(f"    record wall ms {keyed['parts_ns']['skip'] / 1e6:.3f}; at the unit's cycles-per-ms {record / (keyed['total_counter'] / keyed['ns']) / 1e6:.3f}; skip wall ms {wall['skip'] / 1e6:.3f}; skip total ms {skip['ns'] / 1e6:.3f}")

print()
print("Q4 ways")
LABELS = [("marks", "in place (the unchanged compile)"), ("defer-1", "each body recorded, then compiled at once, nothing merged (`defer:1`)"),
          ("defer-0", "all at the unit's end, in source order, nothing merged (`defer:0`; the object differs)"),
          ("deferkeyed-1", "each body recorded, compiled at once and merged (`deferkeyed:1`)"),
          ("deferkeyed-0", "all at the unit's end, in source order, merged (`deferkeyed:0`)"),
          ("deferkeyed-64-x-1", "in batches of 64, each batch shuffled, merged (`deferkeyed:64:x:1`)"),
          ("deferkeyed-0-x-1", "all at the unit's end, shuffled, merged (`deferkeyed:0:x:1`)")]
for unit in UNITS:
    marks = load(unit, "marks")
    if marks is None:
        continue
    print(f"{NAMES[unit]}")
    print("| | bodies, M | recording, M | switching to the record, M | the merge, M | layout, M | file scope, M | total, M | ms |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    for mode, label in LABELS:
        data = load(unit, mode)
        if data is None:
            continue
        parts = data["parts_counter"]
        merge = parts.get("merge", 0) + parts.get("merge_strings", 0) + parts.get("merge_symbols", 0)
        print(f"| {label} | {M(parts['body'])} | {M(parts['skip'])} | {M(parts['flush'])} | {M(merge)} | {M(parts['finish'])} | {M(parts['file'])} | {M(data['total_counter'])} ({(data['total_counter'] / marks['total_counter'] - 1) * 100:+.1f}%) | {data['ns'] / 1e6:.2f} |")

print()
print("Q4 units")
print("| | tied bodies | their tokens | their cycles: in place, M | from the record, M | free bodies: in place, M | at the end in source order | shuffled | calls made fixups | strings journaled | merge, M | merge, ms |")
print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
for unit in UNITS:
    marks = load(unit, "marks")
    shuffled = load(unit, "deferkeyed-0-x-1")
    ordered = load(unit, "deferkeyed-0")
    if marks is None or shuffled is None:
        continue
    tied = {s["index"] for s in shuffled["skips"] if s["in_place"]}
    tied_tokens = sum(s["tokens"] for s in shuffled["skips"] if s["in_place"])
    all_tokens = sum(s["tokens"] for s in shuffled["skips"])
    here = {b["index"]: b["counter"] for b in marks["bodies"]}
    away = {b["index"]: b["counter"] for b in shuffled["bodies"]}
    tied_here = sum(cost for index, cost in here.items() if index in tied)
    tied_away = sum(cost for index, cost in away.items() if index in tied)
    free_here = sum(cost for index, cost in here.items() if index not in tied)
    free_away = sum(cost for index, cost in away.items() if index not in tied)
    if ordered is not None:
        in_order = {b["index"]: b["counter"] for b in ordered["bodies"]}
        free_order = sum(cost for index, cost in in_order.items() if index not in tied)
        order_text = f"{M(free_order)} ({(free_order / free_here - 1) * 100:+.1f}%)"
    else:
        order_text = ""
    parts = shuffled["parts_counter"]
    wall = shuffled["parts_ns"]
    merge = parts["merge"] + parts["merge_strings"] + parts["merge_symbols"]
    merge_ns = wall["merge"] + wall["merge_strings"] + wall["merge_symbols"]
    print(f"| {NAMES[unit]} | {len(tied)} of {thousands(len(shuffled['skips']))} | {share(tied_tokens, all_tokens)} | {M(tied_here)} ({share(tied_here, marks['parts_counter']['body'])}) | {M(tied_away)} ({(tied_away / tied_here - 1) * 100:+.1f}%) | "
          f"{M(free_here)} | {order_text} | {M(free_away)} ({(free_away / free_here - 1) * 100:+.1f}%) | {thousands(shuffled['merge']['call_fixups'])} | {thousands(shuffled['merge']['strings'])} | {M(merge)} | {merge_ns / 1e6:.2f} |")
    print(f"    merge parts M (ms): code {M(parts['merge'])} ({wall['merge'] / 1e6:.3f}), strings {M(parts['merge_strings'])} ({wall['merge_strings'] / 1e6:.3f}), symbols {M(parts['merge_symbols'])} ({wall['merge_symbols'] / 1e6:.3f});"
          f" layout {M(parts['finish'])} against {M(marks['parts_counter']['finish'])}; functions moved {shuffled['merge']['moved_functions']}, symbols moved {shuffled['merge']['moved_symbols']}")
