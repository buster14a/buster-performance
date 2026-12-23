# stat.py RESULTS_DIR...: medians of each edit by main's daemon and this change's, and the paired difference and ratio with 95% intervals
import glob,os,random,statistics as st,sys
D={}
for r in sys.argv[1:]:
    for f in glob.glob(r+'/*.tsv'):
        k=os.path.basename(f)[:-4]; h={}
        for l in open(f): n,i,ms=l.split('\t'); h.setdefault(int(i),{})[n.rsplit('-',1)[1]]=float(ms)
        D.setdefault(k,[]).append([v for v in h.values() if len(v)==2])
rng=random.Random(6108); T={'synth_o':'512 C objects','buster_self':"buster's 45 objects",'synthcpp_g':'128 C++ objects, `-g`'}; E={'text':"a function's byte",'fde':'an unwind record','letter':'a letter of a string of its own','shared':'a letter of a string that another object has','constant':'a byte of a constant','grown':'a string that grows, `--incremental`'}
def boot(H,f):
    d=sorted(st.median([f(rng.choice(h)) for h in H for _ in h]) for _ in range(4000)); return st.median(f(x) for h in H for x in h),d[100],d[3899]
print('| Edit | Input | main, ms | here, ms | here - main, ms | here / main |\n| --- | --- | ---: | ---: | ---: | ---: |')
for e in E:
    for i in T:
        H=D.get(i+'-'+e)
        if H: print('| %s | %s | %.3f | %.3f | %+.3f [%+.3f, %+.3f] | %.2f [%.2f, %.2f] |'%((E[e],T[i],st.median(x['main'] for h in H for x in h),st.median(x['head'] for h in H for x in h))+boot(H,lambda x:x['head']-x['main'])+boot(H,lambda x:x['head']/x['main'])))
