import re,math,glob,os,collections,statistics as st
d='./raw/'
rows=collections.defaultdict(dict)
for f in glob.glob(d+'*.raw'):
    m=re.match(r'(.*)-(\d)\.raw',os.path.basename(f))
    r=collections.defaultdict(dict)
    for l in open(f):
        k=dict(x.split('=',1) for x in l.split()[1:] if '=' in x)
        if 'wall_ns' in k and 'run' in k:
            w=[int(x) for x in k['wall_ns'].split(',')]
            r[int(k['round'])][int(k['run'])]=st.mean(math.log(x) for x in w if x>0)
    out=[]
    for a in r.values():
        n=len(a)
        if n not in(4,16): continue
        p=n//4
        arm=[st.mean(a[i*p+j] for j in range(p)) for i in range(4)]
        out.append(((arm[1]+arm[3])/2-(arm[0]+arm[2])/2, ((arm[2]-arm[0])+(arm[3]-arm[1]))/2))
    if out:
        o=sorted(x[0] for x in out); t=len(o)//5; o=o[t:len(o)-t] or o
        rows[m[1]][int(m[2])]=(st.mean(o)*100,)
for n in sorted(rows):
    v=[rows[n][k][0] for k in sorted(rows[n])]
    print(f"{n:24s} mean {st.mean(v):+6.2f}  holds "+' '.join(f'{x:+.2f}' for x in v))
