import sys,collections; sys.path.insert(0,"/tmp/claude-0/s/784911910304/scratchpad/t")
from issues import *
f=collections.defaultdict(list); allv=collections.defaultdict(collections.Counter)
for l in open(S+"/t/"+sys.argv[1]+".txt"):
    x=l.rstrip("\n").split("\t")
    if len(x)>=4 and re.match(r"\d+/\d+$",x[0]):
        n=int(x[0].split("/")[0]); allv[n][x[3]+(": "+x[4][:60] if len(x)>4 and x[3] in("undecided","not compiled") else "")]+=1
        if x[3] in ("differs","wide","order"): f[n].append((x[1],x[2],x[3],x[4][:70] if len(x)>4 else ""))
for name,l in (("program runs wrong",WRONG),("can't run alone",ALONE),("not caught before",MISSED)):
    hit=[n for n in l if any(v[2]!="order" for v in f[n])]
    print(f"{name}: {len(hit)} of {len(l)} flagged; not: ",[n for n in l if n not in hit])
    if len(sys.argv)>2:
        for n in l:
            if n not in hit: print("  ",n,json.load(open(f"{S}/issues/{n}.json"))["title"][:100],"|",f[n][:2],dict(allv[n].most_common(4)))
