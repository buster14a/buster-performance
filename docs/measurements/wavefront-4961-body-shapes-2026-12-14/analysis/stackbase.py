import sys, re, collections
rows = []
for line in open(sys.argv[1]):
    if line.startswith(' '): continue
    p = line.rstrip('\n').split(' ', 6)
    if len(p) < 7: continue
    rows.append((p[0], int(p[1]), int(p[2]), int(p[3]), int(p[4]), int(p[5]), p[6]))
tot = sum(r[1] for r in rows)
O = r'(?:[rRpsSPc]|k)'
fams = collections.OrderedDict()
fams['P>m = O ;        (stack base store)'] = re.compile(r'^P>m=' + O + ';$')
fams['p>m = O ;        (reg base store, lane C)'] = re.compile(r'^p>m=' + O + ';$')
fams['P>m = X>m ;'] = re.compile(r'^P>m=[pP]>m;$')
fams['p>m = X>m ;'] = re.compile(r'^p>m=[pP]>m;$')
fams['X = P>m ;'] = re.compile(r'^[rRpsSP]=P>m;$')
fams['X = p>m ;'] = re.compile(r'^[rRpsSP]=p>m;$')
fams['P>m @ O ; P>mD;'] = re.compile(r'^(?:P>m@' + O + '|P>mD|DP>m);$')
fams['p>m @ O ; p>mD;'] = re.compile(r'^(?:p>m@' + O + '|p>mD|Dp>m);$')
fams['if (!? P>m [cmp O])'] = re.compile(r'^[IW]\(!?P>m(?:[EL]' + O + r')?\)\{?$')
fams['if (!? p>m [cmp O])'] = re.compile(r'^[IW]\(!?p>m(?:[EL]' + O + r')?\)\{?$')
fams['if (P>m & k)'] = re.compile(r'^[IW]\(!?\(?P>m&k\)?(?:[EL]k)?\)\{?$')
fams['if (p>m & k)'] = re.compile(r'^[IW]\(!?\(?p>m&k\)?(?:[EL]k)?\)\{?$')
fams['T.m = O ; (struct local)'] = re.compile(r'^T\.m=' + O + ';$')
fams['*p = O ; *P = O ;'] = re.compile(r'^\*[pP]=' + O + ';$')
fams['return P>m ; / p>m'] = re.compile(r'^J[pP]>m;$')
fams['X>m>m... = O (2+ levels)'] = re.compile(r'^[pP](?:>m){2,3}=' + O + ';$')
fams['X = Y>m>m...'] = re.compile(r'^[rRpsSP]=[pP](?:>m){2,3};$')
agg = collections.OrderedDict((k, []) for k in fams)
for cls, cyc, n, nm, st, tk, s in rows:
    for k, rx in fams.items():
        if rx.match(s):
            agg[k].append(cyc); break
import statistics
for k, v in agg.items():
    if not v: continue
    print("%-42s units %5d ticks %6.1fK (%4.2f%% of body) mean %5.0f median %4.0f" % (k, len(v), sum(v) / 1e3, 100 * sum(v) / tot, sum(v) / len(v), statistics.median(v)))
