#!/bin/bash
# sw.sh SWEEPDIR...: the ratios of the finished placements
for d in "$@"; do tailscale ssh david@benchpress "cat ~/buster-fast-bench/$d/run.log" < /dev/null 2>/dev/null > /tmp/sw1.txt; python3 - "$d" <<'PY'
import re,collections,sys
T=collections.OrderedDict(); cur=None
for l in open('/tmp/sw1.txt'):
    m=re.match(r'sweep: (p\d+)-(\S+)',l)
    if m: cur=(m.group(2),m.group(1)); continue
    m=re.match(r'\s+(head|head-again)\s+after itself mean.*to main: after itself ([\d.]+), after other ([\d.]+)',l)
    if m and cur: T.setdefault(cur[0],collections.OrderedDict()).setdefault(cur[1],[]).append((float(m.group(2)),float(m.group(3))))
print(sys.argv[1])
for u,v in T.items():
    a=[sum(x[0] for x in w)/len(w) for w in v.values()]; o=[sum(x[1] for x in w)/len(w) for w in v.values()]
    print(f'  {u:9} mean {sum(a)/len(a):.4f} worst {max(max(x[0] for x in w) for w in v.values()):.4f} after other {sum(o)/len(o):.4f} |',' '.join(p+':'+'/'.join('%.4f'%x[0] for x in w) for p,w in v.items()))
PY
done
