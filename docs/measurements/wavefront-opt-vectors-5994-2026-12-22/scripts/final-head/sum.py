import collections,statistics as st,sys
d=collections.defaultdict(list); h=collections.Counter()
for l in open(sys.argv[1]):
    f=l.split()
    if f[0]=='hash': h[(f[1],f[2],f[3])]+=1
    elif len(f)>=8 and f[2]=='0': d[(f[0],f[1])].append([int(x) for x in f[3:8]])
    else: print('BAD',l.strip())
for k,v in sorted(h.items()): print(*k,v)
for j in dict.fromkeys(k[0] for k in d):
    for i,n in enumerate(['cycles:u','instructions:u','branch-misses:u','cycles:k']):
        c={a:st.median(r[i] for r in v) for (jj,a),v in d.items() if jj==j}
        m={a:st.mean(v for k,v in c.items() if k.startswith(a)) for a in('base','head')}
        sp=max((max(v)-min(v))/min(v) for v in([c[k] for k in c if k.startswith(a)] for a in('base','head')))
        print(j,n,round(m['base']/1e6,3),round(m['head']/1e6,3),round(m['head']/m['base'],4),'copies differ %.2f%%'%(sp*100))
