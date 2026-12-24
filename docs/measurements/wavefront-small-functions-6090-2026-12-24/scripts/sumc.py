# sumc.py FILE...: medians of compile runs to the first arm, by file
import sys,statistics as st
from collections import defaultdict
for f in sys.argv[1:]:
    R=defaultdict(list); order=[]
    for l in open(f):
        v=l.split()
        if l.startswith('#') or len(v)<8 or v[1]=='0': continue
        if v[2]!='0': print('FAILED',l.strip())
        if v[0] not in order: order.append(v[0])
        R[v[0]].append((int(v[3])+int(v[4]),int(v[3]),int(v[4]),int(v[5])))
    order=sorted(order); base=next((a for a in ('z','m12','main') if a in R),order[0]); b=[st.median(x[k] for x in R[base]) for k in range(4)]
    print(f.split('/')[-1]); 
    for a in [base]+[x for x in order if x!=base]:
        m=[st.median(x[k] for x in R[a]) for k in range(4)]
        print(f'   {a:7}{m[0]/1e6:8.2f} M {m[0]/b[0]:.4f}  user {m[1]/1e6:7.2f} kernel {m[2]/1e6:6.2f}  instructions {m[3]/1e6:8.2f} M {m[3]/b[3]:.4f}  runs {len(R[a])}')
