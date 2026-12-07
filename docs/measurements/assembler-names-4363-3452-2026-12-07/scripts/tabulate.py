import sys,statistics as st,collections
g=collections.defaultdict(list)
for l in open(sys.argv[1]):
    x=l.split()
    if len(x)!=11: continue
    try: float(x[3])
    except ValueError: continue
    g[(x[1],int(x[2]),x[0])].append([float(v) for v in x[3:]])
a,b=sys.argv[2],sys.argv[3]
keys=sorted({(k[0],k[1]) for k in g},key=lambda k:(k[1]==0,k[0],k[1]))
print('| Input | Functions | Parse ms, main | Change | Change / main | Total ms, main | Change | Change / main |')
print('| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
for w,s in keys:
    pa=st.median(v[1] for v in g[(w,s,a)]); pb=st.median(v[1] for v in g[(w,s,b)])
    ta=st.median(v[6] for v in g[(w,s,a)]); tb=st.median(v[6] for v in g[(w,s,b)])
    print(f'| {w} | {s if s else "(input)"} | {pa:.3f} | {pb:.3f} | {pb/pa if pa else 0:.3f} | {ta:.3f} | {tb:.3f} | {tb/ta:.3f} |')
