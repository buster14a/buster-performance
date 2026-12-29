import sys,re,collections,statistics as st
A=[sys.argv[2]]
d=collections.defaultdict(list)
for l in open(sys.argv[1]):
    if "|" not in l: continue
    k,t=l.split("|",1); r,i,b,p=k.split(); t=t.strip()
    m=re.match(r"link-foreign: ([\d.]+) ms",t)
    if m: d[i,"TOTAL",b].append(float(m[1])); continue
    m=re.match(r"([\w-]+)\s+([\d.]+) ms ?(.*)",t)
    if not m: continue
    d[i,m[1],b].append(float(m[2]))
    for a,v in re.findall(r"([a-z+-]+) ([\d.]+)(?= |$)",m[3]):
        d[i,m[1]+"."+a,b].append(float(v))
def tm(x):
    x=sorted(x); c=len(x)//5; x=x[c:len(x)-c]; return st.mean(x),st.stdev(x)/len(x)**.5
arms=[a for a in dict.fromkeys(k[2] for k in d) if a!=A[0]]
for i in dict.fromkeys(k[0] for k in d):
    print("==",i,"runs",len(d[i,"TOTAL",A[0]]))
    for ph in dict.fromkeys(k[1] for k in d if k[0]==i):
        m,s=tm(d[i,ph,A[0]]); o=[]; big=False
        for a in arms:
            x,y=tm(d[i,ph,a]); e=1.96*(s*s+y*y)**.5; o.append(f"{a} {1000*(x-m):+7.1f}±{1000*e:.1f}us"); big|=abs(x-m)>e and abs(x-m)>0.004
        if big or ph=="TOTAL": print(f"  {ph:22s} {m:8.3f} ms ",*o)
