#!/usr/bin/env python3
"""buster#6135, X0.5: the design's budget again, with X0's rates. usage: budget.py > budget.md

Every number below comes from a file of this record, named beside it, or is marked as an estimate. M cycles of one 9700X core
at 5.46 GHz, cold process."""
import csv
import os

here = os.path.dirname(os.path.abspath(__file__))


def table(name):
    return list(csv.DictReader(open(os.path.join(here, name)), delimiter="\t"))


UNITS = ("containers", "llvm")
MODES = ("checked", "unchecked")
needed = {(r["unit"], r["run"]): {k: int(v) for k, v in r.items() if k not in ("unit", "run")} for r in table("needed.tsv")}
turns = {(r["unit"], r["run"]): {k: int(v) for k, v in r.items() if k not in ("unit", "run")} for r in table("turns.tsv")}

# text/results.md: whole processes, user and kernel cycles.
TEXT = {"containers": 12.9, "llvm": 21.7}
FILES = {"containers": 4.7, "llvm": 6.5}


def cells(path, title):
    """The rows of the first table behind a title in a Markdown file, without marks and commas."""
    text = open(os.path.join(here, path)).read()
    text = text[text.index(title):]
    rows = []
    for line in text.split("\n"):
        if line.startswith("|"):
            rows.append([c.strip().strip("*`").replace(",", "") for c in line.strip("|").split("|")])
        elif rows:
            break
    return rows[2:]


# templates/results.md: tokens and cycles a token of reading; the template tape's cycles for definitions and instances.
rates = {(r[0], r[1]): (int(r[2]), float(r[3])) for r in cells("../templates/results.md", "## Rates of reading")}
tape = {r[0]: [float(x) * 1e6 for x in r[3:6]] for r in cells("../templates/results.md", "## The three methods") if r[1] == "cold" and r[2] == "template tape"}
tape_image = {r[0]: [float(x) for x in r[3:6]] for r in cells("../templates/results.md", "## The three methods") if r[1] == "after an image" and r[2] == "template tape"}
made = {r[0]: (int(r[2]), int(r[4])) for r in cells("../templates/results.md", "## The ceiling") if r[1] == "cold"}
image_made = {r[0]: int(r[2]) for r in cells("../templates/results.md", "## The ceiling") if r[1] == "after an image"}
DECLARATIONS = {u: rates[u, "declarations"] for u in UNITS}
DEFINITIONS = {u: (rates[u, "definitions"][0], tape[u][0] / rates[u, "definitions"][0]) for u in UNITS}
PLAIN = {u: rates[u, "plain"] for u in UNITS}
CLASS = {u: (made[u][0], tape[u][1] / made[u][0]) for u in UNITS}
FUNCTION = {u: (made[u][1], tape[u][2] / made[u][1]) for u in UNITS}
MEMBERS = {"containers": 6642, "llvm": 25559}  # members' types that the copies make (the raw logs' members=)
MEMBER = {u: tape[u][1] / MEMBERS[u] for u in UNITS}  # one, substituted
# pauses.md: cycles a pause. Evaluation has no prototype: it is counted as the reader is.
paused = {(r[0], r[1]): float(r[3]) for r in cells("pauses.md", "## What a pause costs")}
PAUSE = {u: {"reader": paused["Reading a body by reading a class", u], "copying": paused["Reading a body by copying a class", u], "copy": paused["Copying a class by copying another", u]} for u in UNITS}
# memory.md: the tables behind the text pass (without its tape and names) hold 6.0 and 9.7 MiB; packed into 2 MiB pages, a MiB
# costs the kernel about 100 and 114 K cycles. High: the prototype's own sparse layout in 4 KiB pages (fresh.md).
fresh = {(r[0], r[1]): float(r[3]) for r in cells("fresh.md", "4 KiB pages on demand")}
MEMORY = {"containers": (0.6, fresh["containers", "template tape"]), "llvm": (1.1, fresh["llvm", "template tape"])}
# choices.tsv (templates/read_trace.h's count): calls, operators and conversions whose function has to be chosen. Calls that
# wait are chosen in the instance, settled ones at the definition.
choices = {(r["unit"], r["pass"]): r for r in table("choices.tsv")}
CHOICES = {(u, "checked"): sum(int(choices[u, p]["choices_settled"]) for p in ("declarations", "definitions", "plain")) + sum(int(choices[u, p]["calls_waiting"]) for p in ("class-instances", "function-instances"))
           for u in UNITS}
