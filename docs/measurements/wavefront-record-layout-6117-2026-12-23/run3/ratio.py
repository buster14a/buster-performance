import re,statistics as st,sys,glob
print('| Corpus | Pad | base | head | base again | head to base again | base copies spread |\n|---|---|---:|---:|---:|---:|---:|')
for l in ['sqlite','shell','lua','musl']:
    hs=[];bs=[];xs=[]
    for n in [0,528,1056,1584,2112,2640,3168,3696]:
        d={}
        for line in open(f'raw/{sys.argv[1]}-{l}-p{n}.raw'):
            if line.startswith(('first','warmup')): continue
            f=dict(re.findall(r'(\w+)=(\S+)',line))
            if f.get('state')!='self': continue
            d.setdefault(f['label'],{}).setdefault(f['copy'],[]).append(int(f['wall_ns']))
        m={a:[st.median(v) for v in c.values()] for a,c in d.items()}
        mean={a:st.mean(v) for a,v in m.items()}
        h=mean['head']/mean['base'];b=mean['base-again']/mean['base'];hs.append(h);bs.append(b);x=mean['head']/mean['base-again'];xs.append(x)
        print(f"| {l} | p{n} | {mean['base']/1e6:.3f} ms | {h:.4f} | {b:.4f} | {x:.4f} | {100*(max(m['base'])/min(m['base'])-1):.2f}% |")
    print(f"| {l} | mean | | {st.mean(hs):.4f} | {st.mean(bs):.4f} | {st.mean(xs):.4f} | |")
