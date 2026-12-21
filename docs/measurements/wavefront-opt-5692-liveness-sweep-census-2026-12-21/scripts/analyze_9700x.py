#!/usr/bin/env python3
# buster#5692 on the 9700X: prices the census build's rdtsc split in core cycles against the uninstrumented build.
# Usage: analyze_9700x.py OUT_DIR   (tsc_hz.txt, tsc_C_runR.txt, perf_C_iN_runR.csv, plain_C_iN_runR.txt)
import sys, statistics as st
d = sys.argv[1]
hz = float(open(f'{d}/tsc_hz.txt').read().split()[1])
def perf(f):
    o = {}
    for l in open(f):
        t = l.split(',')
        if len(t) > 3 and not l.startswith('#'):
            o[t[2]] = float(t[0])
    return o
def ms(f):
    return float(open(f).readline().split('avg=')[1].split('ms')[0])
def census(f):
    fix, tsc, m = [], None, None
    for l in open(f):
        t = l.rstrip('\n').split('\t')
        if t[0] == 'CENSUS_TSC':
            tsc = dict(zip(t[1::2], map(int, t[2::2])))
        elif t[0] == 'CENSUS_FIX' and t[1] != 'routine':
            fix.append(dict(r=t[1], c=t[2], fix=int(t[3]), sw=int(t[4]), bs=int(t[5]), first=int(t[6]), tf=int(t[8]), tl=int(t[9])))
        elif l.startswith('[BENCH'):
            m = float(l.split('avg=')[1].split('ms')[0])
    return fix, tsc, m
print(f'tsc_hz {hz:.0f}')
for c in ('raddbg', 'sqlite3'):
    print(f'## {c}')
    cyc, mis, ins, ratio = [], [], [], []
    for r in (1, 2, 3):
        a, b = perf(f'{d}/perf_{c}_i20_run{r}.csv'), perf(f'{d}/perf_{c}_i40_run{r}.csv')
        k = (b['cycles:u'] - a['cycles:u']) / 20; cyc.append(k)
        mis.append((b['branch-misses:u'] - a['branch-misses:u']) / 20); ins.append((b['instructions:u'] - a['instructions:u']) / 20)
        # iterations 21..40 of the 40-iteration process: time = 40*avg40 - 20*avg20
        t = (40 * ms(f'{d}/plain_{c}_i40_run{r}.txt') - 20 * ms(f'{d}/plain_{c}_i20_run{r}.txt')) / 20 * 1e-3 * hz
        ratio.append(k / t)
        print(f'plain run {r}: K-LiveDCE {k/1e6:.2f} M cyc:u, {ins[-1]/1e6:.2f} M insns:u, {mis[-1]/1e3:.1f} K bmiss:u per iteration; {t/1e6:.2f} M ticks; {k/t:.4f} cycles per tick')
    K, q = st.median(cyc), st.median(ratio)
    print(f'plain median: {K/1e6:.2f} M cyc:u, {st.median(mis)/1e3:.1f} K bmiss:u, {q:.4f} cycles per tick')
    for r in (1, 2, 3):
        fix, tsc, m = census(f'{d}/tsc_{c}_run{r}.txt')
        it = 20.0
        live = [x for x in fix if x['r'] != 'le64_mark']
        t3 = (tsc['le64_incl'] + tsc['dataflow_incl'] + tsc['zmm']) / it * q
        rd = (tsc['rpo'] + tsc['loop_depth']) / it * q
        f_all = sum(x['tf'] for x in live) / it * q
        f_red = sum(x['tf'] for x in live if x['c'] == 'cyclic_reducible') / it * q
        l_red = sum(x['tl'] for x in live if x['c'] == 'cyclic_reducible') / it * q
        l_irr = sum(x['tl'] for x in live if x['c'] == 'cyclic_irreducible') / it * q
        nfix = sum(x['fix'] for x in live if x['c'] == 'cyclic_reducible') / it
        bs_l = sum(x['bs'] - x['first'] for x in live if x['c'] == 'cyclic_reducible') / it
        bs_f = sum(x['first'] for x in live if x['c'] == 'cyclic_reducible') / it
        print(f'census run {r}: kernel {m*1e-3*hz*q/1e6:.2f} M (instrumented); three routines {t3/1e6:.2f} M ({100*t3/K:.1f}% of plain); rpo+depth {rd/1e6:.2f} M ({100*rd/K:.1f}%); '
              f'first sweeps {f_all/1e6:.2f} M (cyclic reducible {f_red/1e6:.2f} M, {f_red/bs_f:.1f} cyc/block-sweep); later sweeps reducible {l_red/1e6:.2f} M = {100*l_red/K:.1f}% of plain kernel, '
              f'{100*l_red/t3:.1f}% of the routines, {l_red/bs_l:.1f} cyc/block-sweep, {nfix:.0f} fixpoints; later irreducible {l_irr/1e6:.2f} M')
        for x in live:
            if x['c'] == 'cyclic_reducible' and x['fix']:
                print(f"    {x['r']:14s} fixpoints {x['fix']/it:6.0f} first {x['tf']/it*q/1e6:6.3f} M later {x['tl']/it*q/1e6:6.3f} M  block-sweeps first {x['first']/it:8.0f} later {(x['bs']-x['first'])/it:8.0f}")
    print()
