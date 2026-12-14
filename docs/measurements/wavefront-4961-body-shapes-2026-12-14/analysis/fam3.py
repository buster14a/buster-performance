import sys, re, collections
rows = []
for line in open(sys.argv[1]):
    p = line.rstrip('\n').split(' ', 6)
    if len(p) < 7 or line.startswith(' '): continue
    try: rows.append((p[0], int(p[1]), int(p[2]), int(p[3]), int(p[4]), int(p[5]), p[6]))
    except ValueError: pass
tot_c = sum(r[1] for r in rows); tot_t = sum(r[2] for r in rows); tot_u = len(rows)
LEAF = r'[rRpqsSPhckg]'
OPND = r'(?:' + LEAF + r'|k)'
BIN = r'[+\-*/&|^HEL]'
S = r'(?:' + OPND + r'|' + LEAF + r'[>.]m|' + OPND + BIN + OPND + r'|[!\-~*&]' + LEAF + r'|' + LEAF + r'D|D' + LEAF + r')'
ARGS = r'(?:' + S + r'(?:,' + S + r')*)?'
fams = collections.OrderedDict()
fams['assign_S3'] = re.compile(r'^' + LEAF + r'(?:>m)?[=@]' + S + r';$')
fams['incdec'] = re.compile(r'^(?:' + LEAF + r'D|D' + LEAF + r'|' + LEAF + r'>mD|D' + LEAF + r'>m);$')
fams['if_S3'] = re.compile(r'^[IW]\(' + S + r'\)\{?$')
fams['return_S3'] = re.compile(r'^J' + S + r'?;$')
fams['call_S3'] = re.compile(r'^f\(' + ARGS + r'\);$')
fams['assign_call_S3'] = re.compile(r'^' + LEAF + r'(?:>m)?=f\(' + ARGS + r'\);$')
fams['decl_init_S3'] = re.compile(r'^(?:t|y+)\**[a-zA-Z]=(?:' + S + r'|f\(' + ARGS + r'\));$')
fams['if_call_S3'] = re.compile(r'^[IW]\(!?f\(' + ARGS + r'\)\)\{?$')
fams['return_call_S3'] = re.compile(r'^Jf\(' + ARGS + r'\);$')
agg = collections.OrderedDict((k, [0, 0, 0]) for k in fams)
for cls, cyc, n, nm, st, tk, s in rows:
    for k, rx in fams.items():
        if rx.match(s):
            a = agg[k]; a[0] += 1; a[1] += n; a[2] += cyc; break
cov = [0, 0, 0]
print("units %d toks %d cycles %.2fM" % (tot_u, tot_t, tot_c / 1e6))
for k, a in agg.items():
    print("%-15s units %6d (%5.1f%%) toks %7d (%5.1f%%) cyc %7.3fM (%5.1f%%)" % (k, a[0], 100 * a[0] / tot_u, a[1], 100 * a[1] / tot_t, a[2] / 1e6, 100 * a[2] / tot_c))
    for i in range(3): cov[i] += a[i]
print("S3 COVERED      units %6d (%5.1f%%) toks %7d (%5.1f%%) cyc %7.3fM (%5.1f%%)" % (cov[0], 100 * cov[0] / tot_u, cov[1], 100 * cov[1] / tot_t, cov[2] / 1e6, 100 * cov[2] / tot_c))
