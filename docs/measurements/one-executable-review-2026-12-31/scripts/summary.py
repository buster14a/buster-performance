#!/usr/bin/env python3
# summary.py SAMPLES.csv: medians in millions, and over buster-cc. A row of the samples is file,arm,round,event,count.
import collections, csv, statistics, sys
EVENTS = ("instructions:u", "branches:u", "branch-misses:u", "cycles:u", "cycles:k")
runs = collections.defaultdict(list)
for name, arm, _, event, count in csv.reader(open(sys.argv[1])):
    runs[name, arm, event].append(float(count) / 1e6)
arms = list(dict.fromkeys(arm for _, arm, _ in runs))
for name in dict.fromkeys(key[0] for key in runs):
    print(name)
    for arm in arms:
        row = "  %-10s n=%2d" % (arm, len(runs[name, arm, EVENTS[0]]))
        for event in EVENTS:
            value = statistics.median(runs[name, arm, event])
            row += "  %s %.3f (%+.2f%%)" % (event, value, (value / statistics.median(runs[name, "buster-cc", event]) - 1) * 100)
        total = [u + k for u, k in zip(runs[name, arm, "cycles:u"], runs[name, arm, "cycles:k"])]
        low, middle, high = statistics.quantiles(total, n=4)
        print(row + "  both %.2f [%.2f, %.2f]" % (middle, low, high))
