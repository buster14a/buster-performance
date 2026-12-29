#!/bin/bash
# cntp.sh: the last count's result as ratios by pad, pN over bN
for i in $(seq 1 17); do o=$(tailscale ssh david@benchpress 'cd ~/buster-fast-bench/claude-6202-t4-prof; [ -f count.done ] && cat count.out' 2>/dev/null); [ -n "$o" ] && break; sleep 32; done
echo "$o" | python3 -c "
import sys,collections
d=collections.OrderedDict()
for l in sys.stdin:
    f=l.split()
    if len(f)==4: d.setdefault((f[0],f[2]),{})[f[1]]=float(f[3])
for k,v in d.items():
    r=[(int(a[1:]),v[a]/v['b'+a[1:]]) for a in v if a[0]=='p']; r.sort()
    print('%-8s %-24s mean %+.2f%%  '%(k[0],k[1],(sum(x for _,x in r)/len(r)-1)*100)+' '.join('%+.2f'%((x-1)*100) for _,x in r))
"
