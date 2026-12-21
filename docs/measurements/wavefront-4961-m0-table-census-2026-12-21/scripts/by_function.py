# by_function.py MAP SAMPLES[,SAMPLES...] PERIOD RUNS: loads served from L3 and from memory, by table class and function (thousands a compile).
import sys, collections
import attribute as A
tabs, sized, counts, maps, runs, ptr = A.load(sys.argv[1])
at = A.Attr(tabs, sized, counts, maps, ptr)
scale = int(sys.argv[3]) / int(sys.argv[4]) / 1000.0
t = collections.defaultdict(lambda: [0.0, 0.0])
for path in sys.argv[2].split(','):
    for l in (A.zstd_text(path) if path.endswith('.zst') else open(path).read()).split('\n'):
        f = l.split()
        if len(f) < 5 or f[4].startswith('wf_m0'): continue
        ds = int(f[1], 16); lvl = (ds >> 5) & 0x3fff
        if not (ds & 0x1f) & 2: continue
        if lvl & 0x40: t[(A.cls(at.name(int(f[0], 16))), f[4])][0] += scale
        elif lvl & 0x780: t[(A.cls(at.name(int(f[0], 16))), f[4])][1] += scale
by_c = collections.defaultdict(list)
for (c, fn), v in t.items(): by_c[c].append((v[0] + v[1], fn, v))
for c, rows in sorted(by_c.items(), key=lambda kv: -sum(r[0] for r in kv[1]))[:6]:
    print(f'{c}: from L3 {sum(r[2][0] for r in rows):.1f} K, from memory {sum(r[2][1] for r in rows):.1f} K')
    for tot, fn, v in sorted(rows, reverse=True)[:7]: print(f'    {fn[:44]:45s}{v[0]:8.1f} {v[1]:8.1f}')
