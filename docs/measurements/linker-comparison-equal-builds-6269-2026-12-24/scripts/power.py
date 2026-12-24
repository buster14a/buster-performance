#!/usr/bin/env python3
"""How often `wf_bench --linker`'s gate passes, from the raw samples of two equal builds: python3 power.py RAW_DIRECTORY... [DRAWS]

Two equal builds are drawn from the samples: a round keeps its three runs, main, head and main again, but in random order, since for
equal builds each of the three could have been the head's. So the drawn builds are equal in truth, not only on average. A row that is
slower by X has every run of the head multiplied by 1 + X.

A hold can favour a build as a whole, and rounds that are drawn from all holds of a row don't show that. So the first part estimates
it: how much further the holds of a row are apart than the rounds inside them explain, as a standard deviation of the head's ratio,
and the most that these samples leave possible at 95%. The rates are then given without such an effect and with that most.

Each row is judged as the tool does it, hold by hold: from two holds on it is within if the interval's upper end is at most 1.01 and
over if its lower end isn't, else one more hold, up to eight. It is open too as long as main's second run isn't level with the first.

Several directories are several runs of the same comparison: each row has the holds of all.
"""
import collections
import glob
import math
import os
import re
import sys

import numpy as np


def load(directories):
    rows = collections.defaultdict(list)
    for path in sorted(path for directory in directories for path in glob.glob(os.path.join(directory, "*.raw"))):
        name = re.match(r"(\w+?)-(default|one)-(\d+)\.raw", os.path.basename(path))
        if name:
            lines = [line.split()[1:4] for line in open(path) if line.startswith("sample")]
            table = np.array([[float(word.split("=")[-1]) for word in line] for line in lines])
            rounds = np.full((int(table[:, 0].max()) + 1, 12), np.nan)
            rounds[table[:, 0].astype(int), table[:, 1].astype(int)] = np.log(table[:, 2])
            rounds = rounds[~np.isnan(rounds).any(1)]
            arms = rounds.reshape(len(rounds), 3, 4).mean(2)
            rows[(name[1], name[2])].append(arms - arms.mean(1, keepdims=True))
    return rows


def parts(values, share=0.2):
    """The trimmed mean of each column of draws, and each value as the trimming leaves it."""
    count = values.shape[-1]
    cut = int(share * count)
    ordered = np.sort(values, axis=-1)
    low, high = ordered[..., cut], ordered[..., count - cut - 1]
    middle = ordered[..., cut:count - cut].mean(-1)
    return middle, np.clip(values, low[..., None], high[..., None]), count - 2 * cut


def reach(clipped, left):
    count = clipped.shape[-1]
    freedom = left - 1
    return (1.96 + 2.4 / freedom + 3 / freedom**2) * clipped.std(-1, ddof=1) * count ** 0.5 / left


def average_first(arms):
    middle, clipped, left = parts(arms[..., 1] - (arms[..., 0] + arms[..., 2]) / 2)
    return middle, reach(clipped, left)


def each_run(arms):
    first, a, left = parts(arms[..., 1] - arms[..., 0])
    second, b, left = parts(arms[..., 1] - arms[..., 2])
    return (first + second) / 2, reach((a + b) / 2, left)


def control(arms):
    middle, clipped, left = parts(arms[..., 2] - arms[..., 0])
    return middle, reach(clipped, left)


METHODS = {"main's two runs averaged, then trimmed": average_first, "trimmed against each of main's runs, then averaged": each_run}


def effects(rows, method):
    """By mode: the holds' own effect on the head's ratio, and the most that is possible at 95%, both as a standard deviation."""
    result = {}
    for mode in ("default", "one"):
        total, freedom, errors = 0.0, 0, []
        for (_, of), holds in rows.items():
            if of == mode and len(holds) > 1:
                each = [method(hold) for hold in holds]
                error = [(half / 1.98) ** 2 for _, half in each]
                middle = np.average([m for m, _ in each], weights=[1 / e for e in error])
                total += sum((m - middle) ** 2 / e for (m, _), e in zip(each, error))
                freedom += len(holds) - 1
                errors += error
        error = np.mean(errors)
        low = np.quantile(np.random.default_rng(3).chisquare(freedom, 400000), 0.05)
        result[mode] = (error**0.5, (error * max(total / freedom - 1, 0)) ** 0.5, (error * max(total / low - 1, 0)) ** 0.5, total / freedom, freedom)
    return result


