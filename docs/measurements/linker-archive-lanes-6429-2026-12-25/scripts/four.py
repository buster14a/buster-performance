# four.py FILE...: head / base of each round, the geometric mean over the four places of each, with a bootstrap interval; and by stage
import sys,re,statistics as st,math,random
gm=lambda v: math.exp(sum(map(math.log,v))/len(v))
for f in sys.argv[1:]:
    d={}; k=None
    for l in open(f):
        m=re.match(r"== (\S+) (\S+) (base|head)/p(\d)",l)
        if m: k=(m[1],m[2],m[3],m[4]); d[k]={}; continue
        m=re.match(r"link-foreign: ([\d.]+) ms on (\d+)",l)
        if m: d[k]["whole"]=float(m[1]); d[k]["lanes"]=int(m[2]); continue
        m=re.match(r"  (\S+)\s+([\d.]+) ms ?(.*)",l)
        if m:
            d[k][m[1]]=float(m[2]); w=m[3].split()
            for a,b in zip(w,w[1:]):
                if re.fullmatch(r"[\d.]+",b) and not re.fullmatch(r"[\d.]+",a): d[k][m[1]+"."+a]=float(b)
    rounds=sorted({(a,b) for a,b,_,_ in d}); print(f, len(d),"links, lanes",sorted({v.get("lanes") for v in d.values()}))
    keys=[x for x in next(iter(d.values())) if x!="lanes"]
    for what in keys:
        r=[]
        for h,n in rounds:
            try:
                a=[d[(h,n,"head",p)][what] for p in "0123"]; b=[d[(h,n,"base",p)][what] for p in "0123"]
                if min(a+b)>0: r.append(gm(a)/gm(b))
            except KeyError: pass
        med=lambda s:st.median(v[what] for q,v in d.items() if q[2]==s and what in v)
        if r and (what=="whole" or (abs(med("head")-med("base"))>0.002*st.median(v["whole"] for v in d.values()))):
            random.seed(1); b=sorted(st.median(random.choices(r,k=len(r))) for _ in range(4000))
            print(f"  {what:20} {len(r)} rounds {st.median(r):.4f} [{b[100]:.4f}, {b[3900]:.4f}]  base {med('base'):.1f} head {med('head'):.1f}", [round(x,3) for x in r] if len(r)<=9 else "")
            if what=="whole": print("     places, base",[round(st.median(v[what] for q,v in d.items() if q[2]=="base" and q[3]==p),1) for p in "0123"],"head",[round(st.median(v[what] for q,v in d.items() if q[2]=="head" and q[3]==p),1) for p in "0123"])
