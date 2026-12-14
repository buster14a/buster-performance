#!/usr/bin/env python3
"""tables.py DIR [UNIT...]: the study's tables from a directory of traces named UNIT.MODE.EVENT.N.bin (run2.sh's and
run4.sh's): each unit's and mode's traces joined into DIR/UNIT.MODE.json (events.py median), then the rows the
design document quotes."""
import glob
import json
import os
import subprocess
import sys

here = os.path.dirname(os.path.abspath(__file__))
directory = sys.argv[1]
units = sys.argv[2:] or ["sqlite3", "metagen_main", "raddbg_server_main", "radbin_main", "lnk", "raddbg_main"]
MODES = ["marks", "skip", "defer-1", "defer-0", "deferkeyed-1", "deferkeyed-0", "deferkeyed-64-x-1", "deferkeyed-0-x-1"]


def joined(unit, mode, event="cycles"):
    paths = sorted(glob.glob(os.path.join(directory, f"{unit}.{mode}.{event}.[0-9]*.bin")))
    if not paths:
        return None
    out = os.path.join(directory, f"{unit}.{mode}.{event}.json")
    if not os.path.exists(out) or any(os.path.getmtime(path) > os.path.getmtime(out) for path in paths):
        # The 9700X's TSC: 3794.63 MHz (half its BogoMIPS).
        subprocess.run([sys.executable, os.path.join(here, "events.py"), "median", out] + paths, check=True, stdout=subprocess.DEVNULL, env=dict(os.environ, STUDY_TSC_MHZ=os.environ.get("STUDY_TSC_MHZ", "3794.63")))
    return json.load(open(out))


def M(value):
    return f"{value / 1e6:.2f}"


def ms(value):
    return f"{value / 1e6:.3f}"


print("## Q1: where an unchanged compile's work is (BUSTER_STUDY=marks; one thread, CPU 3; medians)")
print("unit | tokens | bodies | body tokens | in-process ms | user cycles M | front | file scope | bodies | pairs+layout+write | bodies' share of the generator | (wall ms: front, file scope, bodies, rest)")
for unit in units:
    marks = joined(unit, "marks")
    if marks is None:
        continue
    parts = marks["parts_counter"]
    wall = marks["parts_ns"]
    total = marks["total_counter"]
    generator = parts["file"] + parts["body"] + parts["pairs"] + parts["finish"] + parts["tail"] + parts["write"]
    rest = parts["pairs"] + parts["finish"] + parts["tail"] + parts["write"] + parts["open"]
    rest_ns = wall["pairs"] + wall["finish"] + wall["tail"] + wall["write"] + wall["open"]
    print(f"{unit} | {marks['counts']['tokens']} | {len(marks['bodies'])} | {sum(b['tokens'] for b in marks['bodies'])} | {ms(marks['ns'])} | {M(total)} | "
          f"{M(parts['front'])} ({parts['front'] / total * 100:.1f}%) | {M(parts['file'])} ({parts['file'] / total * 100:.1f}%) | {M(parts['body'])} ({parts['body'] / total * 100:.1f}%) | "
          f"{M(rest)} ({rest / total * 100:.1f}%) | {parts['body'] / generator * 100:.1f}% | {ms(wall['front'])}, {ms(wall['file'])}, {ms(wall['body'])}, {ms(rest_ns)}")

print()
print("## Q2: passing a body (skip: the scan alone; record: the scan and the tokens copied)")
print("unit | body tokens | skip cycles M | cycles a token | a body | record cycles M | cycles a token | a body | the walker alone, user cycles M (front, pairs, file scope, skip) | walker without the front, ms")
for unit in units:
    skip = joined(unit, "skip")
    keyed = joined(unit, "deferkeyed-0-x-1")
    if skip is None:
        continue
    tokens = sum(s["tokens"] for s in skip["skips"])
    bodies = len(skip["skips"])
    parts = skip["parts_counter"]
    wall = skip["parts_ns"]
    record = keyed["parts_counter"]["skip"] if keyed else 0
    print(f"{unit} | {tokens} | {M(parts['skip'])} | {parts['skip'] / tokens:.2f} | {parts['skip'] / bodies:.0f} | {M(record)} | {record / tokens:.2f} | {record / bodies:.0f} | "
          f"{M(skip['total_counter'])} ({M(parts['front'])}, {M(parts['pairs'])}, {M(parts['file'])}, {M(parts['skip'])}) | {ms(wall['pairs'] + wall['file'] + wall['skip'])}")

