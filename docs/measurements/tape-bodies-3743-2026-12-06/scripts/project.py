#!/usr/bin/env python3
"""project.py TRACES LOG [--sigma S]: the schedules' expected wall times for the six units, from the traces' medians
(tables.py makes them) and the whole-process rows of LOG (rows.py's format): what the 9700X measured for one thread
and for the pipe, what the model says for the same three, and what it says for bodies on more than one thread.

A unit's traces and its whole-process rows come from different holds of the lock, and the machine was not equally
fast in each (RAD's traces read up to 5% slower than the rows). So every model figure is a ratio to the model's own
one-thread time, applied to the unit's measured one-thread time. The time outside a trace (exec, the reservation,
exit) is --process, 0.3 ms: sqlite3.c's whole process less its trace, where both are from quiet holds. Sigma, a
thread's speed beside a busy sibling, is fitted a unit at a time: the value at which the model's pipe on one core
is that unit's measured pipe."""
import argparse
import json
import os
import re
import statistics
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import schedule  # noqa: E402

UNITS = ["sqlite3", "metagen_main", "raddbg_server_main", "radbin_main", "lnk", "raddbg_main"]
NAMES = {"sqlite3": "`sqlite3.c`", "metagen_main": "metagen", "raddbg_server_main": "server", "radbin_main": "radbin", "lnk": "radlink", "raddbg_main": "GUI"}

parser = argparse.ArgumentParser()
parser.add_argument("traces")
parser.add_argument("logs", nargs="+")
parser.add_argument("--sigma", type=float, default=None)
parser.add_argument("--wake", type=float, default=2000.0)
parser.add_argument("--process", type=float, default=300000.0, help="ns of a whole process outside its trace")
parser.add_argument("--keyed", default="deferkeyed-0-x-1")
parser.add_argument("--other", default="deferkeyed-0", help="a second trace of late bodies: a design's row is then the range between the two")
parser.add_argument("--cross", default=None, help="a thread's speed by the number of cores at work, as 2:0.93,4:0.9; without it, read from the logs' rows of compiles at once")
parser.add_argument("--doc", action="store_true", help="print the document's comparisons too: the check, and each design against the measured pipe")
parser.add_argument("--ring", type=int, default=16, help="windows the front may be ahead by in the designs (the pipe as built has 4)")
arguments = parser.parse_args()

walls = {}
for path in arguments.logs:
    for line in open(path):
        match = re.match(r"^(?P<label>.+?)\s+wall\s+(?P<wall>[\d.]+) ms \(\S*\) task\s+(?P<task>[\d.]+) ms", line)
        # A one-thread row whose wall time is below its task clock is not a reading (rows.py marks them).
        if match and not (float(match["wall"]) < float(match["task"]) and "piped" not in match["label"]):
            walls.setdefault(match["label"].strip(), []).append(float(match["wall"]) * 1e6)


def measured(label):
    """The median of a row's readings; a unit's one-thread row is read under three names in the sqlite3 rounds."""
    readings = list(walls.get(label, []))
    if label.endswith(" base"):
        readings += walls.get(label + " (end)", []) + walls.get(label + " one thread (3)", [])
    return statistics.median(readings) if readings else None


units = {}
for name in UNITS:
    marks_path = os.path.join(arguments.traces, f"{name}.marks.cycles.json")
    keyed_path = os.path.join(arguments.traces, f"{name}.{arguments.keyed}.cycles.json")
    if not os.path.exists(marks_path):
        continue
    unit = schedule.load(marks_path, keyed_path if os.path.exists(keyed_path) else None)
    # The same unit with the bodies' costs of the other order (source order where the first is shuffled).
    other_path = os.path.join(arguments.traces, f"{name}.{arguments.other}.cycles.json")
    other = schedule.load(marks_path, other_path) if os.path.exists(other_path) else None
    marks = json.load(open(marks_path))
    base = measured(f"{name} base")
    unit["process"] = arguments.process
    unit["marks_ns"] = marks["ns"]
    unit["measured"] = {"one": base, "pipe1": measured(f"{name} base piped (3,11)"), "pipe2": measured(f"{name} base piped (3,4)")}
    # The same unit with nothing added: no record, no merge, every body at its cost in place, none tied.
    free = schedule.load(marks_path, None)
    free["process"] = unit["process"]
    unit["free"] = free
    if other is not None:
        other["process"] = unit["process"]
    unit["other"] = other
    units[name] = unit


