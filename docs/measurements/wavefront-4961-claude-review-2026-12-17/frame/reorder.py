# Upper bound for any frame layout that keeps today's callee-save area (rbp-1..rbp-40) and
# gives the 88 bytes rbp-41..rbp-128 to the 11 most-accessed distinct rbp offsets of each
# function (static access counts; an aggregate's fields count as separate slots, so this
# overstates what a real layout can reach).
import sys,re,subprocess,collections
for path in sys.argv[1:]:
    out=subprocess.run(["objdump","-d",path],capture_output=True,text=True).stdout
    fns=collections.defaultdict(collections.Counter); fn=None
    for line in out.splitlines():
        m=re.match(r'^[0-9a-f]+ <(.*)>:$',line)
        if m: fn=m.group(1); continue
        for s,d in re.findall(r'(-?)0x([0-9a-f]+)\(%rbp\)',line):
            v=int(d,16)*(-1 if s else 1); fns[fn][v]+=1
    tot=today=bound=0
    for f,c in fns.items():
        n=sum(c.values()); tot+=n
        today+=sum(k for o,k in c.items() if -128<=o<=127)
        keep=sum(k for o,k in c.items() if o>=-40)
        cand=sorted((k for o,k in c.items() if o<-40),reverse=True)
        bound+=keep+sum(cand[:11])
    print(f"{path}: rbp operands {tot}; disp8 today {today} ({100*today/tot:.0f}%); best 11-slot reserve {bound} ({100*bound/tot:.0f}%); gain {bound-today} operands = {3*(bound-today)} bytes")
