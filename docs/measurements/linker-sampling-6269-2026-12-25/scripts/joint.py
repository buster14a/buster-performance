# whether rows that are timed in one hold lean together: the products of their ratios, each over its own error, for all pairs of rows of a hold
import re,glob,math,os,random
S='/tmp/claude-0/s/807251852245/scratchpad/'
def trimmed(v):
    s=sorted(v); n=len(s); c=n//5; k=s[c:n-c]; m=sum(k)/len(k); w=[min(max(x,s[c]),s[n-c-1]) for x in s]; a=sum(w)/n
    sd=math.sqrt(sum((x-a)**2 for x in w)/(n-1)); return m, sd*math.sqrt(n)/(n-2*c)
def cell(f):
    r={}
    for l in open(f):
        m=re.match(r'daemon round=(\d+) run=(\d+) .*wall_ns=([\d,]+)',l)
        if m:
            t=sorted(math.log(float(x)) for x in m[3].split(',')); r.setdefault(int(m[1]),{})[int(m[2])]=[sum(t[1:4])/3]; continue
        m=re.match(r'sample round=(\d+) run=(\d+) wall_ns=(\d+)',l)
        if m: r.setdefault(int(m[1]),{}).setdefault(int(m[2])//4,[]).append(math.log(float(m[3])))
    x=[]
    for v in r.values():
        if len(v)==4: a=[sum(v[i])/len(v[i]) for i in range(4)]; x.append((a[1]+a[3]-a[0]-a[2])/2)
    return trimmed(x)
holds=[]
for d,s in (('q4-equal-links','q4'),('q4-equal-relinks','q4'),('q5-equal-relinks','q5')):
    now=[]
    for l in open(d+'/run.log',errors='replace'):
        m=re.match(r'linker: (\S+) timed in',l)
        if m:
            f=S+'%s/%s/raw/%s.raw'%(s,d,m[1])
            if os.path.exists(f): a,b=cell(f); now.append((m[1],a/b,a))
        if l.startswith('linker: held'): 
            if now: holds.append((d,now))
            now=[]
pairs=[(x[1]*y[1]) for _,h in holds for i,x in enumerate(h) for y in h[i+1:]]
n=len(pairs); m=sum(pairs)/n; se=math.sqrt(sum((p-m)**2 for p in pairs)/(n-1)/n)
print("%d holds with %d cells, %d pairs of rows in one hold"%(len(holds),sum(len(h) for _,h in holds),n))
v=sum(x[1]**2 for _,h in holds for x in h)/sum(len(h) for _,h in holds)
print("correlation of two rows of a hold: %+.3f +- %.3f"%(m/v,se/v))
sums=[sum(x[1] for x in h)/math.sqrt(len(h)*v) for _,h in holds if len(h)>1]; print("a hold's rows together: squared sum over what independence gives %.2f, on %d holds"%(sum(s*s for s in sums)/len(sums),len(sums)))
