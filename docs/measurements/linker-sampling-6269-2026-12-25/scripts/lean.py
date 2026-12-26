# whether the lean of the patched relinks is chance: labels of the two builds swapped at random for whole holds, for each kind of row
import re,glob,math,os,sys,random
Q='/tmp/claude-0/s/807251852245/scratchpad/'
def kind(n):
    e=n.split('-')
    return 'default' if 'default' in n else 'one' if '-one-' in n else 'patched' if e[0] in('text','fde','letter') else 'full'
def trimmed(v):
    s=sorted(v); c=len(s)//5; s=s[c:len(s)-c]; return sum(s)/len(s)
def holds(d):
    out={}
    for f in sorted(glob.glob(Q+d+'/raw/*.raw')):
        r={}
        for l in open(f):
            m=re.match(r'daemon round=(\d+) run=(\d+) .*wall_ns=([\d,]+)',l)
            if m:
                t=sorted(math.log(float(x)) for x in m[3].split(',')); r.setdefault(int(m[1]),{})[int(m[2])]=sum(t[1:4])/3
                continue
            m=re.match(r'sample round=(\d+) run=(\d+) wall_ns=(\d+)',l)
            if m: r.setdefault(int(m[1]),{}).setdefault(int(m[2])//4,[]).append(math.log(float(m[3])))
        x=[]
        for v in r.values():
            a=[v[i] if not isinstance(v.get(i),list) else sum(v[i])/len(v[i]) for i in range(4) if i in v]
            if len(a)==4: x.append((a[1]+a[3]-a[0]-a[2])/2)
        if x: out.setdefault(kind(os.path.basename(f)),[]).append((os.path.basename(f),trimmed(x)))
    return out
random.seed(6269)
for name,ds in (('fifth',['q5/q5-equal-relinks']),('fourth',['q4/q4-equal-links','q4/q4-equal-relinks']),('second',['q2/q2-equal-links','q2/q2-equal-relinks'])):
    all_={}
    for d in ds:
        for k,v in holds(d).items(): all_.setdefault(k,[]).extend(v)
    all_['relinks, both']=all_.get('patched',[])+all_.get('full',[])
    for k,v in sorted(all_.items()):
        x=[a for _,a in v]; m=sum(x)/len(x); n=20000
        more=sum(abs(sum(a if random.random()<.5 else -a for a in x)/len(x))>=abs(m) for _ in range(n))
        print("%-7s %-13s %3d holds, mean %+.3f%%, as far from 0 by swapping whole holds in %.2f%% of the cases"%(name,k,len(x),100*m,100*more/n))
