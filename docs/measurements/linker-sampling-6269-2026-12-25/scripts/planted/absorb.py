"""How much of a delay in the daemon arrives at the client: python3 read.py SAMPLES (absorb's lines)

Within each daemon, for each direction of the edit: a setting's trimmed mean less that without a delay. Then the mean over the daemons
with its 95% interval, since a daemon is one sample."""
import statistics
import sys

SETTINGS = ["none", "4.6 us behind accept", "4.6 us before the answer", "10 us behind accept", "10 us before the answer", "50 us behind accept", "50 us before the answer"]


def middle(values):
    values = sorted(values)
    cut = len(values) // 5
    return statistics.mean(values[cut:len(values) - cut])


times, patched = {}, 0
for line in open(sys.argv[1]):
    daemon, setting, direction, ns, one = map(int, line.split())
    times.setdefault(daemon, {}).setdefault((setting, direction), []).append(ns)
    patched += one
daemons = [t for t in times.values() if len(t) == 14 and min(map(len, t.values())) >= 5]
print("%d relinks, %d patched, %d daemons, without a delay %.1f us" % (sum(len(v) for t in times.values() for v in t.values()), patched, len(daemons),
      statistics.mean(middle(t[0, d]) for t in daemons for d in (0, 1)) / 1000))
for setting in range(1, 7):
    gains = [statistics.mean(middle(t[setting, d]) - middle(t[0, d]) for d in (0, 1)) / 1000 for t in daemons]
    mean, error = statistics.mean(gains), statistics.stdev(gains) / len(gains) ** 0.5
    print("%-26s %6.2f us, 95%% interval %6.2f to %6.2f" % (SETTINGS[setting], mean, mean - 2 * error, mean + 2 * error))
