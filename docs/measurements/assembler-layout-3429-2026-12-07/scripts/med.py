import sys,statistics as st,collections
g=collections.defaultdict(list)
for l in open(sys.argv[1]):
    x=l.split()
    if len(x)!=11: continue
    try: float(x[3])
    except ValueError: continue
    g[(x[1],int(x[2]),x[0])].append([float(v) for v in x[3:]])
names=sys.argv[2:]
keys=sorted({(k[0],k[1]) for k in g},key=lambda k:(k[1]==0,k[0],k[1]))
print('workload size | '+' | '.join(f'{n} layout total' for n in names)+' | ratios total vs '+names[0])
for w,s in keys:
    row=[];tot=[]
    for n in names:
        r=g[(w,s,n)]
        lay=st.median(v[3] for v in r); t=st.median(v[6] for v in r); tot.append(t)
        row.append(f'{lay:9.3f} {t:9.3f}')
    print(f'{w:20s} {s:5d} | '+' | '.join(row)+' | '+' '.join(f'{t/tot[0]:.3f}' for t in tot[1:]))