def ratio(alone, together):
    """The median of the alone rows' wall time over the median of the together rows'."""
    first = [statistics.median(walls[label]) for label in alone if label in walls]
    second = [statistics.median(walls[label]) for label in together if label in walls]
    if not first or not second:
        return None
    return statistics.mean(first) / statistics.mean(second)


if arguments.cross is not None:
    cross = {int(part.split(":")[0]): float(part.split(":")[1]) for part in arguments.cross.split(",") if part}
else:
    # Whole compiles of sqlite3.c at once, a core each, against one alone (the study's binary with the study off).
    cross = {}
    alone = ["sqlite3 study off"]
    words = {2: "two", 3: "three", 4: "four", 8: "eight"}
    for count, word in words.items():
        together = [label for label in walls if label.startswith(f"sqlite3 {word} at once, {word} cores: off on ")]
        if count == 2:
            together += [label for label in walls if label.startswith("sqlite3 two at once (3,4): off on ")]
        value = ratio(alone, together)
        if value is not None:
            cross[count] = value
print("a thread's speed by the number of cores at work:", ", ".join(f"{count}: {value:.3f}" for count, value in sorted(cross.items())) or "not measured (1)")


def total(unit, t):
    return (t + unit["open"] + unit["process"]) / 1e6 * unit.get("scale", 1.0)


def model(unit, kind, sigma, **more):
    # The pipe as it is built has a ring of four windows; the designs let the front run further ahead.
    ring = more.pop("ring", 4 if kind in ("pipe", "one") else arguments.ring)
    if sigma == "own":
        sigma = unit["sigma"]
    t, _ = schedule.simulate(unit, kind, sigma, arguments.wake, ring=ring, cross=cross, **more)
    return total(unit, t)


# Each unit's scale: its measured one-thread time over the model's (the traces' sum and the time outside them).
for name, unit in units.items():
    one = model(unit, "one", 1.0)
    unit["scale"] = (unit["measured"]["one"] / 1e6 / one) if unit["measured"]["one"] else 1.0
    for other in (unit["free"], unit.get("other")):
        if other is not None:
            other["scale"] = unit["scale"]
print("scale, the measured one-thread time over the traces': " + ", ".join(f"{NAMES[name]} {unit['scale']:.3f}" + ("" if unit["measured"]["one"] else " (no reading)") for name, unit in units.items()))

# Sigma, a thread's speed beside a busy sibling, a unit at a time: the value at which the model's pipe on one core is
# that unit's measured pipe, by bisection; a unit without that row takes the median of the others'.
fits = {}
for name, unit in units.items():
    target = unit["measured"]["pipe1"]
    if arguments.sigma is not None or target is None:
        continue
    low, high = 0.5, 1.0
    for _ in range(30):
        middle = (low + high) / 2.0
        if model(unit, "pipe", middle) * 1e6 > target:
            low = middle
        else:
            high = middle
    fits[name] = (low + high) / 2.0
for name, unit in units.items():
    unit["sigma"] = arguments.sigma if arguments.sigma is not None else fits.get(name, statistics.median(fits.values()) if fits else 0.65)
    for other in (unit["free"], unit.get("other")):
        if other is not None:
            other["sigma"] = unit["sigma"]
print("sigma, a unit's own: " + ", ".join(f"{NAMES[name]} {unit['sigma']:.3f}{'' if name in fits or arguments.sigma is not None else ' (the median)'}" for name, unit in units.items()))
sigma = "own"


