import collections, sys, bisect
import steps
S = steps.load(sys.argv[1])
I = steps.intervals(S)
bodies = [x for x in I if x[0] == 'body']
groups = collections.defaultdict(list)
for x in bodies: groups[steps.key(S, x[1], x[2], 1)].append(x)
rel_off = [r[0] for r in S.relocs]; fix_off = [f[0] for f in S.fixups]
want = sys.argv[2:]
shown = 0
for k, g in sorted(groups.items(), key=lambda kv: -len(kv[1]) * (kv[1][0][2] - kv[1][0][1])):
    sh = steps.shape(S, g[0][1], g[0][2])
    if want and sh not in want: continue
    if g[0][4] == g[0][3]: continue
    print('== %s: %d instances' % (sh, len(g)))
    for kind, p0, p1, c0, c1, snap, mi in g[:5]:
        code = S.snap[snap:snap + (c1 - c0)]
        toks = []
        for i in range(p0, p1):
            if S.kinds[i] == S.IDENT:
                b = steps.binding(S, i)
                toks.append('%s{%s t%x d%d s%d}' % (S.idents[S.data[i]], steps.VALUE_KINDS[b[1]], b[0], b[5], b[6]))
            elif S.kinds[i] == S.INT: toks.append(str(S.data[i]))
            else: toks.append(S.names[S.kinds[i]])
        a = bisect.bisect_left(rel_off, c0); b2 = bisect.bisect_left(rel_off, c1)
        fa = bisect.bisect_left(fix_off, c0); fb = bisect.bisect_left(fix_off, c1)
        print('  cp %6d locals %d: %s | %s | relocs %s fixups %s' % (c0, S.marks[mi][2], code.hex(' '), ' '.join(toks), [(r[0] - c0, r[1], r[2], r[3]) for r in S.relocs[a:b2]], [(f[0] - c0, f[1]) for f in S.fixups[fa:fb]]))
    shown += 1
    if shown >= (len(want) or 14): break
