#!/usr/bin/env python3
"""plan.py STUDY_DIR: the 9700X queue's plan, one lock hold per line ("MODE ROUND CFG...").

Every round visits every configuration once; a round starts at a different offset and odd rounds run backwards, so
that no configuration always follows the same neighbour. A hold has 30 configurations of the programs or of Track 2
(about 40 s) or 8 of the array loops (about 45 s).
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cfg as C  # noqa: E402

REFS = ['wf', 'clang-O0', 'clang-O1', 'clang-O2', 'clang-O3', 'clang-Os', 'clang-O0-x64', 'clang-O2-x64',
        'clang-O2-intr', 'clang-O0-intr']


def rounds(names, mode, r, chunk):
    n = len(names)
    off = (r * 37) % n
    order = names[off:] + names[:off]
    if r % 2:
        order = order[::-1]
    return ['%s %d %s' % (mode, r, ' '.join(order[i:i + chunk])) for i in range(0, n, chunk)]


def main():
    names = REFS + C.lattice()
    lines = []
    lines += rounds(names, 'prog', 1, 30)
    lines += rounds(names, 'mech', 1, 30)
    lines += rounds(names, 'mech2', 1, 30)
    lines += rounds(names, 't2', 1, 30)
    lines += rounds(names, 'prog', 2, 30)
    lines += rounds(names, 'prog', 3, 30)
    lines += rounds(names, 'al', 1, 8)
    lines += rounds(names, 'prog', 4, 30)
    lines += rounds(names, 'prog', 5, 30)
    lines += rounds(names, 't2', 2, 30)
    print('\n'.join(lines))


main()
