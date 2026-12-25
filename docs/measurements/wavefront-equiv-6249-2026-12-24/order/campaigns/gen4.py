# gen4.py: gen3's functions, half of which have a twist in our code: a write left out that another one to the same place follows, or
# another value written there first. Whether that is right depends on what is read in between, which only a run shows (harm6.py).
import random,re
from gen3 import *
import gen3
LV=re.compile(r"^(n0|n1|m1|bf\.a|p->a|\*z|t\[[^\]]*\]|\*v\d+|v\d+->\w+) = ")
def emit2(v,orders,r,chosen):
    out=[]; o=orders[id(v)]
    for i in o:
        t,_,k,arms=v.steps[i]
        if arms: t=t+" "+" ".join((f"if {c} {{ " if c!="else" else "else { ")+emit2(q,orders,r,chosen)+f" {end} }}" for c,q,end in arms)
        out.append(t)
    if chosen[0] is v:
        w=[(a,LV.match(v.steps[i][0]).group(1)) for a,i in enumerate(o) if v.steps[i][2]=="w" and LV.match(v.steps[i][0])]
        pairs=[(a,b) for n,(a,x) in enumerate(w) for b,y in w[n+1:] if x==y]
        def known(t,at):  # whether what T uses is there at AT
            have=set()
            for a in range(at): have|=gen3.defs(v.steps[o[a]])
            return set(VAR.findall(t))<=have
        if pairs and chosen[1] in("left","early"):
            a,b=r.choice(pairs)
            if chosen[1]=="early" and known(out[b],a): out[a]=out[b]; out[b]=""; chosen[2]="early"
            else: out[a]=""; chosen[2]="left"
        elif w and chosen[1]=="late":
            b,x=r.choice(w); c=r.randint(b+1,min(len(out),b+5)); t=out[b]; out[b]=f"{x} = 77;"; out.insert(c,t); chosen[2]="late"
        elif w:
            b,x=r.choice(w); lo=0
            for a in range(b):
                if set(VAR.findall(x))&gen3.defs(v.steps[o[a]]): lo=a+1
            a=r.randint(max(lo,b-4),b); out.insert(a,f"{x} = 77;"); chosen[2]="first"
    return " ".join(out)
MEET=("*z","p->a","*p->w","gp->a","p->q->b","g1","t[2]","gp->q->b")
def make(seed,count):
    r=random.Random(seed*104729+7); few=r.sample([q for q in READS if q[0] in MEET],3); fa=HEAD+BODIES; fb=HEAD; want={}; fs={}; done=0
    while done<count:
        l=L(); l.r=r; g=G(r,few); v=Level(); T=[]; after=E; loop=r.random()<.08
        for _ in range(r.choice([1,2,2,3,4])): 
            if r.random()<.5: x=r.choice(["p->a","*z","t[2]"]); t=f"{x} = {r.randint(1,9)}u;"; after=after|{v.add(t,after,"w")}; T.append(t)
            t,al=statement(g,l,v,after,r.randint(1,2)); T.append(t); after=after|al
        lv=list(every(v)); orders={id(q): moves(r,q,list(range(len(q.steps))),r.choice([0,1,2,4]),False) for q in lv}
        cand=[q for q in lv if any(s[2]=="w" and LV.match(s[0]) for s in q.steps)]
        chosen=[r.choice(cand) if cand and r.random()<.8 else None,r.choice(["left","first","late","late","early","early"]),"none"]
        body=emit2(v,orders,r,chosen)
        if len(body)>6000 or (cand==[] and r.random()<.9) or (chosen[1] in("left","early") and chosen[2] not in("left","early")): continue
        name=f"f{done}"; want[name]=chosen[2]; A="(struct P* p, u32* z)"
        w=lambda b: f"u32 {name}{A} {{ u32 x = 0; "+("for (u32 i = 0; i < p->a; i++) { "+b+" }" if loop else b)+" return x; }"
        fa+=w("\n".join(T))+"\n"; fb+=w(body)+"\n"; f=F(); f.level=v; f.orders=orders; f.loop=loop; f.c=w(" ".join(T)); f.ours=w(body); fs[name]=f; done+=1
    return fa,fb,want,fs
