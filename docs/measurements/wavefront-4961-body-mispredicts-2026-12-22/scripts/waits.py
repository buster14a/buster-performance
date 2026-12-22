# waits.py TOTALK GLOB [top] [function]: per site, K misses a compile, mean dispatch-to-completion wait, and K cycles above a 6-cycle wait.
import glob,sys,collections,re
total=float(sys.argv[1]); pat=sys.argv[2]; top=int(sys.argv[3]) if len(sys.argv)>3 else 40; only=sys.argv[4] if len(sys.argv)>4 else ''
rows={}; lines={}
for f in glob.glob(pat+'*.txt'):
    for l in open(f):
        a,o,b,t,m,lat=l.split(); r=rows.setdefault(int(a,16),[0,0,0,0,0])
        for i,v in enumerate((o,b,t,m,lat)): r[i]+=int(v)
for f in glob.glob(pat+'*.lines'):
    cur=None
    for l in open(f):
        l=l.rstrip('\n')
        if l.startswith('0x'): cur=int(l,16); lines[cur]=[]
        elif cur is not None: lines[cur].append(l)
def info(a):
    v=lines.get(a,[])
    if len(v)<2: return ('?','?','?')
    loc=re.sub(r' \(discriminator.*','',v[1].split('/')[-1]).replace('c_wavefront_','').replace('.c','')
    return (v[-2],v[0],loc)
M=sum(r[3] for r in rows.values()); sc=total/M
fn=collections.defaultdict(lambda:[0,0.0,0])
for a,r in rows.items():
    if r[3]:
        o=info(a)[0]; fn[o][0]+=r[3]; fn[o][1]+=r[4]; fn[o][2]+=1
print('samples %d, %.1f K misses, wait mean %.1f, K cycles above 6: %.0f'%(M,total,sum(r[4] for r in rows.values())/M,sc*sum(max(0,r[4]-6*r[3]) for r in rows.values())))
if not only:
    print('-- function: K misses, mean wait, K cycles above 6, sites')
    for n,v in sorted(fn.items(),key=lambda x:-(x[1][1]-6*x[1][0]))[:26]: print('%-40s %6.1f %6.1f %7.0f %5d'%(n,v[0]*sc,v[1]/v[0],(v[1]-6*v[0])*sc,v[2]))
print('-- site: K misses, rate, K runs, wait, K cycles above 6, function > inlined, line')
k=0
for a,r in sorted(rows.items(),key=lambda x:-(x[1][4]-6*x[1][3])):
    if r[3]==0: continue
    o,i,l=info(a)
    if only and o!=only: continue
    print('%x %6.2f %5.1f%% %7.1f %5.1f %6.0f  %s > %s %s'%(a,r[3]*sc,100*r[3]/max(1,r[1]),r[1]*sc,r[4]/r[3],(r[4]-6*r[3])*sc,o,i if i!=o else '',l)); k+=1
    if k>=top: break