# docs/cxx-rust-frontends.md: the plan's rows, for what X0 didn't measure.
PLAN = {
    ("containers", "checked"): {"Text to tape": 13.4, "Files and start-up": 2.5, "Index": 1.2, "Declarations": 9.1, "Template definitions": 4.5, "Bodies": 4.6, "Emission": 0.7, "Classes made": 3.9, "Constraints": 5.1, "Object": 1.2},
    ("containers", "unchecked"): {"Text to tape": 13.4, "Files and start-up": 2.5, "Index": 0.6, "Declarations": 1.8, "Template definitions": 0, "Bodies": 1.4, "Emission": 0.7, "Classes made": 1.5, "Constraints": 1.0, "Object": 1.2},
    ("llvm", "checked"): {"Text to tape": 21.6, "Files and start-up": 3.1, "Index": 2.3, "Declarations": 14.8, "Template definitions": 5.2, "Bodies": 21.4, "Emission": 0.1, "Classes made": 17.8, "Constraints": 0.7, "Object": 0.4},
    ("llvm", "unchecked"): {"Text to tape": 21.6, "Files and start-up": 3.1, "Index": 0.7, "Declarations": 4.0, "Template definitions": 0, "Bodies": 0.3, "Emission": 0.1, "Classes made": 2.0, "Constraints": 0.0, "Object": 0.4},
}


def pauses(unit, mode):
    t, c = turns[unit, mode], PAUSE[unit]
    return (t["reader_to_reader"] * c["reader"] + t["reader_to_copying"] * c["copying"] + t["reader_to_evaluation"] * c["reader"]
            + t["copying_to_reader"] * c["reader"] + t["copying_to_copying"] * c["copy"] + t["copying_to_evaluation"] * c["reader"]
            + t["evaluation_to_reader"] * c["reader"] + t["evaluation_to_copying"] * c["copying"] + t["evaluation_to_evaluation"] * c["reader"]) / 1e6


def rows(unit, mode):
    """name -> (M cycles, low, high, measured)"""
    n = needed[unit, mode]
    all_n = needed[unit, "checked"]
    plan = PLAN[unit, mode]
    checked = mode == "checked"
    r = {}
    r["Text to tape"] = (TEXT[unit], 0.75 * TEXT[unit], 1.1 * TEXT[unit], True)
    r["Files and start-up"] = (FILES[unit], 0.9 * FILES[unit], 1.1 * FILES[unit], True)
    # The default check reads every declaration in its place, so that a pass that only finds them has nothing to do.
    index = 0.0 if checked else plan["Index"]
    r["Index"] = (index, 0.6 * index, 2 * index, False)
    x = DECLARATIONS[unit][1] * (DECLARATIONS[unit][0] if checked else n["declaration_tokens"]) / 1e6
    r["Declarations"] = (x, x, 1.5 * x, True)
    x = DEFINITIONS[unit][1] * (DEFINITIONS[unit][0] if checked else n["template_body_tokens"]) / 1e6
    r["Template definitions"] = (x, x, 1.5 * x, True)
    x = PLAIN[unit][1] * (PLAIN[unit][0] if checked else n["plain_body_tokens"]) / 1e6
    r["Plain bodies"] = (x, x, 1.5 * x, True)
    x = (CLASS[unit][1] * n["class_instances"] + FUNCTION[unit][1] * n["body_instances"]) / 1e6
    r["Instances copied from the template tape"] = (x, x, 1.5 * x, True)
    x = pauses(unit, mode)
    r["Pauses"] = (x, 0.55 * x, 1.5 * x, True)
    low, high = MEMORY[unit]
    share = 1.0 if checked else 0.6
    r["Fresh memory for the tables"] = (low * share, 0.8 * low * share, high * share, False)  # from pages.tsv, not from a packed reader
    x = MEMBER[unit] * n["substitutions"] / 1e6
    r["Arguments substituted into declarations"] = (x, x, 2 * x, True)
    choices = CHOICES[unit, "checked"] * (1.0 if checked else (n["instance_body_tokens"] + n["template_body_tokens"] + n["plain_body_tokens"]) / (all_n["instance_body_tokens"] + all_n["template_body_tokens"] + all_n["plain_body_tokens"]))
    r["Overloads chosen, conversions"] = (500e-6 * choices, 300e-6 * choices, 1000e-6 * choices, False)
    x = 1e-6 * n["class_instances"]
    r["Classes made: finding the specialization, setting up"] = (1000 * x, 500 * x, 2000 * x, False)
    x = plan["Constraints"]
    r["Constraint checks"] = (x, 0.5 * x, 3 * x, False)
    x = 1e-6 * n["constants"]
    r["Constants evaluated"] = (500 * x, 200 * x, 1500 * x, False)
    r["Emission"] = (plan["Emission"], 0.6 * plan["Emission"], 2 * plan["Emission"], False)
    r["Object"] = (plan["Object"], 0.5 * plan["Object"], 2 * plan["Object"], False)
    return r


