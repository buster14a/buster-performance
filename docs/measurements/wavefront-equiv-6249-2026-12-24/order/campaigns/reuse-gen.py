# gen.py SEED COUNT: a.c has functions that call bodies with locals of their own, b.c copies with the bodies written out, whose locals
# share one place, most with one change. main.c runs both in an environment that keeps C's rules: it uses an address only during the
# call that gets it, or gives it back as the result.
import random,sys
HEAD="typedef unsigned u32; extern void ep(u32*); extern void es(u32*); extern void eo(u32*); extern u32* ew(u32*); extern u32 ea(void); extern u32 g0, g1; extern u32* gp;\n"
def body(r,k,loops):
    """a body as a list of steps; %s is the local, q the pointer that ew gave back"""
    n=r.randint(2,6); s=[("init","A = %s;"%r.choice(["x","x + %du"%r.randint(1,9),"g0","*gp","%du"%r.randint(1,99),"r"]))]; has_q=False
    if r.random()<0.12: s=[]  # uninitialized until a call sets it
    for _ in range(n):
        c=r.random()
        if c<0.22: s.append(("call","ep(&A);"))
        elif c<0.42: s.append(("call","q = ew(&A);")); has_q=True
        elif c<0.52: s.append(("w","A = %s;"%r.choice(["r","x","A + 3u" if s and s[0][0]=="init" else "7u","%du"%r.randint(1,99)])))
        elif c<0.62 and has_q: s.append(("wq","*q = %s;"%r.choice(["r","5u","x"])))
        elif c<0.76 and has_q: s.append(("rq","r = r * 3u + *q;"))
        elif c<0.84 and s: s.append(("ra","r = r * 5u + A;"))
        elif c<0.90: s.append(("rg","r ^= *gp;"))
        elif c<0.95: s.append(("wg","*gp = r;"))
        else: s.append(("other","r += ea();"))
    if not any("&A" in t for _,t in s): s.append(("call","ep(&A);"))
    # without init, nothing may read it before the first call that sets it
    if not s or s[0][0]!="init":
        i=next(i for i,(k0,t) in enumerate(s) if "&A" in t)
        s=[q for q in s[:i] if q[0] in("rg","wg","other")]+[("call","es(&A);")]+s[i:]
    return s
def make(seed,count):
    r=random.Random(seed); a=HEAD; b=HEAD; names=[]
    for i in range(count):
        bodies=[body(r,k,False) for k in range(r.choice([2,2,2,3]))]
        if r.random()<0.4: bodies=[bodies[0]]*len(bodies)
        loop=r.random()<0.3
        a_f=""
        for k,s in enumerate(bodies):
            a_f+=f"static u32 b{i}_{k}(u32 x, u32 r) {{ u32 a; u32* q = &g1; "+" ".join(t.replace("A","a") for _,t in s)+" return r; }\n"
        outer=r.random()<0.6
        pick=lambda: r.choice(["r ^= *gp;","*gp = r;","r += ea();","gp = r & 1u ? &g0 : &g1;","r += g0;"]) if not outer or r.random()<0.4 else r.choice(["o = r + 1u;","o = 5u;","r = r * 3u + o;","r = r * 3u + o;","eo(&o);","r ^= *gp;","r ^= *gp;","*gp = r;"])
        between=[[pick() for _ in range(r.choice([0,1,1,2,3]))] for _ in bodies]
        args=[r.choice(["x","x + 1u","r"]) for _ in bodies]
        core="".join(f" r = b{i}_{k}({args[k]}, r); {' '.join(between[k])}" for k in range(len(bodies)))
        a+=a_f+f"u32 f{i}(u32 x, u32 n) {{ u32 r = 0;"+(" u32 o = x + 2u; eo(&o);" if outer else "")+(f" for (u32 i = 0; i < n; i++) {{{core} }}" if loop else core)+" return r; }\n"
        steps=[]
        for k,s in enumerate(bodies):
            steps.append(("start",f"y = {args[k]}; q = &g1;"))
            steps+=[(q,t.replace("x","y").replace("A","V(p)").replace("&V(p)","&p").replace("*q","V(*q)").replace("*gp","V(*GP)").replace("g0","V(g0)")) for q,t in s]
            for t in between[k]:
                t=t.replace("*gp","V(*GP)").replace("gp = ","GP = ").replace("+= g0","+= V(g0)")
                t="V(o) = "+t[4:] if t.startswith("o = ") else t.replace("+ o;","+ V(o);")
                steps.append(("w" if t.startswith("V(o)") else "between",t))
        kind="same"; c=r.random()
        if c<0.75:
            for _ in range(20):
                j=r.randrange(len(steps)); m=r.random()
                if m<0.55 and j+1<len(steps) and steps[j]!=steps[j+1]: steps[j],steps[j+1]=steps[j+1],steps[j]; kind="swap"; break
                if m<0.80 and steps[j][0] in("init","w","wq","rq","ra","rg","wg"): kind="lost "+steps[j][0]; del steps[j]; break
                if m<1 and j+2<len(steps) and steps[j]!=steps[j+2]: q=steps.pop(j); steps.insert(j+2,q); kind="moved"; break
        core=" ".join(t for _,t in steps)
        b+=f"/* {kind} */ u32 f{i}(u32 x, u32 n) {{ u32 r = 0, p, y; u32* q = &g1;"+(" u32 o; V(o) = x + 2u; eo(&o);" if outer else "")+(f" for (u32 i = 0; i < n; i++) {{ {core} }}" if loop else " "+core)+" return r; }\n"
        names.append(kind)
    b=b.replace("extern u32* gp;","extern u32* gp;\n#define V(e) (*(volatile u32*)&(e))\n#define GP (*(u32* volatile*)&gp)",1)
    return a,b,names
