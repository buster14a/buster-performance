import statistics as st,collections
d=collections.defaultdict(list)
for l in open('counters-2.txt'):
    w=l.split()
    if len(w)==7: d[w[0],w[1]].append(list(map(int,w[3:])))
for k in('musl','ctest'):
    m=None
    for a in 'MHSCKN':
        r=d[k,a]
        if not r: continue
        v=[st.median(x[i] for x in r) for i in range(4)]+[st.median(x[0]+x[1] for x in r)]
        m=m or v
        print(k,a,len(r),'cyc:u %+.2f%% cyc:k %+.2f%% ins:u %+.2f%% ins:k %+.2f%% total %+.2f%%'%tuple(100*(x/y-1) for x,y in zip(v,m)),'abs %.2fM'%(v[4]/1e6),'ins:u %+.0fK ins:k %+.0fK'%((v[2]-m[2])/1e3,(v[3]-m[3])/1e3))
