import math,statistics as s
P="0 16 32 48".split(); T={"1t":[[],[]],"mt":[[],[]]}
for i in "hello_pie hello_static sqlite_o sqlite_g raddbg buster_self synth_o synth_g synthcpp_o synthcpp_g".split():
    r={}
    for l in list(open(f"res7/results/gate/{i}.warm.h6.tsv"))[1:]:
        f=l.split("\t"); r.setdefault(f[1],{})[f[0]]=float(f[2])
    r=[x for x in r.values() if len(x)==18]; o=[]
    for m in T:
        g=lambda x,b:math.exp(sum(math.log(x[b+p+"_"+m]) for p in P)/4)
        for k,b in enumerate(("fmain","fhead")):
            v=s.median(g(x,b)/x["old_"+m] for x in r); T[m][k].append(v); o.append("%.3f"%v)
    print(i,*o)
for m in T: print(m,"main/4871 %.3f  PR/4871 %.3f"%tuple(math.exp(s.mean(map(math.log,v))) for v in T[m]))
