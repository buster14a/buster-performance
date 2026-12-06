#!/usr/bin/env python3
# ibs.py SYMS.xz RAW.xz COMM REPS PERIOD: IBS fetch samples of the compiler's own code: how many fetches a compile makes,
# how they split by what they missed (the op cache, the instruction cache, the second-level cache), each kind's
# latency, and the sum by the part of the tape path. A sample stands for PERIOD fetches over REPS compiles.
import lzma, re, sys, collections
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from parts import part
syms = [l.split() for l in lzma.open(sys.argv[1], 'rt')]
raw = [l for l in lzma.open(sys.argv[2], 'rt') if l.startswith('MaxCnt')]
comm, reps, period = sys.argv[3], int(sys.argv[4]), int(sys.argv[5])
assert len(syms) == len(raw), (len(syms), len(raw))
scale = period / reps
kinds = collections.OrderedDict()
byp = {}
lat_hist = collections.Counter()
n = 0
for s, r in zip(syms, raw):
    if s[0] != comm or len(s[1]) > 12: continue
    f = dict(re.findall(r'(\w+)\s+(\d+)', r))
    lat = int(f['Lat']); oc = int(f['FetchOcMiss']); ic = int(f['IcMiss']); l2 = int(f.get('L2Miss', 0)); comp = int(f['Comp'])
    kind = ('op cache hit' if not oc else 'op cache miss, instruction cache hit' if not ic else 'op cache and instruction cache miss, L2 hit' if not l2 else 'op cache, instruction cache and L2 miss') + ('' if comp else ' (aborted)')
    k = kinds.setdefault(kind, [0, 0, collections.Counter()])
    k[0] += 1; k[1] += lat; k[2][min(lat, 40)] += 1
    sym = s[2].split('+')[0] if len(s) > 2 else '?'
    p = byp.setdefault(part(sym), [0, 0, 0, 0, 0])
    p[0] += 1; p[1] += lat; p[2] += oc; p[3] += (oc and ic); p[4] += lat if oc else 0
    n += 1
print('samples of the compiler: %d; fetches a compile: %.2f M; latency summed: %.2f M cycles a compile' % (n, n * scale / 1e6, sum(k[1] for k in kinds.values()) * scale / 1e6))
print('%-58s %9s %7s %9s %12s  %s' % ('kind of fetch', 'M/compile', 'share', 'mean lat', 'M cycles', 'latency: 0, 1-2, 3-5, 6-10, 11-20, 21-39, 40+ (% of the kind)'))
for kind, (c, l, h) in sorted(kinds.items(), key=lambda kv: -kv[1][0]):
    b = [h[0], sum(h[i] for i in (1, 2)), sum(h[i] for i in (3, 4, 5)), sum(h[i] for i in range(6, 11)), sum(h[i] for i in range(11, 21)), sum(h[i] for i in range(21, 40)), h[40]]
    print('%-58s %9.2f %6.1f%% %9.2f %12.2f  %s' % (kind, c * scale / 1e6, 100 * c / n, l / c, l * scale / 1e6, ' '.join('%4.1f' % (100 * x / c) for x in b)))
print()
print('%-46s %10s %10s %10s %12s %14s' % ('part', 'fetches M', 'oc miss M', 'ic miss M', 'latency M', 'of it oc-miss'))
for p, v in sorted(byp.items(), key=lambda kv: -kv[1][1]):
    print('%-46s %10.2f %10.2f %10.2f %12.2f %14.2f' % (p, v[0] * scale / 1e6, v[2] * scale / 1e6, v[3] * scale / 1e6, v[1] * scale / 1e6, v[4] * scale / 1e6))
