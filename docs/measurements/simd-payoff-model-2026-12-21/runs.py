#!/usr/bin/env python3
"""Run-length census of a predicate stream: one byte per event (after an 8-byte count), predicate = byte > T.

Prints what the model needs for a guard on that predicate: the minority share, transitions, run lengths, and the
mispredicts of a cold two-bit-counter predictor indexed by the guard's own last k outcomes (k = 0..16), which is
what a fresh process can learn from this branch's history alone.

usage: runs.py FILE THRESHOLD [THRESHOLD ...]
"""
import struct
import sys


def load(path):
    data = open(path, "rb").read()
    count = struct.unpack("<Q", data[:8])[0]
    return data[8 : 8 + count]


def counter_mispredicts(outcomes, k):
    table = {}
    history = 0
    mask = (1 << k) - 1
    wrong = 0
    for taken in outcomes:
        state = table.get(history, 1)
        wrong += (state >= 2) != taken
        table[history] = min(3, state + 1) if taken else max(0, state - 1)
        history = ((history << 1) | taken) & mask
    return wrong


def census(values, threshold):
    outcomes = [int(v > threshold) for v in values]
    n = len(outcomes)
    ones = sum(outcomes)
    transitions = sum(1 for i in range(1, n) if outcomes[i] != outcomes[i - 1])
    runs = {0: [], 1: []}
    length = 1
    for i in range(1, n + 1):
        if i < n and outcomes[i] == outcomes[i - 1]:
            length += 1
        else:
            runs[outcomes[i - 1]].append(length)
            length = 1
    result = {
        "n": n,
        "true": ones,
        "minority": min(ones, n - ones),
        "transitions": transitions,
        "mean_run_true": sum(runs[1]) / max(1, len(runs[1])),
        "mean_run_false": sum(runs[0]) / max(1, len(runs[0])),
        "len1_true_runs": sum(1 for r in runs[1] if r == 1) / max(1, len(runs[1])),
    }
    for k in (0, 2, 4, 8, 12, 16):
        result["mp_k%d" % k] = counter_mispredicts(outcomes, k)
    return result


def main():
    values = load(sys.argv[1])
    n = len(values)
    print("file\t%s\tevents\t%d\tmean\t%.3f" % (sys.argv[1], n, sum(values) / max(1, n)))
    for text in sys.argv[2:]:
        r = census(values, int(text))
        keys = list(r)
        print("\t".join(["threshold"] + keys))
        print("\t".join([text] + [("%.3f" % r[k]) if isinstance(r[k], float) else str(r[k]) for k in keys]))


if __name__ == "__main__":
    main()
