import sys, re, collections
fn = sys.argv[1]
rows = []
for line in open(fn):
    p = line.rstrip('\n').split(' ', 6)
    if len(p) < 7: continue
    rows.append((p[0], int(p[1]), int(p[2]), int(p[3]), int(p[4]), int(p[5]), p[6]))
tot_c = sum(r[1] for r in rows); tot_t = sum(r[2] for r in rows); tot_u = len(rows)
print("units %d toks %d cycles %.2fM" % (tot_u, tot_t, tot_c / 1e6))

LEAF = r'[rRpqsSPhckgATG]'
MEM = r'(?:[>.]m)'
IDX = r'(?:\[' + LEAF + MEM + r'*\])'
PRIM = r'[*&!\-~]*' + LEAF + r'(?:' + MEM + '|' + IDX + r')*D?'
PPRIM = r'(?:' + PRIM + r'|\(' + PRIM + r'\))'
BIN = r'[+\-*/&|^HEL]'
FLAT = PPRIM + r'(?:' + BIN + PPRIM + r')*'
CAST = r'(?:\((?:t|y+)\**\))'
ARG = r'(?:' + CAST + r'?' + FLAT + r'|"|z\((?:t|[a-zA-Z]|\*[a-zA-Z])\)|f)'
CALL = r'f\((?:' + ARG + r'(?:,' + ARG + r')*)?\)'
RHS = r'(?:' + CAST + r'?(?:' + FLAT + '|' + CALL + r'))'
LV = r'\*?' + LEAF + r'(?:' + MEM + '|' + IDX + r')*'
COND1 = r'(?:!?(?:' + FLAT + '|' + CALL + r'(?:' + BIN + PPRIM + r')?))'
COND = COND1 + r'(?:[NO]' + COND1 + r')*'
fams = collections.OrderedDict()
fams['trivial'] = re.compile(r'^(?:\}|\}Z\{|\}Z|Z\{|Z|;|\{|B;|C;|d\{|ju;|u:|Vk:|Vc:|v:|J;|\(y\)\(.*\);|\(\(y\)\(.*\)\);)$')
fams['assign_flat'] = re.compile(r'^' + LV + r'[=@]' + CAST + r'?' + FLAT + r';$')
fams['incdec'] = re.compile(r'^(?:D' + LV + '|' + LV + r'D);$')
fams['call_stmt'] = re.compile(r'^' + CALL + r';$')
fams['assign_call'] = re.compile(r'^' + LV + r'=' + CAST + r'?' + CALL + r';$')
fams['if_flat'] = re.compile(r'^[IW]\(' + FLAT + r'\)\{?$')
fams['if_cond'] = re.compile(r'^[IW]\(' + COND + r'\)\{?$')
fams['return'] = re.compile(r'^J' + RHS + r';$')
fams['return_paren'] = re.compile(r'^J\(' + RHS + r'\);$')
fams['decl_plain'] = re.compile(r'^(?:t|y+)\**[a-zA-Z](?:,\**[a-zA-Z])*;$')
fams['decl_init'] = re.compile(r'^(?:t|y+)\**[a-zA-Z]=' + RHS + r';$')
agg = collections.OrderedDict((k, [0, 0, 0]) for k in fams)
rest = collections.Counter(); rest_c = collections.Counter()
by_cls_rest = collections.Counter()
for cls, cyc, n, nm, st, tk, s in rows:
    hit = None
    for k, rx in fams.items():
        if rx.match(s):
            hit = k; break
    if hit:
        a = agg[hit]; a[0] += 1; a[1] += n; a[2] += cyc
    else:
        rest[s] += 1; rest_c[s] += cyc; by_cls_rest[cls] += cyc
cov = [0, 0, 0]
for k, a in agg.items():
    print("%-13s units %6d (%5.1f%%) toks %7d (%5.1f%%) cyc %7.3fM (%5.1f%%)" % (k, a[0], 100 * a[0] / tot_u, a[1], 100 * a[1] / tot_t, a[2] / 1e6, 100 * a[2] / tot_c))
    for i in range(3): cov[i] += a[i]
print("COVERED       units %6d (%5.1f%%) toks %7d (%5.1f%%) cyc %7.3fM (%5.1f%%)" % (cov[0], 100 * cov[0] / tot_u, cov[1], 100 * cov[1] / tot_t, cov[2] / 1e6, 100 * cov[2] / tot_c))
print("uncovered cycles by class:", ", ".join("%s %.2fM" % (k, v / 1e6) for k, v in by_cls_rest.most_common(12)))
print("top uncovered shapes by cycles:")
for s, c in rest_c.most_common(int(sys.argv[2]) if len(sys.argv) > 2 else 40):
    print("  %7.1fK x%-5d %s" % (c / 1e3, rest[s], s))
