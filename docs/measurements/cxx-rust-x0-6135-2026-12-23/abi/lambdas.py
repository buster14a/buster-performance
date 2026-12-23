#!/usr/bin/env python3
"""buster#6135, X0.4: works every closure's number out from the order of the text, and compares it with clang's.

usage: lambdas.py FILE...   (what lambdas.cpp writes, one file a unit)

The rule: inside one declaration, the closures whose call operators take the same parameter types are numbered from 1 in the
order they stand in. An instance of a template numbers its own closures again, with its own types. A closure whose name can't
leave the unit has no such number (clang's $_N): `own` counts them."""
import collections
import os
import sys


def main():
    print("unit\tclosures\tin_templates\town\tnumbered\tnumber_over_1\twrong")
    total = collections.Counter()
    for path in sys.argv[1:]:
        rows = []
        for line in open(path):
            _, number, context, place, kind, parameters = line.split()
            rows.append((int(context), tuple(int(x) for x in place.split(":")), kind, parameters, int(number)))
        count = collections.Counter()
        wrong = 0
        tally = collections.Counter(closures=len(rows))
        for context, place, kind, parameters, number in sorted(rows, key=lambda r: (r[0], r[1])):
            tally["in_templates"] += kind == "p"
            if number == 0:
                tally["own"] += 1
                continue
            count[context, parameters] += 1
            mine = count[context, parameters]
            tally["numbered"] += 1
            tally["over"] += number > 1
            if mine != number:
                wrong += 1
                print(f"  {os.path.basename(path)}: context {context} at {place} {kind} ({parameters[:80]}): {mine}, clang {number}", file=sys.stderr)
        tally["wrong"] = wrong
        total += tally
        print("\t".join([os.path.basename(path)] + [str(tally[k]) for k in ("closures", "in_templates", "own", "numbered", "over", "wrong")]))
    print("\t".join(["all"] + [str(total[k]) for k in ("closures", "in_templates", "own", "numbered", "over", "wrong")]))


main()