# text/results.md: files; templates/results.md: classes instantiated for the unit's own code, with an image.
IMAGE = {"containers": (275, image_made["containers"]), "llvm": (375, image_made["llvm"])}


def image(unit):
    files, classes = IMAGE[unit]
    r = {"Start-up": (0.62, 0.55, 0.7, True)}  # an empty unit: 0.17 user, 0.45 kernel
    r["Checking each header with statx"] = (2100e-6 * files, 1500e-6 * files, 2700e-6 * files, True)
    r["Mapping the image"] = (0.2, 0.1, 0.6, False)
    share = classes / needed[unit, "unchecked"]["class_instances"]
    own = rows(unit, "unchecked")
    x = sum(tape_image[unit])
    r["Instances copied from the template tape"] = (x, x, 1.5 * x, True)  # measured so: with nothing of the image in the caches
    for name in ("Pauses", "Arguments substituted into declarations", "Overloads chosen, conversions", "Classes made: finding the specialization, setting up",
                 "Constraint checks", "Constants evaluated"):
        c = own[name]
        r[name] = (c[0] * share, c[1] * share, c[2] * share, c[3])
    r["Emission"], r["Object"] = own["Emission"], own["Object"]
    return r


def main():
    every = {(u, m): rows(u, m) for u in UNITS for m in MODES}
    names = list(every["containers", "checked"])
    print("| Row | Basis | Containers, default | `--unchecked` | LLVM headers, default | `--unchecked` |")
    print("| --- | --- | ---: | ---: | ---: | ---: |")
    for name in names:
        cells = [every[u, m][name] for u in UNITS for m in MODES]
        print(f"| {name} | {'measured' if cells[0][3] else 'estimate'} | " + " | ".join(f"{c[0]:.1f}" if c[0] >= 0.05 else ("0" if c[0] == 0 else f"{c[0]:.2f}") for c in cells) + " |")
    for title, pick in (("**Measured rows**", lambda c: c[3]), ("**Estimated rows**", lambda c: not c[3]), ("**Total**", lambda c: True)):
        cells = []
        for u in UNITS:
            for m in MODES:
                chosen = [c for c in every[u, m].values() if pick(c)]
                mid, low, high = (sum(c[i] for c in chosen) for i in range(3))
                cells.append(f"**{mid:.1f}** ({low:.0f} to {high:.0f})")
        print(f"| {title} | | " + " | ".join(cells) + " |")
    cells, plans, shares = [], [], []
    for u in UNITS:
        for m in MODES:
            mid, low, high = (sum(c[i] for c in every[u, m].values()) for i in range(3))
            cells.append(f"**{mid / 5.46:.1f} ms** ({low / 5.46:.1f} to {high / 5.46:.1f})")
            plans.append(f"{sum(PLAN[u, m].values()):.1f} = {sum(PLAN[u, m].values()) / 5.46:.1f} ms")
            shares.append(f"{100 * pauses(u, m) / mid:.1f}%")
    print("| **Time** | | " + " | ".join(cells) + " |")
    print("| The plan's total | | " + " | ".join(plans) + " |")
    print("| Pauses, of the total | | " + " | ".join(shares) + " |")

    print("\nWith a header image, only the unit's own work is left:\n")
    print("| Row | Basis | Containers | LLVM headers |")
    print("| --- | --- | ---: | ---: |")
    images = {u: image(u) for u in UNITS}
    for name in images["containers"]:
        cells = [images[u][name] for u in UNITS]
        print(f"| {name} | {'measured' if cells[0][3] else 'estimate'} | " + " | ".join(f"{c[0]:.2f}" for c in cells) + " |")
    cells = []
    for u in UNITS:
        mid, low, high = (sum(c[i] for c in images[u].values()) for i in range(3))
        cells.append(f"**{mid:.1f} = {mid / 5.46:.1f} ms** ({low / 5.46:.1f} to {high / 5.46:.1f})")
    print("| **Total** | | " + " | ".join(cells) + " |")
    print("| The plan's total | | 7.2 = 1.3 ms (0.8 to 2.9) | 3.0 = 0.5 ms (0.4 to 1.0) |")


main()
