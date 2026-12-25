import re,subprocess
src=open("h.c").read().splitlines(); T={"uc":"unsigned char","sc":"signed char","us":"unsigned short","ui":"unsigned","ul":"unsigned long"}
bad=[]
for l in src:
    m=l.replace("v = v;","v = v & 1;",1); m=re.sub(r"(\S+=) \*q;",r"\1 (*q & 1);",m); bad.append(m)
names=[re.match(r"\S+ (\w+)\(|\S+ (\w+)\(",l) for l in src]; names=[re.search(r"(\w+)\(",l)[1] for l in src]
def ren(ls,p): return "\n".join(re.sub(r"(\w+)\(",lambda m:p+m[1]+"(",l,count=1) for l in ls)
open("ha.c","w").write(ren(src,"a_")); open("hb.c","w").write(ren(bad,"b_"))
h=['#include <stdio.h>','#include <stdint.h>','#include <setjmp.h>','#include <signal.h>','static sigjmp_buf J; static void on(int s){(void)s; siglongjmp(J,1);}']
main=[]
for n,l in zip(names,src):
    ret,args=re.match(r"(\S+) \w+\((.*?)\) \{",l).groups(); t=n.split("_")[-1]; op=n.split("_")[1]; ptrp="_Atomic _Bool* p" in args; q="* q" in args
    for p in "ab": h.append(f"{ret} {p}_{n}({args});")
    cond="1"
    bits=64 if t=="ul" else 32
    if op in("shl","shr"): cond=f"(uint64_t)v < 32"
    if op in("div","rem"): cond="v != 0"
    call=lambda p:(f"{'r'+p+' = ' if ret!='void' else ''}{p}_{n}({'(_Atomic _Bool*)&m'+p+', ' if ptrp else ''}{'&v' if q else 'v'});")
    main.append(f'''    {{ int differs = 0; for (int old = 0; old < 2; old++) for (unsigned i = 0; i < sizeof(V)/sizeof(V[0]); i++) {{ {T[t]} v = ({T[t]})V[i]; if (!({cond})) continue; unsigned char ma = old, mb = old; long ra = 0, rb = 0; int ta = 0, tb = 0;
        if (sigsetjmp(J,1) == 0) {{ {call("a")} }} else ta = 1; if (sigsetjmp(J,1) == 0) {{ {call("b")} }} else tb = 1; if (ta != tb || (!ta && (ra != rb || ma != mb))) differs = 1; }} printf("{n} %d\\n", differs); }}''')
h.append("static const unsigned long V[] = {0,1,2,3,4,5,7,8,15,16,31,32,63,64,127,128,129,254,255,256,257,0x7fff,0x8000,0xffff,0x10000,0x7fffffff,0x80000000ul,0xffffffff,0x100000000ul,0x8000000000000000ul,0xffffffffffffffff,0xfffffffffffffffe};")
open("hm.c","w").write("\n".join(h)+"\nint main(void)\n{\n    signal(SIGFPE,on);\n"+"\n".join(main)+"\n    return 0;\n}\n")
subprocess.run("clang -w -O0 -fwrapv ha.c hb.c hm.c -o hm",shell=True,check=True)
truth=dict(l.split() for l in subprocess.run(["./hm"],capture_output=True,text=True).stdout.splitlines())
print(len(truth),"functions,",sum(v=="1" for v in truth.values()),"behave differently")
import sys
for f in sys.argv[1:]:
    verdict={}
    for l in open(f):
        q=l.rstrip("\n").split("\t")
        if len(q)>=4 and q[1]=="cc": verdict[q[2]]=q[3]
    wrong=[n for n in truth if truth[n]=="1" and verdict.get(n,"").startswith("proved")]
    print(f,"proved although they differ:",len(wrong),wrong[:40])
    print("   equal, and not proved:",sum(truth[n]=="0" and not verdict.get(n,"").startswith("proved") for n in truth))
