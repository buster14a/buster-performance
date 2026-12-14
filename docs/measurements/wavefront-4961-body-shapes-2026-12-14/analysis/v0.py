import sys, re, collections
rows = []
for line in open(sys.argv[1]):
    if line.startswith(' '): continue
    p = line.rstrip('\n').split(' ', 6)
    if len(p) < 7: continue
    rows.append((p[0], int(p[1]), int(p[2]), int(p[3]), int(p[4]), int(p[5]), p[6]))
tot = sum(r[1] for r in rows)
L = r'[rRpsSP]'          # plain int32/int64/pointer locals
O = r'(?:[rRpsSPc]|k)'   # plain operand: local, enum constant or integer literal
M = L + r'>m'
V = r'(?:' + O + '|' + M + ')'
fams = collections.OrderedDict()
fams['a  X=O;'] = re.compile('^' + L + '=' + O + ';$')
fams['b  X>m=O;'] = re.compile('^' + M + '=' + O + ';$')
fams['c  X=Y>m;'] = re.compile('^' + L + '=' + M + ';$')
fams['c2 X>m=Y>m;'] = re.compile('^' + M + '=' + M + ';$')
fams['d  J V;'] = re.compile('^J' + V + '?;$')
fams['e  I(V){'] = re.compile(r'^[IW]\(!?' + V + r'\)\{?$')
fams['e2 I(V cmp V){'] = re.compile(r'^[IW]\(' + V + '[EL]' + V + r'\)\{?$')
fams['f  X=O op O;'] = re.compile('^' + L + r'=' + V + r'[+\-*&|^HEL]' + V + ';$')
fams['g  X@O; XD;'] = re.compile('^(?:' + L + '@' + O + '|' + L + 'D|D' + L + '|' + M + 'D|' + M + '@' + O + ');$')
fams['h  f(V,..);'] = re.compile(r'^f\((?:' + V + '(?:,' + V + r')*)?\);$')
fams['i  X=f(V,..);'] = re.compile('^(?:' + L + '|' + M + r')=f\((?:' + V + '(?:,' + V + r')*)?\);$')
fams['j  t*X=V;'] = re.compile(r'^(?:t|y+)\**[rRpsSP]=' + V + ';$')
fams['k  t*X=f(V..);'] = re.compile(r'^(?:t|y+)\**[rRpsSP]=f\((?:' + V + '(?:,' + V + r')*)?\);$')
agg = collections.OrderedDict((k, [0, 0, 0]) for k in fams)
for cls, cyc, n, nm, st, tk, s in rows:
    for k, rx in fams.items():
        if rx.match(s):
            a = agg[k]; a[0] += 1; a[1] += n; a[2] += cyc; break
c = [0, 0, 0]
for k, a in agg.items():
    print("%-16s units %6d toks %7d ticks %6.3fM (%4.1f%% of body) %5.1f ticks/unit" % (k, a[0], a[1], a[2] / 1e6, 100 * a[2] / tot, a[2] / max(a[0], 1)))
    for i in range(3): c[i] += a[i]
print("%-16s units %6d toks %7d ticks %6.3fM (%4.1f%% of body)" % ("ALL", c[0], c[1], c[2] / 1e6, 100 * c[2] / tot))
