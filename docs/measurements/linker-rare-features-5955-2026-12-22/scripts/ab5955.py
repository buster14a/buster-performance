#!/usr/bin/env python3
# ab5955.py TIME_DIR: medians and paired ratios (analyze5842.py's bootstrap: rounds resampled within each hold).
import glob,os,random,statistics as s,sys,math
N=[("hello_pie","hello, PIE"),("hello_static","hello, static"),("sqlite_o","SQLite `-O2`"),("sqlite_g","SQLite `-O2 -g`"),("raddbg","RAD Debugger `-O0 -g`"),("synth_o","512 C objects `-O2`"),("synth_g","512 C objects `-O2 -g`"),("buster_self","buster's 45 objects, static `-g`"),("synthcpp_o","128 C++ objects `-O2`"),("synthcpp_g","128 C++ objects `-O2 -g`")]
D={};bad=n=st=0
for p in sorted(glob.glob(sys.argv[1]+"/*.tsv")):
    k=os.path.basename(p).split(".")[0]; r={}
    for l in list(open(p))[1:]:
        f=l.split("\t"); n+=1; bad+=f[8]!="0"; st+=int(f[9])+int(f[12]); r.setdefault(int(f[1]),{})[f[0]]=float(f[2])
    D.setdefault(k,[]).append([x for x in r.values() if len(x)==10])
def pr(k,a,b):
    g=random.Random(5955); h=[[r[a]/r[b] for r in x] for x in D[k]]; m=s.median(v for x in h for v in x)
    q=sorted(s.median(v for x in h for v in g.choices(x,k=len(x))) for _ in range(5000)); return m,q[125],q[4875]
c=lambda t:"%.3f [%.3f, %.3f]"%t
print("Links: %d, exits other than 0: %d, compaction stalls and huge-page fallbacks: %d\n"%(n,bad,st))
for m,t in(("1t","One lane, CPU 2"),("mt","Default lanes")):
    print("### %s (median ms)\n\n| Input | bald | wild | #4871 | Main | This PR | This PR / main | This PR / #4871 | Lead over the faster of bald and wild: main, this PR |\n| --- |"%t+" ---: |"*8); G=[[],[]]
    for k,name in N:
        md={b:s.median(r[b+"_"+m] for x in D[k] for r in x)/1000 for b in("bald","wild","old","base","head")}
        a,b=pr(k,"head_"+m,"base_"+m),pr(k,"head_"+m,"old_"+m); G[0].append(a[0]);G[1].append(b[0]); q=min(("bald","wild"),key=md.get)
        print("| %s | %s | %s | %s | %.2fx, %.2fx |"%(name," | ".join("%.3f"%v for v in md.values()),c(a),c(b),pr(k,q+"_"+m,"base_"+m)[0],pr(k,q+"_"+m,"head_"+m)[0]))
    print("| Geometric mean | | | | | | %.3f | %.3f | |\n"%tuple(math.exp(sum(map(math.log,g))/len(g)) for g in G))
