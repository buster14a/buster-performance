# count.py UNIT...: at each place where clang's IR tests a loaded _Bool: what its IR and its machine code compare there
import re,subprocess,sys,os,collections
from concurrent.futures import ThreadPoolExecutor
S="/tmp/claude-0/s/784911910304/scratchpad"; W="/dev/shm/abool"; os.makedirs(W,exist_ok=True)
MAC=open(S+"/t/abool/macros.txt").read().split("\n")
def one(a):
    k,(name,flags,src)=a; b=f"{W}/{k}"
    e=subprocess.run(["clang","-E","-P",*MAC,*flags,src,"-o",b+".i"],capture_output=True)
    if e.returncode: return name,None
    if b"_Atomic" not in open(b+".i","rb").read(): os.unlink(b+".i"); return name,[]
    c=["clang","-x","cpp-output","-O0","-w","-std=gnu17","-fno-builtin","-fno-jump-tables","-ffp-contract=off","-gline-tables-only","-fno-discard-value-names",*[f for f in flags if f.startswith(("-f","-m"))],b+".i"]
    if subprocess.run([*c,"-S","-emit-llvm","-o",b+".ll"],capture_output=True).returncode: return name,None
    if subprocess.run([*c,"-S","-o",b+".s"],capture_output=True).returncode: return name,None
    ir=open(b+".ll",errors="replace").read(); place={}
    for m in re.finditer(r"^(!\d+) = !DILocation\(line: (\d+)(?:, column: (\d+))?",ir,re.M): place[m[1]]=(int(m[2]),int(m[3] or 0))
    T=collections.defaultdict(collections.Counter)
    for m in re.finditer(r"^  (%\S+) = (icmp (?:samesign )?\w+|add(?: \w+)*?|sub(?: \w+)*?) (i\d+|ptr|<[^>]*>) .*?(, 0)?, !dbg (!\d+)",ir,re.M):
        n,op,ty,zero,d=m.groups(); p=place.get(d)
        kind="other" if not op.startswith("icmp") else "bool" if ty=="i8" and re.fullmatch(r"%loadedv\d*",n) and zero else "byte" if ty=="i8" else "wide"
        if op.startswith("icmp") or ty=="i8": T[p][kind]+=1
    want={p for p,c in T.items() if c["bool"] and p}
    if not want: return name,[]
    M=collections.defaultdict(collections.Counter); at=None; forms=collections.defaultdict(list)
    for l in open(b+".s",errors="replace"):
        m=re.match(r"\s+\.loc\s+\d+\s+(\d+)\s+(\d+)",l)
        if m: at=(int(m[1]),int(m[2])); continue
        m=re.match(r"\s+(cmp|test|sub)([bwlq])\s+(.*)",l)
        if m and at in want:
            op,w,o=m[1],m[2],m[3].split("#")[0].strip(); q=o.split(", ")
            same=op=="test" and len(q)==2 and q[0]==q[1]; imm=o.startswith(("$0,","$1,"))
            if op=="test" and not same: M[at]["bit"]+=1; continue
            M[at][("byte" if w=="b" else "wide")+("" if op!="sub" else "sub")]+=1; forms[at].append(f"{op}{w} {o}")
    for x in (".i",".ll",".s"): os.unlink(b+x)
    return name,[(p,dict(T[p]),dict(M[p]),forms[p]) for p in sorted(want)]
units=[]
for l in open(sys.argv[1]):
    q=l.rstrip("\n").split("\t"); units.append((q[0],q[2].split() if len(q)>2 else [],q[1]))
tot=collections.Counter(); bad=[]
with ThreadPoolExecutor(3) as ex:
    for name,r in ex.map(one,enumerate(units)):
        if r is None: tot["not compiled"]+=1; continue
        tot["units"]+=1
        for p,t,m,f in r:
            tot["places"]+=1
            b=t.get("bool",0); ok=not t.get("byte") and not t.get("other") and m.get("byte",0)+m.get("bytesub",0)==b and m.get("wide",0)>=t.get("wide",0)
            tot["agree" if ok else "excluded already" if t.get("byte") or t.get("other") else "DISAGREE"]+=1
            if not ok: bad.append((name,p,t,m,f))
print(dict(tot))
for x in bad[:25]: print(x)
