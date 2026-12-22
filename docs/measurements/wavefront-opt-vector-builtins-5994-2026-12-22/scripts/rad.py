import collections,statistics as st,sys
d=collections.defaultdict(list)
for l in open(sys.argv[1]):
    f=l.split()
    if len(f)>=6 and f[0][:4] in('base','head') and f[1]=='0': d[f[0]].append([int(x) for x in f[2:6]])
    else: print(l.strip())
for k in sorted(d): print(k,len(d[k]),[round(st.median(c)/1e6,2) for c in zip(*d[k])])
for i,n in enumerate(['cycles:u','instructions:u','branch-misses:u','cycles:k']):
    m={a:st.mean(st.median(r[i] for r in v) for k,v in d.items() if k.startswith(a)) for a in('base','head')}
    print(n,round(m['base']/1e6,2),round(m['head']/1e6,2),round(m['head']/m['base'],4))
