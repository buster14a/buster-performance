import sys,math,random,statistics as s
def R(h,m):
    r={}
    for l in list(open(f"res7/results/gate/hello_pie.warm.h{h}.tsv"))[1:]:
        f=l.split("\t"); assert f[8]=="0"; r.setdefault((h,f[1]),{})[f[0]]=float(f[2])
    r=[x for x in r.values() if len(x)==8]; return r
P="0 16 32 48".split()
def rep(n,r,m):
    g=lambda x,b:math.exp(sum(math.log(x[b+p+"_"+m]) for p in P)/4)
    v=[g(x,"fhead")/g(x,"fmain") for x in r]; q=random.Random(5991); b=sorted(s.median(q.choices(v,k=len(v))) for _ in range(5000))
    print(n,m,len(r),"%.4f [%.4f, %.4f]"%(s.median(v),b[125],b[4875])," ".join("%.3f"%s.median(x["fhead"+p+"_"+m]/x["fmain"+p+"_"+m] for x in r) for p in P),"main %.1f us"%s.median(g(x,"fmain") for x in r))
rep("h7",R(7,"1t"),"1t"); rep("h9",R(9,"1t"),"1t"); rep("h7+h9",R(7,"1t")+R(9,"1t"),"1t"); rep("h8",R(8,"mt"),"mt")
