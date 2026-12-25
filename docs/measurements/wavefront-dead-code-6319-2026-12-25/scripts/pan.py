import re,collections,statistics as st,sys
for n in sys.argv[1:] or ('lua','sqlite'):
    v=collections.defaultdict(list); prev=None
    for l in open(n+'.raw'):
        if not l.startswith('sample'): continue
        lab=re.search(r'label=(\S+)',l)[1]; ns=int(re.search(r'wall_ns=(\d+)',l)[1]); c=re.search(r' copy=(\d+)',l)[1]
        key=(lab,c)
        if prev==key: v[key].append(ns)   # after itself
        prev=key
    arms=[]; 
    for (a,c) in v:
        if a not in arms: arms.append(a)
    m={a:st.mean(st.median(v[a,c]) for (b,c) in v if b==a) for a in arms}; sp={a:[st.median(v[a,c]) for (b,c) in v if b==a] for a in arms}
    b0=st.mean(m[a] for a in arms if a.startswith('base'))
    print(n,{a:round(len(v[a,'0'])) for a in arms[:1]})
    for a in sorted(arms): print(f'  {a:10} {m[a]/b0:.4f}  copies',' '.join('%.4f'%(x/b0) for x in sp[a]))
    print('  mean base %.4f new %.4f'%(1,st.mean(m[a] for a in arms if a.startswith('new'))/b0), ' best new / base.0 %.4f'%(min(m[a] for a in arms if a.startswith('new'))/m['base.0']))