def design(kind, s, **more):
    """A design's time with the bodies' costs of both orders: one number, or the lower and the higher."""
    def value(u):
        first = model(u, kind, s, **dict(more))
        if u.get("other") is None:
            return first
        second = model(u["other"], kind, s, **dict(more))
        return (min(first, second), max(first, second))
    return value


rows = [
    ("one thread, measured", lambda u: u["measured"]["one"] / 1e6 if u["measured"]["one"] else None),
    ("one thread, the model (its inputs' sum)", lambda u: model(u, "one", 1.0)),
    ("the pipe on one core's two threads, measured", lambda u: u["measured"]["pipe1"] / 1e6 if u["measured"]["pipe1"] else None),
    ("the pipe on one core, the model", lambda u: model(u, "pipe", sigma)),
    ("the pipe on two cores, measured", lambda u: u["measured"]["pipe2"] / 1e6 if u["measured"]["pipe2"] else None),
    ("the pipe on two cores, the model", lambda u: model(u, "pipe", 1.0)),
    ("the pipe on two cores with a ring of 16 windows, the model", lambda u: model(u, "pipe", 1.0, ring=16)),
    ("bodies on both threads of one core if recording, merging and compiling apart cost nothing", lambda u: model(u["free"], "share2", sigma)),
    ("A on one core: bodies on both threads", design("share2", sigma)),
    ("B on one core: two walkers, the front inline in the first", design("inline2", sigma)),
    ("A on two cores, a thread each", design("share2", 1.0)),
    ("A on two cores' four threads", design("workers", sigma, workers=2, cores=[0, 1, 0, 1])),
    ("B on two cores' four threads (front and 3 walkers)", design("replicas", sigma, replicas=3, cores=[0, 0, 1, 1])),
    ("three cores if recording, merging and compiling apart cost nothing", lambda u: model(u["free"], "workers", 1.0, workers=1)),
    ("A on three cores (front, walk, 1 body thread)", design("workers", 1.0, workers=1)),
    ("B on three cores (front and 2 walkers)", design("replicas", 1.0, replicas=2)),
    ("A on four cores", design("workers", 1.0, workers=2)),
    ("B on four cores (front and 3 walkers)", design("replicas", 1.0, replicas=3)),
    ("A on eight cores, a thread each", design("workers", 1.0, workers=6)),
    ("B on eight cores, a thread each (front and 7 walkers)", design("replicas", 1.0, replicas=7)),
    ("A on eight cores' sixteen threads", design("workers", sigma, workers=14, cores=list(range(8)) * 2)),
    ("the front alone and what follows it (the floor on any number of cores)", lambda u: (sum(w["front"] for w in u["windows"]) + u["finish"] + u["write"] + u["open"] + u["process"]) / 1e6 * u["scale"]),
]
values = {label: {name: value(unit) for name, unit in units.items()} for label, value in rows}


def cell(v, digits=2):
    if isinstance(v, tuple):
        return f"{v[0]:.{digits}f}" if v[1] - v[0] < 0.005 else f"{v[0]:.{digits}f} to {v[1]:.{digits}f}"
    return "" if v is None else f"{v:.{digits}f}"


def table(labels, rename=None):
    print("| | " + " | ".join(NAMES[name] for name in units) + " |")
    print("| --- | " + " | ".join("---:" for _ in units) + " |")
    for label in labels:
        print(f"| {(rename or {}).get(label, label)} | " + " | ".join(cell(values[label][name]) for name in units) + " |")


def against(label, reference, digits=1):
    """A row's cells as differences from another row's, in percent: one number, or the lower and the higher."""
    cells = []
    for name in units:
        v, r = values[label][name], values[reference][name]
        if v is None or r is None:
            cells.append("")
            continue
        if isinstance(r, tuple):
            r = r[0]
        parts = v if isinstance(v, tuple) else (v,)
        texts = [f"{(p / r - 1.0) * 100.0:+.{digits}f}%" for p in parts]
        cells.append(texts[0] if len(texts) == 1 or texts[0] == texts[1] else f"{texts[0]} to {texts[1]}")
    return cells


