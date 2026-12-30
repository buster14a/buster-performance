# pairs.py DIR: each figure of the two benchmarks, 4b's build over main's: the median over the rounds of (two of 4b)/(two of main), and main's own noise
import re,sys,glob,os,statistics as st
d=sys.argv[1]; runs={}
for f in glob.glob(d+'/*.*.*.src*'):
    n,i,k,w=os.path.basename(f).split('.'); runs[(n,int(i),int(k))]=open(f).read()
def foreign(t):
    out={}; prog=kind=''
    for l in t.split('\n'):
        m=re.match(r'^(\d+) workers',l)
        if m: prog=m.group(1)
        m=re.match(r'^ (\w+):$',l)
        if m: kind=m.group(1)
        m=re.match(r'^\s+vector\s+1 lane\s+([\d.]+) us: (.*)$',l)
        if m:
            out[(prog,kind,'whole')]=float(m.group(1))
            p=m.group(2).split()
            for a,b in zip(p[::2],p[1::2]):
                if float(b)>=20: out[(prog,kind,a)]=float(b)
    return out
def floors(t):
    out={}
    for l in t.split('\n'):
        nums=re.findall(r'(?<![\w.])(\d+\.\d+)(?![\w.])',l)
        key=re.sub(r'\d+\.\d+','#',l).strip()
        for j,x in enumerate(nums):
            if float(x)>0: out[(key[:90],j)]=float(x)
    return out
for n in sorted({k[0] for k in runs}):
    rounds=sorted({k[1] for k in runs if k[0]==n}); par=foreign if n=='foreign' else floors
    r={}; noise={}
    for i in rounds:
        v=[par(runs[(n,i,k)]) for k in (1,2,3,4)]
        for key in v[0]:
            if all(key in x for x in v):
                r.setdefault(key,[]).append((v[1][key]+v[2][key])/(v[0][key]+v[3][key])); noise.setdefault(key,[]).append(abs(v[0][key]-v[3][key])/((v[0][key]+v[3][key])/2))
    med={k:st.median(x) for k,x in r.items()}
    print(f"{n}: {len(med)} figures, {len(rounds)} rounds; mean ratio {st.mean(med.values()):.4f}, median {st.median(med.values()):.4f}; main against itself differs by {100*st.median([st.median(x) for x in noise.values()]):.2f}% in the median")
    rows=[k for k in med if k[-1]=='whole'] if n=='foreign' else sorted(med,key=lambda k:-abs(med[k]-1))[:4]
    for k in rows: print('  ',' '.join(map(str,k))[:100],f"{med[k]:.4f}  (rounds {' '.join('%.4f'%x for x in r[k])}; main's noise {100*st.median(noise[k]):.1f}%)")