def draw(random, holds, draws, most, effect):
    """DRAWS comparisons of MOST holds each: rounds of three arms, whose names are given out anew, and an effect of each hold."""
    size = round(np.mean([len(hold) for hold in holds]))
    arms = np.concatenate(holds)
    drawn = arms[random.integers(0, len(arms), (draws, size * most))]
    drawn = np.take_along_axis(drawn, random.random(drawn.shape).argsort(-1), -1)
    if effect > 0:
        # The head's ratio is to the mean of two runs, so its variance is one and a half times that of an arm.
        drawn = drawn + np.repeat(random.normal(0, effect / 1.5**0.5, (draws, most, 3)), size, axis=1)
    return drawn, size


def main():
    draws = int(sys.argv[-1]) if sys.argv[-1].isdigit() else 2000
    rows = load([a for a in sys.argv[1:] if not a.isdigit()])
    slower = [0, 0.0025, 0.005, 0.0075, 0.01, 0.0125, 0.015, 0.02, 0.03]
    limit, level = math.log(1.01), (math.log(0.995), math.log(1.005))
    print("%d rows with %d to %d holds" % (len(rows), min(map(len, rows.values())), max(map(len, rows.values()))))
    for name, method in METHODS.items():
        print("\n%s" % name)
        found = effects(rows, method)
        for mode, (error, effect, most, ratio, freedom) in found.items():
            width = [100 * method(np.concatenate(holds))[1] for (_, of), holds in rows.items() if of == mode]
            print("  %-8s half the width of a row's interval %.2f%% to %.2f%%. In one hold the rounds explain %.2f%%, and the holds' own effect is %.2f%%, at most %.2f%% (their spread is %.2f times what the rounds explain, %d degrees of freedom)"
                  % (mode, min(width), max(width), 100 * error, 100 * effect, 100 * most, ratio, freedom))
        for at_most in (False, True):
            random = np.random.default_rng(7)
            passes, overs, covers, bias, taken = {}, {}, {}, {}, {}
            for row, holds in rows.items():
                state = {x: np.zeros(draws, dtype=int) for x in slower}  # 0 open, 1 within, 2 over
                covered = np.zeros(draws, dtype=bool)
                took = np.full(draws, 8)
                middles = []
                block = 250
                for start in range(0, draws, block):
                    many = min(block, draws - start)
                    drawn, size = draw(random, holds, many, 8, found[row[1]][2] if at_most else 0)
                    for hold in range(2, 9):
                        middle, half = method(drawn[:, : size * hold])
                        c_middle, c_half = control(drawn[:, : size * hold])
                        is_level = (c_middle - c_half <= level[1]) & (c_middle + c_half >= level[0])
                        for x in slower:
                            s = state[x][start : start + many]
                            shift = math.log(1 + x)
                            within = (s == 0) & is_level & (middle + shift + half <= limit)
                            over = (s == 0) & is_level & (middle + shift - half > limit)
                            if x == 0:
                                newly = within | over | ((hold == 8) & (s == 0))
                                covered[start : start + many][newly] = (np.abs(middle) <= half)[newly]
                                took[start : start + many][within | over] = hold
                            s[within] = 1
                            s[over] = 2
                    middles.append(method(drawn)[0])
                passes[row] = {x: float((state[x] == 1).mean()) for x in slower}
                overs[row] = {x: float((state[x] == 2).mean()) for x in slower}
                covers[row] = float(covered.mean())
                bias[row] = 100 * float(np.concatenate(middles).mean())
                taken[row] = float(took.mean())
            print("  %s:" % ("With the most that a hold can favour a build" if at_most else "Without an effect of the holds"))
            print("    equal builds read %.2f%% to %.2f%% on average, and a row takes %.1f holds" % (min(bias.values()), max(bias.values()), np.mean(list(taken.values()))))
            print("    the interval has the truth when a row is decided: %.3f to %.3f by row; in all %d rows at once: %.3f" % (min(covers.values()), max(covers.values()), len(covers), np.prod(list(covers.values()))))
            none = np.prod([p[0] for p in passes.values()])
            print("    an equal gate says over: %.3f" % (1 - np.prod([1 - o[0] for o in overs.values()])))
            print("    slower by | a row passes: least, middle, most | one such row among equal ones, the gate passes: least, average, most | all rows slower, the gate passes")
            for x in slower:
                p = np.array([passes[r][x] for r in passes])
                others = np.array([none / passes[r][0] if passes[r][0] else 0 for r in passes])
                print("      %5.2f%% | %.3f  %.3f  %.3f | %.3f  %.3f  %.3f | %.3f" % (100 * x, p.min(), np.median(p), p.max(), (p * others).min(), (p * others).mean(), (p * others).max(), np.prod(p)))
            worst = sorted(((passes[r][0.01], " ".join(r)) for r in passes), reverse=True)[:4]
            print("    rows that pass most often at 1%%: %s" % ", ".join("%s %.2f" % (r, p) for p, r in worst))


main()
