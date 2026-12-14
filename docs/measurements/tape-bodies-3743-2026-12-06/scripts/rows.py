#!/usr/bin/env python3
"""rows.py LOG...: the whole-process rows of the bodies study's logs (the run scripts' `row` lines: perf stat -r N of
one configuration), a label a line: every reading's mean wall time, then the medians over the readings of the wall
time, the task clock, the user's and the kernel's cycles, the user's instructions and the page faults.

A one-thread row whose mean wall time is below its mean task clock is not a reading (it is the first row of a round
each time, with a spread of 2 to 5% over its ten runs): it is listed with a mark and kept out of the medians."""
import re
import statistics
import sys

pattern = re.compile(r"^(?P<label>.+?)\s+wall\s+(?P<wall>[\d.]+) ms \(\+-(?P<pm>[\d.e-]*)\) task\s+(?P<task>[\d.]+) ms\s+user (?P<user>[\d,]+)\s+kernel (?P<kernel>[\d,]+)\s+"
                     r"instr (?P<instr>[\d,]+)\s+miss (?P<miss>[\d,]+)\s+faults (?P<faults>[\d,]+)\s+cs (?P<cs>[\d,]+)\s+status (?P<status>\S+) obj (?P<obj>\S+)")
rows = {}
order = []
for path in sys.argv[1:]:
    for line in open(path):
        match = pattern.match(line.rstrip("\n"))
        if match is None:
            continue
        label = match["label"].strip()
        if label not in rows:
            rows[label] = []
            order.append(label)
        number = lambda text: float(text.replace(",", ""))
        suspect = float(match["wall"]) < float(match["task"]) and "piped" not in label
        rows[label].append({"suspect": suspect, "wall": float(match["wall"]), "task": float(match["task"]), "user": number(match["user"]), "kernel": number(match["kernel"]), "instr": number(match["instr"]),
                            "miss": number(match["miss"]), "faults": number(match["faults"]), "obj": match["obj"], "status": match["status"]})

print("label | rounds | wall ms, each round | median wall ms | task ms | user cycles M | kernel cycles M | user instructions M | mispredictions K | page faults | objects")
for label in order:
    every = rows[label]
    readings = [reading for reading in every if not reading["suspect"]] or every
    median = lambda key: statistics.median(reading[key] for reading in readings)
    objects = sorted({reading["obj"] for reading in readings})
    print(f"{label} | {len(readings)} | {', '.join(f'{reading['wall']:.3f}' + ('?' if reading['suspect'] else '') for reading in every)} | {median('wall'):.3f} | {median('task'):.2f} | {median('user') / 1e6:.2f} | "
          f"{median('kernel') / 1e6:.2f} | {median('instr') / 1e6:.2f} | {median('miss') / 1e3:.0f} | {median('faults'):.0f} | {' '.join(objects)}")
