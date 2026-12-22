#!/usr/bin/env python3
# rawsum.py FILE...: after-itself means of copy medians, ratio head/main and main's spread, from wf_bench --pair --copies raw files.
import sys,re,statistics as st,collections
for f in sys.argv[1:]:
    d=collections.defaultdict(list)
    for l in open(f):
        m=re.match(r'sample round=(\d+) .*label=(\S+) .*state=self wall_ns=(\d+).*copy=(\d+) prev',l)
        if m and int(m.group(1))>0: d[(m.group(2),int(m.group(4)))].append(int(m.group(3)))
    arms=[]; 
    for k in d:
        if k[0] not in arms: arms.append(k[0])
    med={a:[st.median(v)/1e6 for k,v in sorted(d.items()) if k[0]==a] for a in arms}
    b=st.mean(med[arms[0]])
    print('%-34s %s'%(f.split('/')[-1],'  '.join('%s %.3f ms (x%.4f, spread %.2f%%)'%(a,st.mean(med[a]),st.mean(med[a])/b,100*(max(med[a])/min(med[a])-1)) for a in arms)))
