#!/usr/bin/env python3
"""How often `wf_bench --linker`'s gate passes, from the raw samples of two equal builds: python3 power.py RAW_DIRECTORY [DRAWS]

Two equal builds are drawn from the samples: a round keeps its three runs, main, head and main again, but in random order, since for
equal builds each of the three could have been the head's. So the drawn builds are equal in truth, not only on average. A row that is
slower by X has every run of the head multiplied by 1 + X. Each row is judged as the tool does it, hold by hold: from two holds
on it is within if the interval's upper end is at most 1.01 and over if its lower end isn't, else one more hold, up to eight. It is
open too as long as main's second run isn't level with the first.
"""
import collections
import glob
import math
import os
import re
import sys

import numpy as np


def load(directory):
    rows = collections.defaultdict(list)
    for path in sorted(glob.glob(os.path.join(directory, "*.raw"))):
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


def main():
    rows = load(sys.argv[1])
    draws = int(sys.argv[2]) if len(sys.argv) > 2 else 2000
    slower = [0, 0.0025, 0.005, 0.0075, 0.01, 0.0125, 0.015, 0.02, 0.03]
    limit, level = math.log(1.01), (math.log(0.995), math.log(1.005))
    print("The samples as they are, by each estimate: half the width of a row's interval, and whether its holds swing more than the rounds inside one explain")
    for name, method in METHODS.items():
        for mode in ("default", "one"):
            width, swing, error = [], [], []
            for (_, of), holds in rows.items():
                if of == mode:
                    width.append(100 * method(np.concatenate(holds))[1])
                    each = [method(hold) for hold in holds]
                    middles = [middle for middle, _ in each]
                    swing += [(m - np.mean(middles)) ** 2 * len(middles) / (len(middles) - 1) for m in middles]
                    error += [(half / 1.98) ** 2 for _, half in each]
            print("  %-50s %-8s %.2f%% to %.2f%%; swing %.2f%%, error %.2f%%" % (name, mode, min(width), max(width), 100 * np.mean(swing) ** 0.5, 100 * np.mean(error) ** 0.5))
    for name, method in METHODS.items():
        random = np.random.default_rng(7)
        passes, overs, widths, covers, bias = {}, {}, {}, {}, {}
        for row, holds in rows.items():
            arms = np.concatenate(holds)
            size = round(len(arms) / len(holds))
            state = {x: np.zeros(draws, dtype=int) for x in slower}  # 0 open, 1 within, 2 over
            covered = np.zeros(draws, dtype=bool)
            done = np.zeros(draws, dtype=bool)
            block = 250
            for start in range(0, draws, block):
                many = min(block, draws - start)
                drawn = arms[random.integers(0, len(arms), (many, size * 8))]
                drawn = np.take_along_axis(drawn, random.random(drawn.shape).argsort(-1), -1)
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
                        s[within] = 1
                        s[over] = 2
            passes[row] = {x: float((state[x] == 1).mean()) for x in slower}
            overs[row] = {x: float((state[x] == 2).mean()) for x in slower}
            covers[row] = float(covered.mean())
            one = arms[random.integers(0, len(arms), (draws, len(arms)))]
            one = np.take_along_axis(one, random.random(one.shape).argsort(-1), -1)
            middle, half = method(one)
            widths[row] = 100 * float(half.mean())
            bias[row] = 100 * float(middle.mean())
        print("\n%s\n  half the width: default lanes %.2f%%, one lane %.2f%% on average. For equal builds it reads %.2f%% to %.2f%%" % (
            name, np.mean([w for r, w in widths.items() if r[1] == "default"]), np.mean([w for r, w in widths.items() if r[1] == "one"]), min(bias.values()), max(bias.values())))
        print("  the interval has the truth when a row is decided: %.3f to %.3f by row; in all %d rows at once: %.3f" % (min(covers.values()), max(covers.values()), len(covers), np.prod(list(covers.values()))))
        none = np.prod([p[0] for p in passes.values()])
        print("  slower by   a row passes: least, middle, most   | one such row among equal ones: the gate passes, least to most | all rows slower: the gate passes | an equal gate says over: %.3f" % (1 - np.prod([1 - o[0] for o in overs.values()])))
        for x in slower:
            p = np.array([passes[r][x] for r in passes])
            others = np.array([none / passes[r][0] if passes[r][0] else 0 for r in passes])
            print("  %5.2f%%      %.3f  %.3f  %.3f                      | %.3f to %.3f, on average %.3f | %.3f" % (100 * x, p.min(), np.median(p), p.max(), (p * others).min(), (p * others).max(), (p * others).mean(), np.prod(p)))
        worst = sorted(((passes[r][0.01], " ".join(r)) for r in passes), reverse=True)[:4]
        print("  rows that pass most often at 1%%: %s" % ", ".join("%s %.2f" % (r, p) for p, r in worst))


main()