table([label for label, _ in rows])
if arguments.doc:
    PIPE1 = "the pipe on one core's two threads, measured"
    PIPE2 = "the pipe on two cores, measured"
    ONE = "one thread, the model (its inputs' sum)"
    print()
    print("the check: the pipe on two cores")
    table([PIPE2, "the pipe on two cores, the model"])
    print("| the model over the measurement | " + " | ".join(against("the pipe on two cores, the model", PIPE2)) + " |")
    print()
    print("against the pipe on one core, measured")
    for label in ("bodies on both threads of one core if recording, merging and compiling apart cost nothing", "A on one core: bodies on both threads", "B on one core: two walkers, the front inline in the first"):
        print(f"| {label} | " + " | ".join(against(label, PIPE1)) + " |")
    print()
    print("against the pipe on two cores, measured")
    for label, _ in rows:
        if "two cores" in label and "measured" not in label or "three cores" in label or "four cores" in label or "eight cores" in label or "floor" in label:
            print(f"| {label} | " + " | ".join(against(label, PIPE2)) + " |")
    print()
    print("one thread over each (times faster than one thread)")
    for label, _ in rows:
        cells = []
        for name in units:
            v, r = values[label][name], values[ONE][name]
            if v is None:
                cells.append("")
            elif isinstance(v, tuple):
                cells.append(f"{r / v[1]:.2f} to {r / v[0]:.2f}" if v[1] - v[0] >= 0.005 else f"{r / v[0]:.2f}")
            else:
                cells.append(f"{r / v:.2f}")
        print(f"| {label} | " + " | ".join(cells) + " |")
print()
print("inputs, ms: unit | front | file scope | bodies in place | tied | away | record | merge | layout+write | open | outside the trace")
for name, unit in units.items():
    front = sum(w["front"] for w in unit["windows"])
    file_scope = sum(ns for kind, _, ns in unit["items"] if kind == "file")
    here = sum(b["here"] for b in unit["bodies"].values())
    away = sum(b["away"] for b in unit["bodies"].values())
    record = sum(b["record"] for b in unit["bodies"].values())
    tied = sum(b["here"] for b in unit["bodies"].values() if b["tied"])
    print(f"{name} | {front / 1e6:.3f} | {file_scope / 1e6:.3f} | {here / 1e6:.3f} | {tied / 1e6:.3f} | {away / 1e6:.3f} | {record / 1e6:.3f} | {unit['merge'] / 1e6:.3f} | "
          f"{(unit['finish'] + unit['write']) / 1e6:.3f} | {unit['open'] / 1e6:.3f} | {unit['process'] / 1e6:.3f}")
print()
print("the pipe on one core, the model: unit | ms from the front's start to the file | the front's thread at work | the generator's | both at once | one alone | thread-ms idle")
for name, unit in units.items():
    t, busy = schedule.simulate(unit, "pipe", unit["sigma"], arguments.wake, ring=4, cross=cross)
    both = busy["front"] + busy["walker"] - t
    print(f"{name} | {t / 1e6:.3f} | {busy['front'] / 1e6:.3f} | {busy['walker'] / 1e6:.3f} | {both / 1e6:.3f} | {(t - both) / 1e6:.3f} | {(2 * t - busy['front'] - busy['walker']) / 1e6:.3f}")
print()
print("form A on one core, the model: unit | ms | the front's thread at work | the walk's | thread-ms idle")
for name, unit in units.items():
    t, busy = schedule.simulate(unit, "share2", unit["sigma"], arguments.wake, ring=arguments.ring, cross=cross)
    print(f"{name} | {t / 1e6:.3f} | {busy['front'] / 1e6:.3f} | {busy['walker'] / 1e6:.3f} | {(2 * t - busy['front'] - busy['walker']) / 1e6:.3f}")
