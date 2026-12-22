import re,statistics as s
def med(p,k):
    ph,st=k.split("."); v=[]
    for l in open(p):
        x=re.match(r"  (\S+)\s+([\d.]+) ms(.*)",l)
        if x and x[1]==ph:
            for a,b in re.findall(r"([a-z+]+) ([\d.]+)",x[3]):
                if a==st: v.append(float(b))
    return s.median(v)
for k in "write.count write.layout convert.names convert.relocations resolve.load convert.sections write.lanes+symbols".split():
    print("| `%s` |"%k," | ".join(", ".join("%.2f"%med(f"res7/results/phases8/{i}.{m}.{b}.time",k) for b in("old","base","head6")) for i,m in(("synth_o","mt"),("buster_self","mt"),("buster_self","1t"),("hello_static","1t"),("raddbg","1t"))),"|")
