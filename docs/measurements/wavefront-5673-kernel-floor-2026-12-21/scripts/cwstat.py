#!/usr/bin/env python3
"""Whole-core cycles a compile (perf stat -a -C 2 around a spawn loop) next to the task's own counters (buster#5673).
usage: cwstat.py RES_DIR CORPUS..."""
import sys, os
def st(p):
    o = {}
    if os.path.exists(p):
        for l in open(p):
            q = l.strip().split(',')
            if len(q) > 3 and q[0] and not q[0].startswith('#'):
                try: o[q[2]] = (float(q[0]), q[3])
                except ValueError: pass
    return o
res = sys.argv[1]
base = st(f'{res}/base/cw_stat_ow.csv'); bn = float(open(f'{res}/base/cw_stat_runs.txt').read().split()[1])
b = {k: v[0] / bn for k, v in base.items()}
print('corpus\tmode\truns\twhole_core_user\twhole_core_kernel\twhole_core_total\trsd_u\trsd_k\tfaults\tswitches\ttask_user\ttask_kernel\tkernel_not_in_task_counters\tinsn_k')
print(f"base\tow\t{bn:.0f}\t{b['cycles:u']:.0f}\t{b['cycles:k']:.0f}\t{b['cycles:u'] + b['cycles:k']:.0f}\t{base['cycles:u'][1]}\t{base['cycles:k'][1]}\t{b['page-faults']:.1f}\t{b['context-switches']:.1f}\t\t\t\t{b['instructions:k']:.0f}")
for c in sys.argv[2:]:
    for mode in ('ow', 'fresh'):
        s = st(f'{res}/{c}/cw_stat_{mode}.csv')
        if not s: continue
        n = float(open(f'{res}/{c}/cw_stat_runs.txt').read().split()[1])
        t = st(f'{res}/{c}/stat_{mode}.csv')
        u, k = s['cycles:u'][0] / n, s['cycles:k'][0] / n
        tu, tk = t['cycles:u'][0], t['cycles:k'][0]
        print(f"{c}\t{mode}\t{n:.0f}\t{u:.0f}\t{k:.0f}\t{u + k:.0f}\t{s['cycles:u'][1]}\t{s['cycles:k'][1]}\t{s['page-faults'][0] / n:.1f}\t{s['context-switches'][0] / n:.1f}\t{tu:.0f}\t{tk:.0f}\t{k - b['cycles:k'] - tk:.0f}\t{s['instructions:k'][0] / n:.0f}")
