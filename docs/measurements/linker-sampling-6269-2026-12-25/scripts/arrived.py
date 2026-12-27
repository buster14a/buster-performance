# how much of a planted delay arrives in the qualification's own samples: the head's time less the base's, in ns, over what was planted
import re,glob,math
S='/tmp/claude-0/s/807251852245/scratchpad/q6/'
P={'q6-synth_g-15':405000,'q6-synth_g-20':540000,'q6-letter-15':4600,'q6-letter-20':6200,'q6-lettercpp-15':4900,'q6-lettercpp-20':6600,'q6-shared-15':140000,'q6-shared-20':240000}
def trimmed(v):
    s=sorted(v); n=len(s); c=n//5; return sum(s[c:n-c])/(n-2*c)
for d,ns in P.items():
    holds=[]; base=[]
    for f in sorted(glob.glob(S+d+'/raw/*.raw')):
        r={}
        for l in open(f):
            m=re.match(r'daemon round=(\d+) run=(\d+) .*wall_ns=([\d,]+)',l)
            if m: t=sorted(float(x) for x in m[3].split(',')); r.setdefault(int(m[1]),{})[int(m[2])]=[sum(t[1:4])/3]; continue
            m=re.match(r'sample round=(\d+) run=(\d+) wall_ns=(\d+)',l)
            if m: r.setdefault(int(m[1]),{}).setdefault(int(m[2])//4,[]).append(float(m[3]))
        x=[]; b=[]
        for v in r.values():
            if len(v)==4: a=[sum(v[i])/len(v[i]) for i in range(4)]; x.append((a[1]+a[3]-a[0]-a[2])/2); b.append((a[0]+a[2])/2)
        holds.append(trimmed(x)); base.append(trimmed(b))
    n=len(holds); m=sum(holds)/n; se=math.sqrt(sum((h-m)**2 for h in holds)/(n-1)/n); B=sum(base)/n
    print("%-16s %d holds, base %9.1f us, planted %.2f%% of it, arrived %6.1f%% +- %.1f"%(d,n,B/1000,100*ns/B,100*m/ns,100*se/ns))
