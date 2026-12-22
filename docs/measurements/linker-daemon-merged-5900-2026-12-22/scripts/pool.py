# pool.py DIR...: the daemon's edits over their repeats (fresh daemons each), by input and edit: medians in ms, and the
# branch's both options against its default ones, and its default ones against main's, 95% by resampling repeats' rounds
import sys,os,re,collections,statistics as st,random
random.seed(5900); D=collections.defaultdict(lambda: collections.defaultdict(dict)); worst=[]
for d in sys.argv[1:]:
    for f in sorted(os.listdir(d)):
        m=re.match(r'(.*)-(\d+)\.tsv',f)
        if m:
            for l in open(d+'/'+f): a,r,v=l.split('\t'); e,arm=a.split('-',1); D[m[1],e][arm][d,int(m[2]),int(r)]=float(v)
print('| Input | Edit | main, default | here, default | here, both | both / default (limit 1.1) | both - default, ms | here / main |')
for (i,e),A in D.items():
    k=sorted(A['head-both']); n=len(k); al=range(n); med=lambda a,s:st.median([A[a][k[j]] for j in s])
    def ci(f,p): v=sorted(f([random.randrange(n) for _ in al]) for _ in range(1500)); return (p+' ['+p+', '+p+']')%(f(al),v[37],v[1462])
    print('| %s | %s | %.3f | %.3f | %.3f | %s | %s | %s | n=%d'%(i,e,med('base-default',al),med('head-default',al),med('head-both',al),ci(lambda s:med('head-both',s)/med('head-default',s),'%.3f'),ci(lambda s:med('head-both',s)-med('head-default',s),'%+.3f'),ci(lambda s:med('head-default',s)/med('base-default',s),'%.3f'),n))
