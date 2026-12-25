"""Whether delays are delivered to the caller: python3 read.py ROW NS NS SAMPLES... (arrive's lines)

Of each round the time from the place of the delay to the caller's answer, less that of its own link without a delay. In each block of ten
rounds their mean without the lowest and the highest fifth, then the blocks' mean and Student's 95% interval. Delivered is an estimate
within 10% of the delay whose interval lies within 20%."""
import statistics
import sys


def middle(values):
    values = sorted(values)
    cut = len(values) // 5
    return statistics.mean(values[cut:len(values) - cut])


row, delays, holds = sys.argv[1], [int(x) / 1000 for x in sys.argv[2:4]], []
for name in sys.argv[4:]:
    one = {}
    for line in open(name):
        r, number, setting, after, wall = line.split()
        if r == row:
            one.setdefault(int(number), {})[int(setting)] = (int(after) / 1000, int(wall) / 1000)
    holds.append([one[n] for n in sorted(one) if len(one[n]) == 3])
rounds = [r for h in holds for r in h]
print("%s: %d rounds in %d holds, %.3f ms in all, %.1f us of them behind the place of the delay" % (row, len(rounds), len(holds), middle([r[0][1] for r in rounds]) / 1000, middle([r[0][0] for r in rounds])))
for setting, delay in enumerate(delays, 1):
    blocks = [middle([r[setting][0] - r[0][0] for r in h[i:i + 10]]) for h in holds for i in range(0, len(h) - 9, 10)]
    f = len(blocks) - 1
    mean, reach = statistics.mean(blocks), (1.96 + 2.4 / f + 3 / f**2) * statistics.stdev(blocks) / len(blocks) ** 0.5
    low, share, high = 100 * (mean - reach) / delay, 100 * mean / delay, 100 * (mean + reach) / delay
    says = "delivered" if 90 <= share <= 110 and low >= 80 and high <= 120 else "not delivered" if high < 90 or low > 110 else "inconclusive"
    print("  %7.1f us arrive as %7.2f us, %5.1f%% (%.1f to %.1f): %s" % (delay, mean, share, low, high, says))
