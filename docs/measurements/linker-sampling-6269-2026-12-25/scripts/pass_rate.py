#!/usr/bin/env python3
"""How often a row of `wf_bench --linker` passes that is slower by so much: python3 pass_rate.py DIRECTORY... [--ask ASK_OUTPUT] [--draws N]

DIRECTORY has the raw samples of two equal builds (raw/*.raw). A comparison is drawn from them hold by hold: rounds of the row, with
repeats, whose four runs (main, head, main, head) trade places at random, since for equal builds any of them could have been any
other. So the drawn builds are equal in truth. A head that is slower by X only has its interval moved by log(1 + X).

A hold can favour a build as a whole, which rounds that are drawn from all holds don't show. So the first part estimates by the kind of
row how much further its holds are apart than their rounds explain, as a standard deviation of the head's ratio, and the most that these
samples leave possible at 95%. The rates are given without such an effect and with that most.

Each comparison is judged as the tool does it: after two holds a row is within if the upper end of its interval is at most 1.01, over if
the lower end isn't, else it gets another hold, up to eight. It stays open while one of the builds isn't level with itself.

With --ask, the output of ask.c for the same directories, the estimate here is compared with the tool's own.
"""
import collections
import glob
import math
import os
import re
import sys

import numpy as np

LIMIT, LEVEL, HOLDS, TRIES = math.log(1.01), (math.log(0.995), math.log(1.005)), 2, 8
SLOWER = [0, 0.005, 0.0075, 0.01, 0.0125, 0.015, 0.02, 0.03]
PATCHED = ("text", "fde", "letter")


def interval(values):
    """The tool's: the mean without the lowest and the highest fifth, and half its 95% interval from the winsorized variance."""
    count = values.shape[-1]
    cut = count // 5
    left = count - 2 * cut
    ordered = np.sort(values, axis=-1)
    clipped = np.clip(ordered, ordered[..., cut, None], ordered[..., count - 1 - cut, None])
    freedom = left - 1
    reach = (1.96 + 2.4 / freedom + 3 / freedom**2) * clipped.std(-1, ddof=1) * count**0.5 / left
    return ordered[..., cut:count - cut].mean(-1), reach


def load(directories):
    rows = collections.OrderedDict()
    for path in sorted((path for directory in directories for path in glob.glob(os.path.join(directory, "raw", "*.raw")))):
        name, hold = re.match(r"(.+)-(\d+)\.raw", os.path.basename(path)).groups()
        rounds = collections.defaultdict(dict)
        for line in open(path):
            words = dict(word.split("=", 1) for word in line.split()[1:] if "=" in word)
            if line.startswith("sample "):
                rounds[int(words["round"])][int(words["run"])] = math.log(int(words["wall_ns"]))
            elif line.startswith("daemon "):
                rounds[int(words["round"])][int(words["run"])] = float(interval(np.log(np.array([[int(t) for t in words["wall_ns"].split(",")]], float)))[0][0])
        table = np.array([[r[i] for i in range(len(r))] for _, r in sorted(rounds.items())])
        rows.setdefault(name, []).append(table.reshape(len(table), 4, -1).mean(2))
    return rows


def kind(name):
    edit = name.split("-")[0]
    return "links, default lanes" if name.endswith("-default") else "links, one lane" if name.endswith("-one") else "relinks, patched" if edit in PATCHED else "relinks, in full"


def head(arms):
    return (arms[..., 1] + arms[..., 3] - arms[..., 0] - arms[..., 2]) / 2


def effects(rows):
    """By kind: what the rounds explain of a hold's estimate, the holds' own effect, the most that is possible, and the spread."""
    result = {}
    for of in dict.fromkeys(map(kind, rows)):
        total, freedom, errors = 0.0, 0, []
        for name, holds in rows.items():
            if kind(name) == of and len(holds) > 1:
                each = [interval(head(hold)) for hold in holds]
                error = [(reach / 1.98) ** 2 for _, reach in each]
                middle = np.average([m for m, _ in each], weights=[1 / e for e in error])
                total += sum((m - middle) ** 2 / e for (m, _), e in zip(each, error))
                freedom += len(holds) - 1
                errors += error
        if freedom:
            low = np.quantile(np.random.default_rng(3).chisquare(freedom, 400000), 0.05)
            error = np.mean(errors)
            result[of] = (error**0.5, (error * max(total / freedom - 1, 0)) ** 0.5, (error * max(total / low - 1, 0)) ** 0.5, total / freedom, freedom)
    return result


