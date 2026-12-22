# waithist.py TOTALK PREFIX [top]: distribution of dispatch-to-completion waits of mispredicted branches, by site in the lowerer.
import glob,sys,collections,re
total=float(sys.argv[1]); pat=sys.argv[2]; top=int(sys.argv[3])
w=collections.defaultdict(list)
for f in glob.glob(pat+'*.miss'):
    for l in open(f):
        a,x,c=l.split(); w[int(a,16)].append(int(x))
lines={}
for f in glob.glob(pat+'*.lines'):
    cur=None
    for l in open(f):
        l=l.rstrip('\n')
        if l.startswith('0x'): cur=int(l,16); lines[cur]=[]
        elif cur is not None: lines[cur].append(l)
n=sum(len(v) for v in w.values()); sc=total/n
fb=[]; other=[]
for a,v in w.items():
    s=lines.get(a,[])
    if len(s)>1 and 'c_wavefront_lower.c' in s[-1]: fb+=v
    else: other+=v
def d(v):
    v=sorted(v); q=lambda p: v[min(len(v)-1,int(p*len(v)))]
    return 'n %5d mean %5.1f  p10 %2d p25 %2d p50 %2d p75 %2d p90 %3d'%(len(v),sum(v)/len(v),q(.1),q(.25),q(.5),q(.75),q(.9))
print('lowerer',d(fb)); print('rest   ',d(other))
h=collections.Counter(min(x,40) for x in fb); print('lowerer histogram (wait:%):',' '.join('%d:%.1f'%(k,100*h[k]/len(fb)) for k in sorted(h)))
k=0
for a,v in sorted(w.items(),key=lambda x:-len(x[1])):
    s=lines.get(a,[])
    if len(s)<2 or 'c_wavefront_lower.c' not in s[-1]: continue
    loc=re.sub(r' \(discriminator.*','',s[1].split('/')[-1]).replace('c_wavefront_','').replace('.c','')
    print('%x %5.1f K  %s  %s %s'%(a,len(v)*sc,d(v),s[-2],loc)); k+=1
    if k>=top: break
