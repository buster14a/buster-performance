#!/usr/bin/env python3
"""atonce.py LOG...: the rows of compiles run at once (the run scripts' pair2, group and many), a group a line: how
many at once and where, each one's wall time (the lowest and the highest of the group's medians), the same compile
alone on CPU 3 where a row has it, and the speed that makes (alone / at once). A one-thread row whose wall time is
below its task clock is not a reading (rows.py)."""
import re
import statistics
import sys

pattern = re.compile(r"^(?P<label>.+?)\s+wall\s+(?P<wall>[\d.]+) ms \(\S*\) task\s+(?P<task>[\d.]+) ms\s+user (?P<user>[\d,]+)\s+kernel (?P<kernel>[\d,]+)\s+instr (?P<instr>[\d,]+)\s+miss (?P<miss>[\d,]+)\s+faults (?P<faults>[\d,]+)")
rows = {}
order = []
for path in sys.argv[1:]:
    for line in open(path):
        match = pattern.match(line.rstrip("\n"))
        if match is None:
            continue
        label = match["label"].strip()
        wall = float(match["wall"])
        task = float(match["task"])
        if wall < task and "piped" not in label and ": " not in label:
            continue
        if label not in rows:
            rows[label] = []
            order.append(label)
        rows[label].append({"wall": wall, "task": task, "user": float(match["user"].replace(",", "")), "kernel": float(match["kernel"].replace(",", "")), "faults": float(match["faults"].replace(",", ""))})


def median(label, key):
    return statistics.median(reading[key] for reading in rows[label])


groups = {}
for label in order:
    if ": " not in label:
        continue
    group, member = label.split(": ", 1)
    groups.setdefault(group, []).append((member, label))
print("group | at once | readings | ms each: lowest to highest | alone, ms | speed (alone / at once) | user cycles M: at once (alone) | kernel cycles M: at once (alone) | GHz at once | page faults: at once (alone)")
for group, members in groups.items():
    unit = group.split(" ")[0]
    walls = [median(label, "wall") for _, label in members]
    alone = []
    for member, label in members:
        mode = member.split(" on ")[0]
        for name in (f"{unit} study {mode}",):
            if name in rows:
                alone.append((median(name, "wall"), median(name, "user"), median(name, "kernel"), median(name, "faults"), median(label, "wall")))
    user = statistics.mean(median(label, "user") for _, label in members) / 1e6
    kernel = statistics.mean(median(label, "kernel") for _, label in members) / 1e6
    task = statistics.mean(median(label, "task") for _, label in members)
    faults = statistics.mean(median(label, "faults") for _, label in members)
    if alone:
        alone_wall = statistics.mean(a[0] for a in alone)
        together = statistics.mean(a[4] for a in alone)
        alone_text = f"{min(a[0] for a in alone):.2f}" + ("" if len({a[0] for a in alone}) == 1 else f" to {max(a[0] for a in alone):.2f}")
        tail = f"{alone_text} | {alone_wall / together:.3f} | {user:.2f} ({statistics.mean(a[1] for a in alone) / 1e6:.2f}) | {kernel:.2f} ({statistics.mean(a[2] for a in alone) / 1e6:.2f}) | {(user + kernel) / task:.2f} | {faults:.0f} ({statistics.mean(a[3] for a in alone):.0f})"
    else:
        tail = f" | | {user:.2f} | {kernel:.2f} | {(user + kernel) / task:.2f} | {faults:.0f}"
    print(f"{group} | {len(members)} | {len(rows[members[0][1]])} | {min(walls):.2f} to {max(walls):.2f} | {tail}")