def rates(random, holds, draws, effect):
    """The share of DRAWS comparisons that pass, by how much slower the head is, and the holds that an equal one takes."""
    size = round(np.mean([len(hold) for hold in holds]))
    arms = np.concatenate(holds)
    passed, taken, left = np.zeros(len(SLOWER)), 0.0, draws
    while left:
        some = min(left, max(1, 3_000_000 // (size * TRIES)))
        drawn = arms[random.integers(0, len(arms), (some, size * TRIES))]
        drawn = np.take_along_axis(drawn, random.random(drawn.shape).argsort(-1), -1)
        values = head(drawn) + np.repeat(random.normal(0, effect, (some, TRIES)), size, axis=1)
        again = drawn[..., 2] - drawn[..., 0], drawn[..., 3] - drawn[..., 1]
        undecided = np.ones((some, len(SLOWER)), bool)
        for hold in range(HOLDS, TRIES + 1):
            n = hold * size
            middle, reach = interval(values[:, :n])
            level = np.ones(some, bool)
            for control in again:
                m, r = interval(control[:, :n])
                level &= (m - r <= LEVEL[1]) & (m + r >= LEVEL[0])
            moved = middle[:, None] + np.log1p(SLOWER)
            within = undecided & level[:, None] & (moved + reach[:, None] <= LIMIT)
            over = undecided & level[:, None] & (moved - reach[:, None] > LIMIT)
            passed += within.sum(0)
            taken += hold * within[:, 0].sum()
            undecided &= ~(within | over)
        left -= some
    return passed / draws, taken / max(passed[0], 1)


def main():
    words = sys.argv[1:]
    draws = int(words.pop(words.index("--draws") + 1)) if "--draws" in words else 2000
    ask = words.pop(words.index("--ask") + 1) if "--ask" in words else None
    rows = load([word for word in words if not word.startswith("--")])
    if ask:
        worst = 0.0
        for line in open(ask):
            name, fields = line.split()[1], dict(word.split("=") for word in line.split()[2:])
            arms = np.concatenate(rows[name])
            for key, values in (("head", head(arms)), ("main_again", arms[:, 2] - arms[:, 0]), ("head_again", arms[:, 3] - arms[:, 1])):
                middle, reach = interval(values)
                worst = max(worst, *(abs(a - math.exp(b)) for a, b in zip(map(float, fields[key].split(",")), (middle - reach, middle, middle + reach))))
        print("The estimate here and the tool's own differ by %.1e at most.\n" % worst)
    print("| Rows | Rounds explain, in one hold | A hold's own effect | At most, 95% | Spread of the holds over what the rounds explain |\n| --- | ---: | ---: | ---: | ---: |")
    found = effects(rows)
    for of, (error, effect, most, ratio, freedom) in found.items():
        print("| %s | %.2f%% | %.2f%% | %.2f%% | %.2f (%d degrees of freedom) |" % (of, 100 * error, 100 * effect, 100 * most, ratio, freedom))
    random = np.random.default_rng(6269)
    for what, index in (("If a hold favours nobody", None), ("With the largest effect of a hold that is possible", 2)):
        print("\n**%s**, %d comparisons a row\n\n| Row | Holds | Interval | %s | Holds of an equal one |\n| --- | ---: | ---: | %s ---: |" % (what, draws, " | ".join("%g%%" % (100 * s) for s in SLOWER), "---: | " * len(SLOWER)))
        product = collections.defaultdict(lambda: 1.0)
        for name, holds in rows.items():
            share, taken = rates(random, holds, draws, found[kind(name)][index] if index is not None and kind(name) in found else 0.0)
            print("| %s | %d | ±%.2f%% | %s | %.1f |" % (name, len(holds), 100 * interval(head(np.concatenate(holds)))[1], " | ".join("%.1f%%" % (100 * s) for s in share), taken), flush=True)
            product[kind(name).split(",")[0]] *= share[0]
        for of, share in product.items():
            print("\nAll %s pass for two equal builds in %.1f%%." % (of, 100 * share))


main()
