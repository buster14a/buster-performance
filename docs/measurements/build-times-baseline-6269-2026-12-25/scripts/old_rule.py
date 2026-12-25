"""How often the first rule of wf_bench --build-times calls two equal trees slower: python3 old_rule.py SAMPLES

SAMPLES has the cells one after another, each behind a line `== CELL`. Equal trees may trade places within a round, so the rule is asked
again for 20,000 random trades. The last line does the same for normal noise of 0.2%."""
import collections
import math
import random
import re
import statistics
import sys


def rule(rounds):
    ratios = [(h1 + h2) / (b1 + b2) for b1, h1, h2, b2 in rounds]
    noises = [abs(b1 - b2) / ((b1 + b2) / 2) for b1, h1, h2, b2 in rounds]
    return statistics.median(ratios) > 1 + statistics.median(noises)


def trade(a, b, c, d):
    if random.random() < 0.5:
        a, b, c, d = b, a, d, c
    if random.random() < 0.5:
        a, b, c, d = d, c, b, a
    return a, b, c, d


random.seed(6269)
cells = collections.defaultdict(lambda: collections.defaultdict(dict))
for line in open(sys.argv[1]):
    if line.startswith("== "):
        name, number = re.match(r"== (\w+)-(\d+)-\d+", line).groups()
    elif line.startswith("build "):
        w = dict(x.split("=") for x in line.split()[1:])
        cells[name][int(number)][int(w["slot"])] = float(w["wall"]), float(w["cpu"])
expected, draws = 0.0, 20000
for name in cells:
    for which, what in enumerate(("wall", "CPU")):
        rounds = [[cells[name][r][s][which] for s in range(4)] for r in sorted(cells[name])]
        ratios = [100 * ((b + c) / (a + d) - 1) for a, b, c, d in rounds]
        mean, reach = statistics.mean(ratios), 2.776 * statistics.stdev(ratios) / math.sqrt(len(ratios))
        alarms = sum(rule([trade(*r) for r in rounds]) for _ in range(draws)) / draws
        expected += alarms
        print("%-8s %-4s %+.2f%% (%+.2f to %+.2f), slower by the first rule: %-5s in %4.1f%% of the trades" % (name, what, mean, mean - reach, mean + reach, rule(rounds), 100 * alarms))
print("false alarms to expect in one comparison: %.1f" % expected)
alarms = sum(rule([[random.gauss(1, 0.002) for _ in range(4)] for _ in range(5)]) for _ in range(draws)) / draws
print("normal noise: %.1f%% for one time, %.0f%% for at least one of twelve" % (100 * alarms, 100 * (1 - (1 - alarms) ** 12)))
