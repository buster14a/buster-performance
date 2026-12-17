import sys,re,subprocess,collections
path=sys.argv[1]; want=set(sys.argv[2:])
out=subprocess.run(["objdump","-d",path],capture_output=True,text=True).stdout
fns=collections.defaultdict(collections.Counter); fn=None
for line in out.splitlines():
    m=re.match(r'^[0-9a-f]+ <(.*)>:$',line)
    if m: fn=m.group(1); continue
    for s,d in re.findall(r'(-?)0x([0-9a-f]+)\(%rbp\)',line):
        v=int(d,16)*(-1 if s else 1); fns[fn][v]+=1
for f in want:
    c=fns[f]; n=sum(c.values())
    hist=collections.Counter(min(k,9) for k in c.values())
    far=[o for o in c if o< -4096]
    print(f, "operands",n,"distinct offsets",len(c),"lowest",min(c),"accesses-per-offset histogram (9 = 9+):",dict(sorted(hist.items())))
    print("   distinct offsets below -4096:",len(far),"their accesses",sum(c[o] for o in far),"; top-11 counts",[k for o,k in c.most_common(11)])
# whole-object distribution
allc=collections.Counter(); tot=0; dist=0
for f,c in fns.items():
    for o,k in c.items():
        allc[min(k,9)]+=1; dist+=1; tot+=k
print(path,"all functions: distinct (function, offset) pairs",dist,"operands",tot,"histogram of accesses per offset",dict(sorted(allc.items())))
