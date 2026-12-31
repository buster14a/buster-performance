#!/usr/bin/env python3
"""check-classes.py: how often issues/classes.tsv is wrong, from the 100 issues of issues/checked.tsv, and the counts that the sample suggests.

The corrected count of a group is its count by title plus, for each issue of the sample, the difference between reading and title, scaled from 100
to all issues. Its interval is 1.96 standard errors of that mean difference, with the correction for a finite population."""
import collections
import math
import pathlib

from intervals import wilson

here = pathlib.Path(__file__).resolve().parent.parent / "issues"
GROUPS = {
    "compiler defects": ("wrong result", "optimizer wrong or crashing", "invalid accepted", "valid C17 refused", "limit, crash or superlinear"),
    "linker defects": ("linker defect",),
    "gaps": ("gap: extension, builtin, flag, C23",),
    "optimizer gaps": ("missed optimization", "optimizer falls back to -O0"),
    "planned work": ("planned work or study",),
    "tests, CI, tools, messages, other": ("tests, CI, tools", "message or line", "other"),
}


def rows(name):
    return [line.split("\t") for line in (here / name).read_text().splitlines()[1:]]


def group(name):
    return next(g for g, names in GROUPS.items() if name in names)


classes = rows("classes.tsv")
checked = rows("checked.tsv")
total, n = len(classes), len(checked)
by_title = collections.Counter(group(r[3]) for r in classes)
wrong = sum(r[1] != r[2] for r in checked)
moved = sum(group(r[1]) != group(r[2]) for r in checked)
print("%d issues, %d checked" % (total, n))
for name, k in (("the class is wrong", wrong), ("the group is wrong", moved), ("more than one part", sum(r[3] != "1" for r in checked))):
    low, high = wilson(k, n)
    print("%-20s %3d of %d, 95%% interval %.0f%% to %.0f%%" % (name, k, n, 100 * low, 100 * high))
work = [r for r in checked if group(r[2]) not in ("planned work", "tests, CI, tools, messages, other")]
k = sum(r[3] != "1" for r in work)
print("%-20s %3d of %d defects and gaps, %.0f%% to %.0f%%" % ("more than one part", k, len(work), *(100 * x for x in wilson(k, len(work)))))
print("\n%-36s %8s %10s %16s" % ("group", "by title", "corrected", "95% interval"))


def corrected(names):
    differences = [(group(r[2]) in names) - (group(r[1]) in names) for r in checked]
    mean = sum(differences) / n
    variance = sum((d - mean) ** 2 for d in differences) / (n - 1)
    error = 1.96 * total * math.sqrt(variance / n * (1 - n / total))
    count = sum(by_title[g] for g in names)
    return count, count + total * mean, error


for names in [(g,) for g in GROUPS] + [("compiler defects", "linker defects"), ("gaps", "optimizer gaps"), ("compiler defects", "linker defects", "gaps", "optimizer gaps")]:
    count, value, error = corrected(names)
    print("%-36s %8d %10.0f %7.0f to %5.0f   %.0f%%" % (" + ".join(names)[:36], count, value, value - error, value + error, 100 * value / total))
