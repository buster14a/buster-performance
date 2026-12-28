import sys,collections,math,statistics as st
# arms.py FILE BASE: each arm over BASE: round ratios of the geometric means over places, trimmed by a fifth on each side
d=collections.defaultdict(lambda:collections.defaultdict(list)); sw=collections.defaultdict(list); pf=collections.defaultdict(list)
for l in open(sys.argv[1]):
    r,a,p,t,c,f=l.split(); d[int(r)][a].append(math.log(float(t))); sw[a].append(int(c)); pf[a].append(int(f))
def trim(x):
    x=sorted(x); k=len(x)//5; y=x[k:len(x)-k]; m=st.mean(y)
    w=[y[0]]*k+y+[y[-1]]*k; return m, st.stdev(w)/(0.6*len(x)**.5)
b=sys.argv[2]; full=[r for r in d.values() if len({len(v) for v in r.values()})==1 and len(r)==len(sw)]
print(len(full),"rounds")
for a in sw:
    m,s=trim([st.mean(r[a])-st.mean(r[b]) for r in full]) if a!=b else (0,0)
    print(f"{a:10} {math.exp(trim([st.mean(r[a]) for r in full])[0])/1000:8.3f} ms  {math.exp(m):.4f} ±{1.96*s:.4f}  switches {trim(sw[a])[0]:6.1f}  faults {trim(pf[a])[0]:8.0f}")
