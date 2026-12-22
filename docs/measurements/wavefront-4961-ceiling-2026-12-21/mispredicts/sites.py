import glob,sys,collections,re
pat=sys.argv[1]; top=int(sys.argv[2]); total=float(sys.argv[3]); only=sys.argv[4] if len(sys.argv)>4 else ''
rows={}; lines={}
for f in glob.glob(pat):
    if f.endswith('.txt'):
        for l in open(f):
            a,o,b,t,m,lat=l.split(); r=rows.setdefault(int(a,16),[0,0,0,0,0]); 
            for i,v in enumerate((o,b,t,m,lat)): r[i]+=int(v)
    if f.endswith('.lines'):
        cur=None
        for l in open(f):
            l=l.rstrip('\n')
            if l.startswith('0x'): cur=int(l,16); lines[cur]=[]
            elif cur is not None: lines[cur].append(l)
def info(a):
    v=lines.get(a,[]); 
    if len(v)<2: return ('?','?','?')
    loc=re.sub(r' \(discriminator.*','',v[1].split('/')[-1]).replace('c_wavefront_','').replace('.c','')
    return (v[-2],v[0],loc)
M=sum(r[3] for r in rows.values()); sc=total/M
print('misp samples',M,'scale',round(sc,2))
fn=collections.Counter(); byl=collections.defaultdict(lambda:[0,0,0]); 
for a,r in rows.items():
    if r[3]:
        o,i,l=info(a); fn[o]+=r[3]; k=(o,i,l); byl[k][0]+=r[3]; byl[k][1]+=r[1]; byl[k][2]+=1
if not only:
    print('-- by function (K misses a compile)'); 
    for n,v in fn.most_common(24): print('%-38s %6.1f'%(n,v*sc))
print('-- by address: K misses, rate, K executions, resolve latency, function > inlined, line')
k=0
for a,r in sorted(rows.items(),key=lambda x:-x[1][3]):
    o,i,l=info(a)
    if only and o!=only: continue
    print('%x %6.2f %5.1f%% %7.1f %5.1f  %s > %s %s'%(a,r[3]*sc,100*r[3]/max(1,r[1]),r[1]*sc,r[4]/max(1,r[3]),o,i if i!=o else '',l)); k+=1
    if k>=top: break
tot=0; acc=[]
for a,r in sorted(rows.items(),key=lambda x:-x[1][3]): tot+=r[3]; acc.append(tot)
print('branches holding 25/50/75/90%% of misses: %s'%[next(i+1 for i,x in enumerate(acc) if x>=p*M) for p in (.25,.5,.75,.9)])
