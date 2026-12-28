# Part of the trial that README.md describes. run.sh calls it. A trial script, not a tool.
# Compares what clang says of both trees, build by build. Arguments: the directory of the outputs, the builds, the name of the second tree
# ("new" or "planted"), the first and the second tree, and more builds for the count over the six files.
import collections,sys,re
W=sys.argv[1]; P=sys.argv[2].split(); NEWSET=sys.argv[3]; ROOT={"old":sys.argv[4]+"/",NEWSET:sys.argv[5]+"/"}; spec=collections.defaultdict(set)
for l in open(W+"/spec.txt"): n,f=l.split(); spec[n].add(f)
NEW={"src/buster/%s%s"%(m,x) for m in("arena","lane","exit_helper") for x in(".h","_internal.h",".c","_state.c")}
DEF={"body","tentative","initialized","typedef","macro","assert"}; HAND={"lane_threads_report","BUSTER_START_DATA"}; T={}
def text(t,f,ab):
    if (t,f) not in T: T[t,f]=open(ROOT[t]+f).read().split("\n")
    a,b=map(int,ab.split("-")); s=" ".join(re.sub(r"//.*","",x) for x in T[t,f][a-1:b] if x not in("#endif","#else")); return " ".join(re.sub(r"\b(static|BUSTER_MAYBE_UNUSED|BUSTER_START_DATA)\b"," ",s).split())
def read(t,p,files):
    rows=set()
    for l in open("%s/%s.%s.roles"%(W,t,p)):
        w=l.split()
        if len(w)==6 and w[0]=="ROLE" and w[1] in files: rows.add((w[1],w[2],w[3],w[4],w[5]))
    for l in open("%s/%s.%s.raw"%(W,t,p)):
        w=l.split()
        if len(w)==5 and w[3]=="macro" and w[1] in files: rows.add((w[1],w[2],"macro",w[4],"none"))
    return rows
def first_design(t,p):
    r=set()
    for l in open("%s/%s.%s.raw"%(W,t,p)):
        w=l.split()
        if len(w)==5 and w[1] in NEW: r.add((w[1],w[3],w[4]))
    return r
faults=[]; total=collections.Counter(); own={"unit":collections.Counter(),"asan":collections.Counter()}; shared=set(); blind=0
for p in P:
    o=read("old",p,{"src/buster/lane.c"}); n=read(NEWSET,p,NEW); a=collections.defaultdict(list); b=collections.defaultdict(list)
    for r in o: r[2] in DEF and r[3] not in HAND and a[r[2],r[3]].append(text("old",r[0],r[1]))
    for r in n: r[2] in DEF and r[3] not in HAND and b[r[2],r[3]].append(text(NEWSET,r[0],r[1]))
    total["before"]+=sum(map(len,a.values())); total["after"]+=sum(map(len,b.values())); blind+=first_design(NEWSET,p)==first_design("new",p)
    for k in sorted(set(a)|set(b)):
        if len(a[k])!=len(b[k]): faults.append((p,"%s %s: %u before, %u after"%(k+(len(a[k]),len(b[k])))))
        elif sorted(a[k])!=sorted(b[k]): faults.append((p,"%s %s: another text"%k))
    for r in n:
        if r[2] in DEF-{"assert"} and r[3] not in HAND and r[0] not in spec[r[3]]: faults.append((p,"%s %s stands in %s"%(r[2],r[3],r[0])))
        if p[:4] in own and r[2]=="extern" and r[4]=="external" and r[0].endswith(".h"): shared.add((p[:4],r[3]))
        if p[:4] in own and r[2] in("tentative","initialized") and r[4]=="external": own[p[:4]][r[3]]+=1
print(NEWSET,"| builds",len(P),"| definitions",dict(total),"| faults",len(faults),"| shared variables",len({x[1] for x in shared}),"without exactly one owner",sorted(x for x in shared if own[x[0]][x[1]]!=1),"| builds in which the first design sees no difference",blind)
for f in sorted({x[1] for x in faults})[:9]: print("    ",f,"| builds:",sum(x[1]==f for x in faults))
if NEWSET=="new":
    FS={"src/buster/lane.c","src/buster/os.h","src/buster/cpu.h","src/buster/string.h","src/buster/json.c","src/buster/tools/dev/performance/core.c"}; every=P+sys.argv[6].split(); places={r[:4] for p in every for r in read("old",p,FS)}
    c=collections.Counter(x[2] for x in places); print("  the six files,",len(every),"builds:",dict(sorted(c.items())),"| definitions",sum(c[x] for x in DEF),"declarations",sum(c.values())-sum(c[x] for x in DEF))
