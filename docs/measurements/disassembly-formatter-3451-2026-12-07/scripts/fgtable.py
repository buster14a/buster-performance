#!/usr/bin/env python3
# fgtable.py DIR ROUNDS: the formatter gate's ticks a call at each capacity, the median over the rounds of main (dm)
# and of the change (dh), and the change's over main's; then the capacities where the change is slower.
import re, statistics, sys
directory, rounds = sys.argv[1], int(sys.argv[2])
def read(name):
    table = {}
    sums = {}
    for r in range(1, rounds + 1):
        for line in open(f"{directory}/{name}-{r}.txt"):
            m = re.match(r"format gate: capacity (\d+) ticks ([\d.]+) sum (-?\d+)", line)
            if m:
                table.setdefault(int(m.group(1)), []).append(float(m.group(2)))
                sums[int(m.group(1))] = int(m.group(3))
    return {c: statistics.median(v) for (c, v) in table.items()}, sums
main, main_sums = read("dm")
head, head_sums = read("dh")
print("| Capacity | main | change | change / main | lengths' sum |")
print("| ---: | ---: | ---: | ---: | ---: |")
worst = (0, 0)
slower = []
for c in sorted(main):
    ratio = head[c] / main[c]
    same = "" if main_sums[c] == head_sums[c] else " DIFFERENT"
    if c > 0 and ratio > worst[1]:
        worst = (c, ratio)
    if ratio > 1:
        slower.append(c)
    if c <= 4 or c % 16 == 0 or same:
        print(f"| {c} | {main[c]:.2f} | {head[c]:.2f} | {ratio:.3f} | {main_sums[c]}{same} |")
print(f"\nworst ratio past capacity 0: {worst[1]:.3f} at {worst[0]}; capacities where the change is slower: {slower}")
