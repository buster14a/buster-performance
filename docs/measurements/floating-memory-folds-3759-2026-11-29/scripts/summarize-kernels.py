#!/usr/bin/env python3
# summarize-kernels.py RESULTS...: per target and kernel, each build's median ns per element over its rounds at each
# placement, head/base ratios per placement (plain and +unroll), cycles and instructions per element from the round-1
# perf runs (pad 0), and every build's digest against clang's.
import sys, statistics, collections
t = collections.defaultdict(list)
perf = {}
digest = {}
bad = []
for path in sys.argv[1:]:
    for line in open(path):
        f = line.split()
        if not f:
            continue
        if f[0] == 'perf':
            _, march, name, pad, k, _, c1, i1, reps, cn, iN, _, s1, sn = f
            if s1 != '0' or sn != '0':
                bad.append(line.strip())
            perf[(march, name, pad, k)] = (int(c1), int(i1), int(reps), int(cn), int(iN))
            continue
        march, name, pad, rnd, k, elements, reps, seconds, ns, dig = f[:10]
        if f[-1] != '0':
            bad.append(line.strip())
        t[(march, k, name, pad)].append(float(ns))
        digest.setdefault((march, k), {}).setdefault(name, set()).add(dig)
        perf.setdefault(('elements', k), int(elements))
marches = sorted({m for m, _, _, _ in t})
pads = ['pad0', 'pad16', 'pad32', 'pad48']
for march in marches:
    kernels = sorted({k for m, k, _, _ in t if m == march})
    print(f'== {march}: median ns/element over rounds; head/base per placement (min..max); cycles/element at pad 0')
    print(f'{"kernel":15} {"clang":>7} {"base":>7} {"head":>7} {"h/b":>13} {"base+u":>7} {"head+u":>7} {"h/b +unroll":>13}  cyc/el clang base head base+u head+u')
    for k in kernels:
        def med(name, pad):
            v = t.get((march, k, name, pad))
            return statistics.median(v) if v else float('nan')
        present = [p for p in pads if (march, k, 'head', p) in t and (march, k, 'base', p) in t]
        def over(name):
            return statistics.median([med(name, p) for p in present])
        def ratios(a, b):
            r = [med(b, p) / med(a, p) for p in present if (march, k, a, p) in t and (march, k, b, p) in t]
            return f'{min(r):.3f}..{max(r):.3f}' if r else '-'
        def cyc(name):
            p = perf.get((march, name, 'pad0', k))
            if not p:
                return '   -  '
            c1, i1, reps, cn, iN = p
            return f'{(cn - c1) / ((reps - 1) * perf[("elements", k)]):6.3f}'
        print(f'{k:15} {over("clang"):7.4f} {over("base"):7.4f} {over("head"):7.4f} {ratios("base","head"):>13} {over("base-unroll"):7.4f} {over("head-unroll"):7.4f} {ratios("base-unroll","head-unroll"):>13}  {cyc("clang")} {cyc("base")} {cyc("head")} {cyc("base-unroll")} {cyc("head-unroll")}')
        d = digest[(march, k)]
        ref = d.get('clang', set())
        for name, s in d.items():
            if s != ref or len(s) != 1:
                bad.append(f'digest {march} {k} {name} {s} vs clang {ref}')
print(f'{len(bad)} failed runs or digest mismatches')
for b in bad[:20]:
    print('  ' + b)
