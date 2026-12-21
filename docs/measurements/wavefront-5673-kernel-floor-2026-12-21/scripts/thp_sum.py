#!/usr/bin/env python3
"""The compiler's text as 4 KiB pages against one file-backed 2 MiB page: whole-core cycles a compile (buster#5673).
usage: thp_sum.py RES/thp CORPUS..."""
import sys, os, statistics
def st(p):
    o = {}
    for l in open(p):
        q = l.strip().split(',')
        if len(q) > 3 and q[0] and not q[0].startswith('#'):
            try: o[q[2]] = float(q[0])
            except ValueError: pass
    return o
d = sys.argv[1]
print('corpus\tbinary\tuser\tkernel\tall\tfaults\tinsn_user\tinsn_kernel\trounds')
for c in sys.argv[2:]:
    n = float(open(f'{d}/{c}_runs.txt').read().split()[1])
    for b in ('buster-wf-cc', 'wf-cc-4k', 'wf-cc-2m'):
        rounds = [st(f'{d}/{c}_{b}_{r}.csv') for r in (1, 2, 3) if os.path.exists(f'{d}/{c}_{b}_{r}.csv')]
        med = lambda k: statistics.median(x[k] for x in rounds) / n
        print(f"{c}\t{b}\t{med('cycles:u'):.0f}\t{med('cycles:k'):.0f}\t{med('cycles:u') + med('cycles:k'):.0f}\t{med('page-faults'):.1f}\t{med('instructions:u'):.0f}\t{med('instructions:k'):.0f}\t{len(rounds)}")