MAIN=r"""
#include <stdio.h>
#include <string.h>
typedef unsigned u32; typedef unsigned long u64;
u32 g0, g1; u32* gp; static u64 rng; static u32 log_[4096], count;
static u32 rnd(void) { rng = rng * 6364136223846793005ul + 1442695040888963407ul; return (u32)(rng >> 40) & 0xFFFFu; }
static void change(void) { u32 k = rnd() % 5; if (k == 0) g0 = rnd(); else if (k == 1) g1 = rnd(); else if (k == 2) gp = rnd() & 1 ? &g0 : &g1; }
void ep(u32* p) { log_[count++ & 4095] = *p + 1; change(); if (rnd() & 1) *p = rnd(); }
void eo(u32* p) { log_[count++ & 4095] = *p * 5 + 4; change(); if (rnd() & 1) *p = rnd(); if (rnd() & 1) gp = p; }
void es(u32* p) { log_[count++ & 4095] = 9; change(); *p = rnd(); }
u32* ew(u32* p) { log_[count++ & 4095] = *p * 3 + 2; change(); if (rnd() & 1) *p = rnd(); u32 k = rnd() & 3; return k < 2 ? p : k == 2 ? &g0 : &g1; }
u32 ea(void) { log_[count++ & 4095] = 7; change(); return rnd(); }
struct R { u32 r, g0, g1, gp, count, log_[4096]; };
static void start(u64 seed) { rng = seed * 2654435761ul + 7; count = 0; memset(log_, 0, sizeof(log_)); g0 = rnd(); g1 = rnd(); gp = rnd() & 1 ? &g0 : &g1; }
static void keep(struct R* o, u32 r) { memset(o, 0, sizeof(*o)); o->r = r; o->g0 = g0; o->g1 = g1; o->gp = gp == &g0; o->count = count; memcpy(o->log_, log_, sizeof(log_)); }
"""
if __name__=="__main__":
    a,b,n=make(int(sys.argv[1]),int(sys.argv[2])); d=sys.argv[3]
    open(d+"/a.c","w").write(a); open(d+"/b.c","w").write(b)
    m=MAIN+"".join(f"u32 A_f{i}(u32, u32); u32 B_f{i}(u32, u32);\n" for i in range(len(n)))
    m+="int main(void) { static struct R p, q;\n"+"".join(f' for (u64 s = 0, bad = 0; s < 3000 && !bad; s++) {{ u32 x = (u32)(s * 77 % 1000), k = (u32)(s % 4); start(s); keep(&p, A_f{i}(x, k)); start(s); keep(&q, B_f{i}(x, k)); if (memcmp(&p, &q, sizeof(p)) != 0) {{ printf("f{i} {n[i]}\\n"); bad = 1; }} }}\n' for i in range(len(n)))+"puts(\"done\"); return 0; }\n"
    open(d+"/m.c","w").write(m)