print()
print("## Q3/Q4: bodies compiled late through the merge (deferkeyed:0:x:1: every body recorded; those tied to their place compiled as the walker passes; the rest shuffled; then the merge)")
print("unit | tied bodies | their tokens | their cycles (in place, marks) | calls made fixups | strings | functions moved | symbols moved | "
      "free bodies' cycles in place M | away M | ratio | merge cycles M (ms): code, strings, symbols | layout cycles M (unchanged) | in-process ms (unchanged)")
for unit in units:
    marks = joined(unit, "marks")
    keyed = joined(unit, "deferkeyed-0-x-1")
    if marks is None or keyed is None:
        continue
    tied = {s["index"] for s in keyed["skips"] if s["in_place"]}
    tied_tokens = sum(s["tokens"] for s in keyed["skips"] if s["in_place"])
    all_tokens = sum(s["tokens"] for s in keyed["skips"])
    here_cost = {b["index"]: b["counter"] for b in marks["bodies"]}
    away_cost = {b["index"]: b["counter"] for b in keyed["bodies"]}
    tied_cycles = sum(cost for index, cost in here_cost.items() if index in tied)
    free_here = sum(cost for index, cost in here_cost.items() if index not in tied)
    free_away = sum(cost for index, cost in away_cost.items() if index not in tied)
    tied_away = sum(cost for index, cost in away_cost.items() if index in tied)
    merge = keyed["merge"]
    parts = keyed["parts_counter"]
    wall = keyed["parts_ns"]
    print(f"{unit} | {len(tied)} of {len(keyed['skips'])} | {tied_tokens} ({tied_tokens / all_tokens * 100:.1f}%) | {M(tied_cycles)} ({tied_cycles / marks['parts_counter']['body'] * 100:.1f}%; from the record {M(tied_away)}) | "
          f"{merge['call_fixups']} | {merge['strings']} | {merge['moved_functions']} | {merge['moved_symbols']} | {M(free_here)} | {M(free_away)} | {free_away / free_here:.3f} | "
          f"{M(parts['merge'])} ({ms(wall['merge'])}), {M(parts['merge_strings'])} ({ms(wall['merge_strings'])}), {M(parts['merge_symbols'])} ({ms(wall['merge_symbols'])}) | "
          f"{M(parts['finish'])} ({M(marks['parts_counter']['finish'])}) | {ms(keyed['ns'])} ({ms(marks['ns'])})")

print()
print("## Q4: the same bodies by each way of compiling them late (user cycles M in bodies; in-process ms)")
print("unit | " + " | ".join(MODES))
for unit in units:
    row = []
    for mode in MODES:
        data = joined(unit, mode)
        row.append("-" if data is None else f"{M(data['parts_counter']['body'])}, record {M(data['parts_counter']['skip'])}, total {M(data['total_counter'])}, {ms(data['ns'])} ms")
    print(f"{unit} | " + " | ".join(row))

print()
print("## Q5: a thread's parts beside a busy sibling (marks' traces on CPU 3 while the same compile loops on CPU 11, the core's other thread)")
print("unit | part | alone ms | beside ms | speed beside (alone / beside)")
for unit in units:
    alone = joined(unit, "marks")
    beside = joined(unit, "marks-beside11")
    if alone is None or beside is None:
        continue
    for part in ("front", "file", "body", "finish", "write"):
        a = alone["parts_ns"][part]
        b = beside["parts_ns"][part]
        print(f"{unit} | {part} | {ms(a)} | {ms(b)} | {a / b:.3f}")
    print(f"{unit} | whole | {ms(alone['ns'])} | {ms(beside['ns'])} | {alone['ns'] / beside['ns']:.3f}")
