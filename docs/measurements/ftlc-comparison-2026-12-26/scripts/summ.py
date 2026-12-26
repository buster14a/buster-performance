import sys, statistics as st
from collections import defaultdict
for path in sys.argv[1:]:
    d = defaultdict(list)
    for line in open(path):
        f = line.rstrip('\n').split('\t')
        if f[0] == 'round' or len(f) < 11: continue
        d[f[1]].append([float(x) for x in f[2:10]] + [int(f[10])])
    print(f"== {path.split('/')[-1]}")
    print(f"{'arm':18} {'n':>3} {'wall ms':>9} {'min':>9} {'cpu ms':>9} {'Mcyc:u':>9} {'Mcyc:k':>8} {'Minsn':>9} {'faults':>7} {'RSS MiB':>8} bad")
    for a, r in d.items():
        m = lambda i: st.median(x[i] for x in r)
        print(f"{a:18} {len(r):3d} {m(0)/1e6:9.3f} {min(x[0] for x in r)/1e6:9.3f} {st.median((x[1]+x[2]) for x in r)/1e6:9.3f} {m(3)/1e6:9.2f} {m(4)/1e6:8.2f} {m(5)/1e6:9.1f} {m(6):7.0f} {m(7)/1024:8.1f} {sum(1 for x in r if x[8])}")
