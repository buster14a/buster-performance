"""The head against main under each way of sampling: python3 sampling.py RAW... (the output of sampling.c, one file a hold)"""
import collections
import math
import sys

WAYS = (("main, head, main", "mhm"), ("main, head, head", "mhh"), ("main, head, main, head", "mhmh"))
LIMIT = 0.5


def interval(pairs):
    """The mean of what the pairs' differences are without their lowest and highest fifth, and half its 95% interval, from a round's mean of
    the winsorized differences (Tukey and McLaughlin). A round counts once, however many pairs it has."""
    count, cut = len(pairs[0]), len(pairs[0]) // 5
    left = count - 2 * cut
    middle, kept = 0, [0] * count
    for values in pairs:
        order = sorted(values)
        middle += sum(order[cut:count - cut]) / left / len(pairs)
        for i, v in enumerate(values):
            kept[i] += min(max(v, order[cut]), order[count - 1 - cut]) / len(pairs)
    mean = sum(kept) / count
    freedom = left - 1
    spread = math.sqrt(sum((v - mean) ** 2 for v in kept) / (count - 1))
    return middle, (1.96 + 2.4 / freedom + 3 / freedom**2) * spread * math.sqrt(count) / left


rounds = collections.defaultdict(dict)
for name in sys.argv[1:]:
    for line in open(name):
        way, block, round_, arm, place, *values = map(int, line.split())
        rounds[(way, name, block, round_)][(arm, place)] = values
verdicts = []
for way, (title, arms) in enumerate(WAYS):
    whole = [r for key, r in rounds.items() if key[0] == way and len(r) == 4 * len(arms)]
    print("%s: %d rounds" % (title, len(whole)))
    for k, (what, relative) in enumerate((("cycles", 1), ("time", 1), ("instructions", 0), ("mispredicts", 0))):
        column = (1, 0, 2, 3)[k]
        values = [[sum(math.log(r[a, p][column]) if relative else r[a, p][column] for p in range(4)) / 4 for a in range(len(arms))] for r in whole]
        middle, half = interval([[v[h] - v[m] for v in values] for h, a in enumerate(arms) if a == "h" for m, b in enumerate(arms) if b == "m"])
        if relative:
            low, high = 100 * (math.exp(middle - half) - 1), 100 * (math.exp(middle + half) - 1)
            print("  %-12s %+.2f%% [%+.2f, %+.2f]" % (what, 100 * (math.exp(middle) - 1), low, high))
            if what == "cycles":
                verdicts.append((low > 0, high < 0, -LIMIT < low and high < LIMIT)[way])
        else:
            print("  %-12s %+.0f +-%.0f" % (what, middle, half))
for (title, _), rule, good in zip(WAYS, ("above 0", "below 0", "inside +-%.1f%%" % LIMIT), verdicts):
    print("cycles, %s: %s %s" % (title, rule, "yes" if good else "NO"))
print("the effect is reproduced and gone" if all(verdicts) else "NOT shown")
