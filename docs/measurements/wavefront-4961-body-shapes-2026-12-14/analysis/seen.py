import sys, collections
rows = []
for line in open(sys.argv[1]):
    if line.startswith(' '): continue
    p = line.rstrip('\n').split(' ', 6)
    if len(p) < 7: continue
    rows.append((p[0], int(p[1]), int(p[2]), int(p[3]), int(p[4]), int(p[5]), p[6]))
tot = sum(r[1] for r in rows)
seen = set(); cnt = collections.Counter()
by = collections.defaultdict(lambda: [0, 0, 0, 0])  # units, cyc, seen_units, seen_cyc
bylen = collections.defaultdict(lambda: [0, 0])
for cls, cyc, n, nm, st, tk, s in rows:
    key = (s, st, tk if (st or cls in ('rbrace','else','case_default','break','continue')) else 0)
    a = by[cls]; a[0] += 1; a[1] += cyc
    if key in seen:
        a[2] += 1; a[3] += cyc
        b = bylen[min(n, 40) // 4]; b[1] += cyc
    else:
        seen.add(key)
    bylen[min(n, 40) // 4][0] += cyc
print("total %.2fM ticks; class-string key (kinds + storage/size class)" % (tot / 1e6))
memo_cls = ('expr_ident', 'if', 'while', 'return', 'unary_expr', 'decl_typedef', 'decl_kw', 'for', 'lparen')
ms = 0
for cls, a in sorted(by.items(), key=lambda kv: -kv[1][1]):
    print("%-13s units %6d cyc %6.3fM (%4.1f%%) seen units %5.1f%% seen cyc %6.3fM (%4.1f%% of class, %4.1f%% of body)" % (cls, a[0], a[1] / 1e6, 100 * a[1] / tot, 100 * a[2] / a[0], a[3] / 1e6, 100 * a[3] / a[1], 100 * a[3] / tot))
    if cls in memo_cls: ms += a[3]
print("seen cycles in non-trivial classes: %.3fM (%.1f%% of body)" % (ms / 1e6, 100 * ms / tot))
for k in sorted(bylen):
    b = bylen[k]
    print("  len %2d-%2d: cyc %6.3fM seen %5.1f%%" % (k * 4, k * 4 + 3, b[0] / 1e6, 100 * b[1] / max(b[0], 1)))
