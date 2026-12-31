#!/usr/bin/env python3
"""The intervals of PROTOCOL.md, A6 and B4. `intervals.py` checks itself against published values and prints them.

wilson(k, n)            Wilson's 95% score interval for one share
paired(both, old, new, neither)
                        Newcombe's hybrid score interval for paired proportions (1998, method 10), of new minus old:
                        BOTH found by both versions, OLD by the old one alone, NEW by the new one alone
unpaired(k1, n1, k2, n2)
                        Newcombe's hybrid score interval for two independent proportions (1998, method 10), first minus second
rate_bounds(k, n)       exact one-sided 95% Clopper-Pearson bounds of a rate: (lower, upper), each at 95% by itself
contexts(k, n)          how many independent draws find the fault with 95% at the lower bound, or None without a hit
"""
import math
import sys

Z = 1.959963984540054


def wilson(k, n, z=Z):
    p = k / n
    centre = 2 * n * p + z * z
    spread = z * math.sqrt(z * z + 4 * n * p * (1 - p))
    low = (centre - spread) / (2 * (n + z * z))
    high = (centre + spread) / (2 * (n + z * z))
    return (0.0 if k == 0 else low, 1.0 if k == n else high)


def paired(both, old, new, neither):
    a, b, c, d = both, new, old, neither
    n = a + b + c + d
    p1, p2 = (a + b) / n, (a + c) / n
    (l1, u1), (l2, u2) = wilson(a + b, n), wilson(a + c, n)
    product = (a + b) * (c + d) * (a + c) * (b + d)
    phi = 0.0
    if product > 0:
        cross = a * d - b * c
        corrected = cross - n / 2 if cross > n / 2 else 0.0 if cross >= 0 else cross
        phi = corrected / math.sqrt(product)
    low = math.sqrt((p1 - l1) ** 2 - 2 * phi * (p1 - l1) * (u2 - p2) + (u2 - p2) ** 2)
    high = math.sqrt((u1 - p1) ** 2 - 2 * phi * (u1 - p1) * (p2 - l2) + (p2 - l2) ** 2)
    return (p1 - p2 - low, p1 - p2 + high)


def unpaired(k1, n1, k2, n2):
    p1, p2 = k1 / n1, k2 / n2
    (l1, u1), (l2, u2) = wilson(k1, n1), wilson(k2, n2)
    return (p1 - p2 - math.sqrt((p1 - l1) ** 2 + (u2 - p2) ** 2), p1 - p2 + math.sqrt((u1 - p1) ** 2 + (p2 - l2) ** 2))


def at_most(k, n, p):
    """P(X <= k) of a binomial."""
    total = 0.0
    for i in range(k + 1):
        total += math.exp(math.lgamma(n + 1) - math.lgamma(i + 1) - math.lgamma(n - i + 1) + i * math.log(p) + (n - i) * math.log1p(-p))
    return min(total, 1.0)


def bisect(f, low, high):
    for _ in range(200):
        middle = (low + high) / 2
        if f(middle):
            low = middle
        else:
            high = middle
    return (low + high) / 2


def rate_bounds(k, n, alpha=0.05):
    lower = 0.0 if k == 0 else bisect(lambda p: 1 - at_most(k - 1, n, p) < alpha, 1e-12, 1 - 1e-12)
    upper = 1.0 if k == n else bisect(lambda p: at_most(k, n, p) > alpha, 1e-12, 1 - 1e-12)
    return (lower, upper)


def contexts(k, n, target=0.95):
    lower = rate_bounds(k, n)[0]
    return None if lower <= 0 else 1 if lower >= target else math.ceil(math.log(1 - target) / math.log1p(-lower))


def check():
    failed = 0
    cases = [
        # Newcombe, Statistics in Medicine 17 (1998), 857-872: the score interval for 81 of 263, 15 of 148 and 0 of 20.
        ("Wilson 81/263", wilson(81, 263), (0.2553, 0.3662)),
        ("Wilson 15/148", wilson(15, 148), (0.0624, 0.1605)),
        ("Wilson 0/20", wilson(0, 20), (0.0, 0.1611)),
        # The same volume, 873-890, method 10: 56 of 70 against 48 of 80.
        ("unpaired 56/70 - 48/80", unpaired(56, 70, 48, 80), (0.0524, 0.3339)),
        # The same volume, 2635-2650, method 10: the pairs 36, 12, 2, 0 (both, first only, second only, neither).
        ("paired 36 12 2 0", paired(36, 2, 12, 0), (0.0569, 0.3404)),
        # The owner's review of 31 December: the upper bound of 0 in 500.
        ("0 of 500, upper", (rate_bounds(0, 500)[1],), (0.00597,)),
    ]
    for name, got, want in cases:
        right = all(abs(g - w) < 0.00006 for g, w in zip(got, want))
        failed += not right
        print("%-24s %s  published %s  %s" % (name, " ".join("%.4f" % g for g in got), " ".join("%.4f" % w for w in want), "ok" if right else "WRONG"))
    for k, want in ((50, 37), (5, 758), (0, None)):
        right = contexts(k, 500) == want
        failed += not right
        print("contexts at %d of 500: %s  reviewed %s  %s" % (k, contexts(k, 500), want, "ok" if right else "WRONG"))
    low, high = paired(30, 4, 14, 52)
    mirrored = paired(30, 14, 4, 52)
    right = abs(low + mirrored[1]) < 1e-12 and abs(high + mirrored[0]) < 1e-12 and low < 0.1 < high
    failed += not right
    print("the difference turns its sign with the versions: %s" % ("ok" if right else "WRONG"))
    return failed


if __name__ == "__main__":
    sys.exit(1 if check() else 0)
