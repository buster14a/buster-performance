#!/usr/bin/env python3
"""How exact `wf_bench --linker` is, from the raw samples of two equal builds: python3 pass_rates.py RAW_DIRECTORY

1. The width of each row's 95% interval by several estimators.
2. The swing between the holds of a row against the error inside one: whether holds can be pooled.
3. How often a change passes that makes every row slower by a given share: 400 comparisons are drawn from the samples, hold
   by hold, and judged as the tool does: within if the interval's upper end is at most 1.01, over if its lower end isn't,
   else one more hold, and open if main's second run isn't level.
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


def median(values):
    values = np.sort(values)
    low = max(int((len(values) - 1.96 * len(values) ** 0.5) / 2), 0)
    return values[low], values[len(values) - 1 - low]


def trimmed(share):
    def interval(values):
        values = np.sort(values)
        cut = int(share * len(values))
        middle = values[cut:len(values) - cut].mean()
        clipped = values.copy()
        clipped[:cut] = values[cut]
        clipped[len(values) - cut:] = values[len(values) - cut - 1]
        left = len(values) - 2 * cut
        freedom = left - 1
        reach = (1.96 + 2.4 / freedom + 3 / freedom**2) * clipped.std(ddof=1) * len(values) ** 0.5 / left
        return middle - reach, middle + reach

    return interval


ONE = lambda arms: arms[:, 1] - arms[:, 0]
BOTH = lambda arms: arms[:, 1] - (arms[:, 0] + arms[:, 2]) / 2
CONTROL = lambda arms: arms[:, 2] - arms[:, 0]
METHODS = {
    "median, one run of main (the first tool)": (ONE, median),
    "median, both runs of main": (BOTH, median),
    "trimmed mean, one run of main": (ONE, trimmed(0.2)),
    "trimmed mean, both runs of main (the tool now)": (BOTH, trimmed(0.2)),
}


def main():
    rows = load(sys.argv[1])
    print("Half the width of a row's interval in %, all its holds together")
    for name, (difference, interval) in METHODS.items():
        width = collections.defaultdict(list)
        for (_, mode), holds in rows.items():
            low, high = interval(difference(np.concatenate(holds)))
            width[mode].append(50 * (high - low))
        print("  %-48s" % name + ", ".join("%s %.2f to %.2f, mean %.2f" % (m, min(w), max(w), np.mean(w)) for m, w in sorted(width.items())))
    print("Swing between the holds of a row against the error inside one, in % (trimmed mean, both runs of main)")
    for mode in ("default", "one"):
        swing, error = [], []
        for (_, of), holds in rows.items():
            if of == mode:
                intervals = [trimmed(0.2)(BOTH(hold)) for hold in holds]
                middles = [(low + high) / 2 for low, high in intervals]
                swing += [(m - np.mean(middles)) ** 2 * len(middles) / (len(middles) - 1) for m in middles]
                error += [((high - low) / 2 / 1.98) ** 2 for low, high in intervals]
        print("  %-8s swing %.2f, error %.2f" % (mode, 100 * np.mean(swing) ** 0.5, 100 * np.mean(error) ** 0.5))
    random = np.random.default_rng(5)
    limit, control, draws = math.log(1.01), (math.log(0.995), math.log(1.005)), 400
    for name in ("median, one run of main (the first tool)", "trimmed mean, both runs of main (the tool now)"):
        difference, interval = METHODS[name]
        for most in (4, 8):
            print("%s, up to %d holds" % (name, most))
            for slower in (0, 0.005, 0.01, 0.015, 0.02):
                every, shares = 1.0, []
                for holds in rows.values():
                    arms = np.concatenate(holds)
                    arms = arms - arms.mean(0)
                    size, passed = round(len(arms) / len(holds)), 0
                    for _ in range(draws):
                        drawn = arms[random.integers(0, len(arms), size * most)].copy()
                        drawn[:, 1] += math.log(1 + slower)
                        for hold in range(2, most + 1):
                            low, high = interval(difference(drawn[: size * hold]))
                            below, above = interval(CONTROL(drawn[: size * hold]))
                            level = below <= control[1] and above >= control[0]
                            if level and (high <= limit or low > limit):
                                passed += high <= limit
                                break
                    shares.append(passed / draws)
                    every *= passed / draws
                print("  every row %.1f%% slower: a row passes in %.3f to %.3f, all %d in %.3f" % (100 * slower, min(shares), max(shares), len(shares), every))


main()
