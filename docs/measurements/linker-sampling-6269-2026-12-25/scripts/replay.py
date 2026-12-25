"""Whether cells of whole links that the frozen tool timed would have ended at the same round by the new interval: python3 replay.py RAW...

A cell ends when the head's interval is within 0.25% on both sides, asked every 20 rounds from the 40th on, or when its 40 s are over.
The new interval is the wider of the one by rounds and the one by blocks of ten rounds. So it can only end a cell later."""
import collections, math, re, sys
import numpy as np


def reach(values):
    values = np.sort(np.asarray(values)); n = len(values); cut = n // 5; left = n - 2 * cut
    if n < 2 or left < 2:
        return math.inf
    clipped = np.clip(values, values[cut], values[n - 1 - cut]); f = left - 1
    return (1.96 + 2.4 / f + 3 / f**2) * clipped.std(ddof=1) * n**0.5 / left


def middle(values):
    values = np.sort(values); cut = len(values) // 5
    return values[cut:len(values) - cut].mean()


def width(values, block, both):
    r = reach(values)
    if both:
        count = max(1, len(values) // block)
        r = max(r, reach([middle(values[i * block:(i + 1) * block if i + 1 < count else len(values)]) for i in range(count)]))
    middle_ = math.exp(middle(values))
    return 0.5 * middle_ * (math.exp(r) - math.exp(-r))


def ends(values, both, first, block=10):
    for n in range(40, len(values) + 1, 20):
        if width(np.concatenate([first, values[:n]]) if len(first) else values[:n], block, both) <= 0.0025:
            return n
    return None


for path in sys.argv[1:]:
    rounds = collections.defaultdict(dict)
    for line in open(path):
        if line.startswith("sample "):
            w = dict(x.split("=") for x in line.split()[1:]); rounds[int(w["round"])][int(w["run"])] = math.log(int(w["wall_ns"]))
    a = np.array([[rounds[r][i] for i in range(16)] for r in sorted(rounds)]).reshape(-1, 4, 4).mean(2); v = (a[:, 1] + a[:, 3] - a[:, 0] - a[:, 2]) / 2
    old, new = ends(v, False, []), ends(v, True, [])
    print("%-34s %4d rounds  old rule: %-14s new rule: %-14s %s" % (re.sub(r"d/|raw/|\.raw", "", path), len(v), old or "time", new or "time", "same" if (old or 0) == (new or 0) else "**differs**"))
