import collections,statistics as st,sys
d=collections.defaultdict(list); out=collections.defaultdict(set)
for l in open(sys.argv[1]):
    f=l.split()
    if len(f)==7 and f[1]=='0': d[f[0]].append([int(x) for x in f[2:6]]); out[f[0][:2]].add(f[6])
    elif l.strip(): print('BAD',l.strip())
for k in range(4):
    r={a:[st.median(c) for c in zip(*d[f'k{k}-{a}'])] for a in('base','head','clang')}
    print(k,{a:(round(v[0]/1e6),round(v[1]/1e6)) for a,v in r.items()},'main/head %.2f head/clang %.2f'%(r['base'][0]/r['head'][0],r['head'][0]/r['clang'][0]),len(d[f'k{k}-head']),'outputs',len(out[f'k{k}']))
