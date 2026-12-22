# cost.py RESULTS HOLD...: --merge-strings' cost by this branch and by main, ms over the default options, and of its phase alone;
# medians at four code offsets, averaged, 95% from resampling the rounds
import sys,random,collections,statistics as st,os
random.seed(5899); P=('16','32','48','64')
for l in ('1t','mt'):
    D=collections.defaultdict(lambda: collections.defaultdict(dict)); 
    for h in sys.argv[2:]:
        for x in open(os.path.join(sys.argv[1],h,l+'.raw.tsv')):
            c,r,k,v=x.rstrip('\n').split('\t')
            if k in ('wall','merge-strings'): D[k][c][h,int(r)]=float(v)
    for k in ('wall','merge-strings'):
        ks=sorted(set.intersection(*(set(v) for v in D[k].values()))); n=len(ks); med=lambda c,s:st.median([D[k][c][ks[j]] for j in s])
        f={'step 3 in all: (mhead-head)-(mbase-base)':lambda s:sum(med('mhead-'+p,s)-med('head-'+p,s)-med('mbase-'+p,s)+med('base-'+p,s) for p in P)/4,'mhead-mbase':lambda s:sum(med('mhead-'+p,s)-med('mbase-'+p,s) for p in P)/4,'head-base':lambda s:sum(med('head-'+p,s)-med('base-'+p,s) for p in P)/4} if k=='wall' else {'mhead-mbase':lambda s:sum(med('mhead-'+p,s)-med('mbase-'+p,s) for p in P)/4,'mbase':lambda s:sum(med('mbase-'+p,s) for p in P)/4}
        for name,g in f.items():
            v=sorted(g([random.randrange(n) for _ in range(n)]) for _ in range(1000)); print(l,k,name,'%+.3f ms [%+.3f, %+.3f]'%(g(range(n)),v[25],v[974]),'n=%d'%n)
