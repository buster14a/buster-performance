import sys,statistics as st,collections
d=collections.defaultdict(list)
for l in open(sys.argv[1]):
    f=l.split()
    if f[0] in('run','miss'):
        assert f[4]=='0',l
        d[(f[0],f[1],f[2])].append([float(x) for x in f[5:]])
names={'run':['cycles:u','insns:u','bmiss:u','cycles:k','insns:k'],'miss':['L1I miss','opcache miss','L1D fills','cycles:u']}
arms=[]; [arms.append(k[2]) for k in d if k[2] not in arms]
for kind in('run','miss'):
    for c in sorted({k[1] for k in d}):
        for i,n in enumerate(names[kind]):
            if (kind,c,arms[0]) not in d: continue
            m=[st.median(r[i] for r in d[(kind,c,a)]) for a in arms]
            print(f'{c} {n:13}'+' '.join(f'{x/1e6:10.4f}' for x in m)+'  '+' '.join(f'{x/m[0]:.4f}' for x in m[1:]))
print(arms)
