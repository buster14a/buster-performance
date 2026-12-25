#!/usr/bin/env python3
"""verdicts.py BEFORE AFTER [BEFORE_NAME AFTER_NAME]

Compares two outputs of `wf_equiv --all`, one verdict for each unit, compiler and function. Says how many changed and how, and lists those
that are weaker or gone. Exits with 1 if there is one. Totals can't show this: one lost proof and one new one leave them as they are.
"""
import collections, sys

RANK = {"proved": 6, "proved to 3 turns": 5, "proved in part": 4, "wide": 3, "undefined": 2, "undecided": 2, "unreadable": 1, "left out": 1, "refused": 1, "order": 0, "differs": 0}

def read(path):
    verdicts = {}
    seen = collections.Counter()
    with open(path, errors="replace") as lines:
        for line in lines:
            field = line.rstrip("\n").split("\t")
            if len(field) >= 4 and field[3] in RANK:
                name = tuple(field[:3])
                seen[name] += 1  # the tool cuts long names, so some are there more than once, always in the same order
                key = name + (str(seen[name]),)
                verdicts[key] = (field[3], field[4] if len(field) > 4 else "")
    if not verdicts:
        sys.exit(f"{path}: no verdicts")
    return verdicts

def main():
    before, after = read(sys.argv[1]), read(sys.argv[2])
    same = weaker = 0
    changes = collections.Counter()
    bad = []
    for key, (old, why) in before.items():
        new, reason = after.get(key, ("gone", ""))
        if new == old:
            same += 1
            continue
        changes[old, new] += 1
        if new == "gone" or RANK[new] < RANK[old]:
            bad.append((key, old, new, reason))
    added = [key for key in after if key not in before]
    print(f"{len(before)} verdicts before, {len(after)} after: {same} the same, {sum(changes.values())} changed or gone, {len(added)} new")
    for (old, new), count in sorted(changes.items(), key=lambda c: -c[1]):
        print(f"  {count:6} {old} -> {new}{'   (weaker)' if new == 'gone' or RANK[new] < RANK[old] else ''}")
    new = collections.Counter(after[key][0] for key in added)
    if new:
        print("  new: " + ", ".join(f"{count} {verdict}" for verdict, count in new.most_common()))
    for key, old, verdict, reason in sorted(bad):
        print("weaker: " + "\t".join(key[:3]) + f"\t{old} -> {verdict}\t{reason}")
    print(f"{len(bad)} weaker or gone")
    return 1 if bad else 0

sys.exit(main())
