import statistics as st,collections,sys
r=collections.defaultdict(list); H=set()
for l in open(sys.argv[1]):
    p=l.split()
    if len(p)==6: assert p[2]=='0',l; r[p[1]].append(tuple(map(int,p[3:])))
    elif 'rdi' in l: H.add(p[0])
b=[st.median(x[i] for x in r[sys.argv[2]]) for i in range(3)]
print('distinct outputs',len(H))
for k,v in r.items():
    m=[st.median(x[i] for x in v) for i in range(3)]
    print('%-18s n=%d cycles %.1fM %.4f insns %.1fM %.4f misp %.2fM range %.1f-%.1f'%(k,len(v),m[0]/1e6,m[0]/b[0],m[1]/1e6,m[1]/b[1],m[2]/1e6,min(x[0] for x in v)/1e6,max(x[0] for x in v)/1e6))
