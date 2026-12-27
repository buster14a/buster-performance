#!/usr/bin/env python3
"""Use the original X1/X0 Python budget functions, including their image and unchecked scalings."""
import contextlib
import csv
import io
from pathlib import Path
import runpy
import sys

x0 = Path("../cxx-rust-x0-6135-2026-12-23")
x1 = Path("../cxx-text-x1-6135-2026-12-23")
sys.argv = [str(x1 / "budget.py"), str(x0), str(x1 / "out")]
with contextlib.redirect_stdout(io.StringIO()) as original:
    source = runpy.run_path(sys.argv[0])
if original.getvalue() != (x1 / "budget.md").read_text():
    raise ValueError("the unchanged X1 budget no longer reproduces")

model = source["g"]
baseline = source["rows"]
with open("coverage.tsv") as f:
    coverage = {r["unit"]: r for r in csv.DictReader(f, delimiter="\t")}
with open("summary.tsv") as f:
    observations = list(csv.DictReader(f, delimiter="\t"))
attempts = {r["unit"]: r for r in observations if r["group"] == "attempt"}

key = "Overloads chosen, conversions"

def rows(unit, mode):
    result = baseline(unit, mode)
    c = coverage[unit]
    rate = attempts[unit]
    assert int(c["x0_choices"]) == model["CHOICES"][unit, "checked"]
    assert int(c["attempt"]) == int(rate["rows"])
    # Recover the unrounded choice count, including X0's unchecked share.
    scale = result[key][0] / 500
    fraction = int(c["attempt"]) / int(c["calls"])
    measured = [float(rate[k]) * fraction * scale for k in ("cycles", "cycles_min", "cycles_max")]
    result[key] = (*measured, True)
    return result

model["rows"] = rows
print("## Prototype work in the X1 budget\n")
print("Million cycles, excluding the cost of completing unsupported calls. "
      "The overload row includes the work done before declining a call. "
      "Its low and high values use the extremes of the eight placement medians.\n")
output = io.StringIO()
with contextlib.redirect_stdout(output):
    model["main"]()
print(output.getvalue().replace(key, "Overload attempts").replace("**Total**", "**Subtotal**"), end="")
default = [v for u in model["UNITS"] for v in rows(u, "checked").values()]
share = sum(v[0] for v in default if v[3]) / sum(v[0] for v in default)
print(f"\nMeasured rates account for {share:.1%} of these default subtotals.\n")
print("## Sensitivity to the missing work\n")
print("Additional cycles per unsupported call are denoted by F. "
      "The last column solves for the largest F consistent with 500 cycles per choice. "
      "All other entries after choices are in millions of cycles.\n")
print("| Unit | Mode | Choices | Prototype | Extra if F = 1,000 | Total if F = 1,000 | F at budget |")
print("| --- | --- | ---: | ---: | ---: | ---: | ---: |")
for u in model["UNITS"]:
    for mode in (*model["MODES"], "image"):
        r = model["image"](u) if mode == "image" else rows(u, mode)
        a = r[key][0]
        c = coverage[u]
        cost = float(attempts[u]["cycles"]) * int(c["attempt"]) / int(c["calls"])
        choices = a * 1e6 / cost
        missing = int(c["unsupported"]) / int(c["calls"])
        extra = choices * missing * 0.001
        total = sum(v[0] for v in r.values()) + extra
        threshold = (500 - cost) / missing
        print(f"| {u} | {mode} | {choices:,.1f} | {a:.3f} | {extra:.3f} | {total:.3f} | {threshold:,.0f} |")

print("\n## Averages across the five units\n")
print("Each unit's median gets a weight equal to its number of traversed calls in that group.\n")
print("| Group | Stage | Calls | Cycles | Instructions | Branch misses |")
print("| --- | --- | ---: | ---: | ---: | ---: |")
for group, stage in dict.fromkeys((r["group"], r["stage"]) for r in observations):
    entries = [r for r in observations if (r["group"], r["stage"]) == (group, stage)]
    n = sum(int(r["rows"]) for r in entries)
    rates = [sum(float(r[k]) * int(r["rows"]) for r in entries) / n for k in ("cycles", "insns", "branch_misses")]
    print(f"| {group} | {stage} | {n:,} | {rates[0]:.2f} | {rates[1]:.2f} | {rates[2]:.3f} |")

print("\n## Per input call, including the cost of attempts\n")
print("The first numeric column is measured work spread across all calls. "
      "The next two add a hypothetical cost to finish each unsupported call. "
      "The last column is the extra cost per unsupported call that would use up the budget. All units are cycles.\n")
print("| Unit | Prototype | F = 1,000 | F = 1,500 | F at budget |")
print("| --- | ---: | ---: | ---: | ---: |")
work = {u: float(r["cycles"]) * int(r["rows"]) for u, r in attempts.items()}
for name in [*coverage, "Combined"]:
    units = [name] if name in coverage else list(coverage)
    count = sum(int(coverage[u]["calls"]) for u in units)
    missing = sum(int(coverage[u]["unsupported"]) for u in units) / count
    cost = sum(work[u] for u in units) / count
    print(f"| {name} | {cost:.2f} | {cost + 1000 * missing:.2f} | {cost + 1500 * missing:.2f} | {(500 - cost) / missing:,.2f} |")
