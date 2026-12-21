#!/usr/bin/env python3
# Tabulates the census output of the counting build (buster#5692). Usage: analyze.py OUT_DIR TSC_HZ
import sys
d, hz = sys.argv[1], float(sys.argv[2])
REC = {'sqlite3': (14.48, 4.32), 'lvm': (0.47, None), 'raddbg': (51.60, None)}  # 9700X K-LiveDCE M cyc:u, three symbols
def load(f):
    cls, fix, tsc, ms = {}, [], None, None
    for l in open(f):
        t = l.rstrip('\n').split('\t')
        if t[0] == 'CENSUS_CLS' and t[1] != 'class':
            cls[t[1]] = list(map(int, t[2:]))
        elif t[0] == 'CENSUS_TSC':
            tsc = dict(zip(t[1::2], map(int, t[2::2])))
        elif t[0] == 'CENSUS_FIX' and t[1] != 'routine':
            fix.append(dict(r=t[1], c=t[2], fix=int(t[3]), sw=int(t[4]), bs=int(t[5]), first=int(t[6]), mx=int(t[7]),
                            tf=int(t[8]), tl=int(t[9]), hb=list(map(int, t[11].split(',')))))
        elif l.startswith('[BENCH'):
            ms = float(l.split('avg=')[1].split('ms')[0])
    return cls, fix, tsc, ms
for c in ('sqlite3', 'lvm', 'raddbg'):
    cls, fix, _, _ = load(f'{d}/count_{c}.txt')
    tb = sum(v[2] for v in cls.values()); ti = sum(v[4] for v in cls.values()); tf = sum(v[0] for v in cls.values())
    print(f'## {c}: {tf} functions, {tb} blocks, {ti} IR rows')
    for k, v in cls.items():
        print(f'class {k}: fns {v[0]} ({100*v[0]/tf:.1f}%), single-block {v[1]}, blocks {v[2]} ({100*v[2]/tb:.1f}%), rows {v[4]} ({100*v[4]/ti:.1f}%)'
              + (f', loops {v[7]}, contiguous in RPO {v[8]} ({100*v[8]/max(v[7],1):.1f}%), loop blocks {v[9]}, in contiguous loops {v[10]} ({100*v[10]/max(v[9],1):.1f}%)' if v[7] else ''))
    live = [x for x in fix if x['r'] != 'le64_mark' and x['fix']]
    for x in fix:
        if x['fix']:
            print(f"fix {x['r']:14s} {x['c']:18s} fixpoints {x['fix']:5d} sweeps {x['sw']:6d} mean {x['sw']/x['fix']:.2f} max {x['mx']:2d} block-sweeps {x['bs']:8d} first {x['first']:7d} beyond {x['bs']-x['first']:8d}")
    bs = sum(x['bs'] for x in live); first = sum(x['first'] for x in live)
    red = sum(x['bs'] - x['first'] for x in live if x['c'] == 'cyclic_reducible')
    irr = sum(x['bs'] - x['first'] for x in live if x['c'] == 'cyclic_irreducible')
    print(f'liveness block-sweeps {bs}, first {first}, beyond {bs-first} ({100*(bs-first)/bs:.1f}%): reducible {red} ({100*red/bs:.1f}%), irreducible {irr} ({100*irr/bs:.1f}%)')
    kl, three = REC[c]
    if three is not None:
        print(f"issue's proportional price: all beyond {three*(bs-first)/bs:.2f} M, reducible only {three*red/bs:.2f} M cyc:u")
    for r in (1, 2, 3):
        cls, fix, tsc, ms = load(f'{d}/tsc_{c}_run{r}.txt')
        it = 20.0
        k_ticks = ms * 1e-3 * hz
        t3 = (tsc['le64_incl'] + tsc['dataflow_incl'] + tsc['zmm']) / it
        rd = (tsc['rpo'] + tsc['loop_depth']) / it
        live = [x for x in fix if x['r'] != 'le64_mark']
        f_all = sum(x['tf'] for x in live) / it
        f_red = sum(x['tf'] for x in live if x['c'] == 'cyclic_reducible') / it
        l_red = sum(x['tl'] for x in live if x['c'] == 'cyclic_reducible') / it
        l_irr = sum(x['tl'] for x in live if x['c'] == 'cyclic_irreducible') / it
        s = (f'run {r}: K-LiveDCE {k_ticks/1e6:.2f} M ticks/iter; three routines {t3/1e6:.3f} M ({100*t3/k_ticks:.1f}%); rpo+depth {rd/1e6:.3f} M ({100*rd/k_ticks:.1f}%); '
             f'first sweeps {f_all/1e6:.3f} M (cyclic reducible {f_red/1e6:.3f}); later sweeps reducible {l_red/1e6:.3f} M = {100*l_red/t3:.1f}% of the routines, {100*l_red/k_ticks:.2f}% of the kernel; '
             f'later irreducible {l_irr/1e6:.3f} M; by kernel share on the 9700X: {kl*l_red/k_ticks:.2f} M cyc:u')
        if three is not None:
            s += f'; by routine share: {three*l_red/t3:.2f} M cyc:u'
        print(s)
    print()
