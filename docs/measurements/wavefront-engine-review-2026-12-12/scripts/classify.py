import re,sys,os,collections,subprocess
src="/home/user/buster-wavefront/src/buster/compiler"
files=["c_wavefront_lex.c","c_wavefront_intern.c","c_wavefront_pp.c","c_wavefront_encode.c","c_wavefront_lower.c","c_wavefront_c17_cold.c","c_wavefront.c","c_wavefront_base.h"]
defs={}
for f in files:
    txt=open(os.path.join(src,f)).read()
    for m in re.finditer(r'^(?:static\s+)?(?:inline\s+)?(?:__attribute__\(\(.*?\)\)\s+)?[A-Za-z_][\w\s\*]*?\b(wf_\w+)\s*\(',txt,re.M):
        defs.setdefault(m.group(1),f)
nm={}
for l in open("nm.txt"):
    p=l.split()
    if len(p)==4: nm[p[3]]=(int(p[0],16),int(p[1],16))
def load(fn):
    out=[]
    for l in open(fn):
        m=re.match(r'\s*([\d.]+)%\s+\[.\]\s+(\S+)',l)
        if m: out.append((float(m.group(1)),m.group(2)))
    return out
for fn,label in (("full-cyc.txt","cycles"),("full-br.txt","brmisp"),("full-ic.txt","l1i fills")):
    rows=load(fn)
    by=collections.Counter()
    for pct,sym in rows:
        by[defs.get(sym, "other:"+("vdso/libc/kernel"))]+=pct
    print("==",label)
    for k,v in by.most_common(): print("  %6.2f%%  %s"%(v,k))
rows=load("full-cyc.txt")
acc=0;size=0;n=0
print("== cumulative hot footprint (functions sorted by cycles)")
for pct,sym in rows:
    acc+=pct
    if sym in nm: size+=nm[sym][1]; n+=1
    if n in (5,10,20,30,40,60,80,120) or acc>99.5:
        print("  top %3d funcs: %5.1f%% cycles, %7d B code"%(n,acc,size))
        if acc>99.5: break
