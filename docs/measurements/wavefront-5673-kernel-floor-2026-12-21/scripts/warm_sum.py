#!/usr/bin/env python3
"""Warm compiles (buster-wf --bench-warm, one process): cycles, faults and system calls a compile (buster#5673).
A compile's cost is (the 21-compile run - the 1-compile run) / 20; its system calls are (strace of 3 - strace of 1) / 2.
usage: warm_sum.py RES OUT.tsv CORPUS..."""
import sys, re, collections, os
def st(p):
    o = {}
    for l in open(p):
        q = l.strip().split(',')
        if len(q) > 3 and q[0] and not q[0].startswith('#'):
            try: o[q[2]] = float(q[0])
            except ValueError: pass
    return o
CALL = re.compile(r'^\d+\s+([a-z_0-9]+)\(')
def calls(p):
    c = collections.Counter()
    for l in open(p, errors='replace'):
        m = CALL.match(l)
        if m: c[m.group(1)] += 1
    return c
def faults(p):
    n = 0
    for l in open(p, errors='replace'):
        if l[:1].isdigit() or (l[:1] == ' ' and l.strip()[:1].isdigit() and ':' in l.split()[0]): n += 1
    return n
res, out = sys.argv[1], sys.argv[2]
rows = []
names = set()
for c in sys.argv[3:]:
    a, b = st(f'{res}/{c}/warm_stat_1.csv'), st(f'{res}/{c}/warm_stat_21.csv')
    r = {'corpus': c}
    for k, kk in (('cycles:u', 'task_user'), ('cycles:k', 'task_kernel'), ('instructions:u', 'task_insn_user'), ('instructions:k', 'task_insn_kernel'), ('page-faults', 'task_faults')):
        r[kk] = (b[k] - a[k]) / 20
    if os.path.exists(f'{res}/{c}/cw_warm_stat_21.csv'):
        a, b = st(f'{res}/{c}/cw_warm_stat_1.csv'), st(f'{res}/{c}/cw_warm_stat_21.csv')
        r['core_user'] = (b['cycles:u'] - a['cycles:u']) / 20
        r['core_kernel'] = (b['cycles:k'] - a['cycles:k']) / 20
        r['core_faults'] = (b['page-faults'] - a['page-faults']) / 20
    c3, c1 = calls(f'{res}/{c}/warm_strace_3.txt'), calls(f'{res}/{c}/warm_strace_k_1.txt')
    d = {k: (c3[k] - c1[k]) / 2 for k in c3 if c3[k] != c1[k]}
    r['calls'] = d
    r['calls_all'] = sum(d.values())
    names |= set(d)
    rows.append(r)
names = sorted(names)
keys = ['corpus', 'task_user', 'task_kernel', 'task_insn_user', 'task_insn_kernel', 'task_faults', 'core_user', 'core_kernel', 'core_faults', 'calls_all'] + names
with open(out, 'w') as f:
    f.write('\t'.join(keys) + '\n')
    for r in rows:
        f.write('\t'.join([r['corpus']] + [f"{r.get(k, float('nan')):.1f}" for k in keys[1:10]] + [f"{r['calls'].get(n, 0):g}" for n in names]) + '\n')
print('| a warm compile | ' + ' | '.join(r['corpus'] for r in rows) + ' |')
print('|---|' + '---:|' * len(rows))
def line(t, fn): print(f'| {t} | ' + ' | '.join(fn(r) for r in rows) + ' |')
line('user M cycles (task)', lambda r: f"{r['task_user'] / 1e6:.3f}")
line('kernel M cycles (task)', lambda r: f"{r['task_kernel'] / 1e6:.3f}")
line('user M cycles (whole core)', lambda r: f"{r['core_user'] / 1e6:.3f}" if 'core_user' in r else '')
line('kernel M cycles (whole core)', lambda r: f"{r['core_kernel'] / 1e6:.3f}" if 'core_kernel' in r else '')
line('page faults', lambda r: f"{r['task_faults']:.1f}")
line('system calls', lambda r: f"{r['calls_all']:g}")
for n in names: line(n, lambda r: f"{r['calls'].get(n, 0):g}")
