# harm5.py base FIRST LAST COUNT: whether the lowering has clang's order: the C text and the steps in clang's order do the same
# harm5.py COUNT < suspects ("SEED FUNCTION" lines): is there, for every state of memory, an allowed order that does what the suspect does?
import gen4 as gen, itertools, os, random, re, subprocess, sys
H=r"""
#include <stdio.h>
#include <string.h>
""" + gen.HEAD[:gen.HEAD.index("extern u32 g0")] + r"""
static u32 g0, g1, g2, n0, n1, m1, t[8], z0; static signed char c0; static unsigned short h0; static u64 l0; static struct S s; static struct M m, m0; static struct Q qs[4], q0, q1; static struct P p0, p1; static struct P* gp; static struct B bf; static u32 (*fns[2])(u32);
static u32 calls[600], count; static u64 rng; static u32* z;
static u32 rnd(void) { rng = rng * 6364136223846793005ul + 1442695040888963407ul; return (u32)(rng >> 40) & ((rng >> 33) & 1 ? 7u : 0xFFFFFFu); }
static u32 f1(u32 a); static u32 f2(u32 a);
static u32* where(void) { u32* const all[] = { &z0, &t[3], &g0, &g1, &g2, &s.y, &q0.b, &p0.a, &qs[1].b, &t[2], &m.v[3], &m0.v[3] }; return all[rnd() % 12]; }
static void change(u32 k) { switch (k) { case 0: g0 = rnd(); break; case 1: g1 = rnd(); break; case 2: g2 = rnd(); break; case 3: p0.a = rnd(); break; case 4: p1.a = rnd(); break; case 5: q0.b = rnd(); break; case 6: q1.b = rnd(); break; case 7: p0.q = rnd() & 1 ? &q0 : &q1; break; case 8: p1.q = rnd() & 1 ? &q0 : &q1; break; case 9: gp = rnd() & 1 ? &p0 : &p1; break; case 10: *z = rnd(); break; case 11: t[2] = rnd(); break; case 12: c0 = (signed char)rnd(); break; case 13: h0 = (unsigned short)rnd(); break; case 14: l0 = rnd(); break; case 15: qs[1].b = rnd(); break; case 16: p0.w = where(); break; case 17: p1.w = where(); break; case 18: s.x = rnd(); break; case 19: s.y = rnd(); break; case 20: m.v[rnd() % 6] = rnd(); break; case 21: m0.v[rnd() % 6] = rnd(); break; case 22: p0.m = rnd() & 1 ? &m : &m0; break; case 23: p0.fn = rnd() & 1 ? f1 : f2; break; case 24: p1.fn = rnd() & 1 ? f1 : f2; break; case 25: fns[rnd() & 1] = rnd() & 1 ? f1 : f2; break; case 26: bf.b = rnd(); break; case 27: n0 = rnd(); break; case 28: n1 = rnd(); break; case 29: m1 = rnd(); break; case 30: t[rnd() % 8] = rnd(); break; default: *p0.w = rnd(); break; } }
static u32 happens(u32 a) { calls[count++ % 600] = a; for (u32 i = rnd() % 5; i != 0; i--) change(rnd() % 32); return rnd(); }
static u32 f1(u32 a) { return happens(a * 3u + 9u); } static u32 f2(u32 a) { return happens(a * 9u + 1u); }
static u32 es(struct S v, u32 a) { return happens(v.x * 5u + v.y * 3u + a); } static u32 ew(struct W v, u32 a) { return happens(v.x * 5u + v.y * 3u + v.z * 7u + a); } static u32 em(struct M v, u32 a) { return happens(v.v[0] * 5u + v.v[1] * 3u + v.v[2] * 7u + v.v[3] * 11u + v.v[4] * 13u + v.v[5] * 17u + a); }
static struct S ss(u32 a) { const u32 r = happens(a * 21u + 2u); return (struct S){ r, r * 3u + 1u }; }
static u32 ea(void) { return happens(1); } static u32 eb(void) { return happens(2); } static u32 ec(void) { return happens(3); }
static u32 e1(u32 a) { return happens(a * 5u + 4u); } static u32 e2(u32 a, u32 b) { return happens(a * 7u + b * 3u + 5u); } static u32 e3(u32 a, u32 b, u32 c) { return happens(a * 11u + b * 13u + c * 3u + 6u); }
static void start(u64 seed) { rng = seed * 2654435761ul + 7; count = 0; memset(calls, 0, sizeof(calls)); memset(&bf, 0, sizeof(bf)); z = &z0; p0.fn = f1; p1.fn = f2; fns[0] = f1; fns[1] = f2; p0.m = &m; p1.m = &m0; p0.q = &q0; p1.q = &q1; p0.w = &z0; p1.w = &t[3]; gp = &p0; u32* const zs[] = { &z0, &t[3], &g1, &q0.b, &p0.a, &s.y }; for (u32 i = 0; i < 32; i++) { change(i); } for (u32 i = 0; i < 8; i++) { t[i] = rnd(); } s.x = rnd(); z = zs[rnd() % 6]; for (u32 i = 0; i < 6; i++) { m.v[i] = rnd(); m0.v[i] = rnd(); } bf.a = rnd(); }
struct R { u32 r, v[64], calls[600]; void* q[10]; };
static void keep(struct R* o, u32 r) { memset(o, 0, sizeof(*o)); o->r = r; const u32 v[] = { g0, g1, g2, n0, n1, m1, z0, (u32)c0, h0, (u32)l0, s.x, s.y, q0.b, q1.b, qs[1].b, p0.a, p1.a, bf.a, bf.b, t[0], t[1], t[2], t[3], t[4], t[5], t[6], t[7], m.v[3], m0.v[3], count }; memcpy(o->v, v, sizeof(v)); memcpy(o->calls, calls, sizeof(calls)); void* const q[] = { p0.q, p1.q, p0.w, p1.w, gp, (void*)p0.fn, (void*)p1.fn, p0.m, (void*)fns[0], (void*)fns[1] }; memcpy(o->q, q, sizeof(q)); }
""" + gen.BODIES
fix=lambda t:t.replace("i < p->a;","i < (p->a & 3);")
def build(body,main,name):
    open(f"w4h/{name}.c","w").write(body+"int main(void) { static struct R x, y;\n"+main+"return 0; }\n")
    r=subprocess.run(["clang","-w","-O1","-fno-strict-aliasing",f"w4h/{name}.c","-o",f"w4h/{name}"],capture_output=True,text=True)
    if r.returncode: sys.exit(r.stderr[:1500])
    return subprocess.run([f"w4h/{name}"],capture_output=True,text=True).stdout
os.makedirs("w4h",exist_ok=True)
if sys.argv[1]=="base":
    n=0
    for seed in range(int(sys.argv[2]),int(sys.argv[3])+1):
        a,b,want,fs=gen.make(seed,int(sys.argv[4])); body=H; main=""
        for k,(fn,f) in enumerate(fs.items()):
            o={id(q):list(range(len(q.steps))) for q in gen.every(f.level)}
            t=gen.emit(f.level,o); t="for (u32 i = 0; i < p->a; i++) { "+t+" }" if f.loop else t
            body+="static "+fix(f.c).replace(fn+"(",f"asc{k}(",1)+f"\nstatic u32 steps{k}(struct P* p, u32* z) {{ u32 x = 0; {fix(t)} return x; }}\n"
            main+=f' for (u64 i = 0, bad = 0; i < 400 && !bad; i++) {{ start(i); keep(&x, asc{k}(&p0, z)); start(i); keep(&y, steps{k}(&p0, z)); if (memcmp(&x, &y, sizeof(x)) != 0) {{ printf("{seed} {fn}\\n"); bad = 1; }} }}\n'
        out=build(body,main,"base")
        for l in out.splitlines(): print("not clang's order:",l,"\n   ",fs[l.split()[1]].c)
        n+=len(fs)
    print(n,"functions run"); sys.exit()
def slots(v,o):
    at={}; e=0
    for i in o:
        if v.steps[i][2]=="r": at[i]=e
        else: e+=1
    return at
def order_of(v,at):
    ch=[i for i in range(len(v.steps)) if v.steps[i][2]!="r"]; o=[]
    for s in range(len(ch)+1):
        o+=[i for i in sorted(at) if at[i]==s]
        if s<len(ch): o.append(ch[s])
    return o
def table(r,v,bad):
    """slots of legal orders, those next to BAD first"""
    ids=sorted(bad); E=sum(q[2]!="r" for q in v.steps); seen={}
    ok=lambda at: gen.legal(v,order_of(v,at)) and all(gen.span(v,order_of(v,at),order_of(v,at).index(i)) for i in ())
    def add(at):
        k=tuple(at[i] for i in ids)
        if k not in seen: seen[k]=ok(at)
        return seen[k]
    def repair(at,keep):
        """moves the reads that C orders with KEEP along with it"""
        at=dict(at)
        for _ in range(30):
            done=True
            for y in ids:
                for x in v.steps[y][1]:
                    if x in at and at[x]>at[y]:
                        done=False
                        if x!=keep: at[x]=at[y]
                        else: at[y]=at[x]
            if done: break
        return at
    add(bad)
    for i in ids: add(repair(bad,i))
    for i in ids:
        for s in range(E+1): add(repair({**bad,i:s},i))
    for i in ids:
        for s in range(E+1): add({**bad,i:s})
    if len(ids)>1:
        for _ in range(1500):
            i,j=r.sample(ids,2); add({**bad,i:r.randint(0,E),j:r.randint(0,E)})
    base=slots(v,range(len(v.steps))); at=dict(base); add(at)
    for _ in range(1500):
        if ids:
            q=dict(at); q[r.choice(ids)]=r.randint(0,E)
            if add(q): at=q
    return [k for k in seen if seen[k]]
def run(k,f):
    """the function with the slots of its reads as numbers, and the tables to choose them from"""
    r=random.Random(k); tabs=[]; col=[0]
    def level(v):
        bad=slots(v,f.orders[id(v)]); ids=sorted(bad); first=col[0]; col[0]+=len(ids); tabs.append((first,ids,tuple(bad[i] for i in ids),table(r,v,bad)))
        ch=[i for i in range(len(v.steps)) if v.steps[i][2]!="r"]; decl=[]; act={}
        for i in ids:
            g=re.match(r"(u32 \(\*(v\d+)\)\(u32\)|(?:u32|int|struct [A-Z])\*? (v\d+)) = (.*)$",v.steps[i][0]); assert g,v.steps[i][0]
            decl.append(g.group(1)+";"); act[i]=f"{g.group(2) or g.group(3)} = {g.group(4)}"
        rows=set(tabs[-1][3])|{tabs[-1][2]}; out=" ".join(decl)
        for s in range(len(ch)+1):
            for c,i in enumerate(ids):
                if any(q[c]==s for q in rows): out+=f" if (at[{first+c}] == {s}) {{ {act[i]} }}"
            if s<len(ch):
                t,_,_,arms=v.steps[ch[s]]; out+=" "+t
                if arms: out+=" "+" ".join((f"if {c} {{ " if c!="else" else "else { ")+level(q)+f" {end} }}" for c,q,end in arms)
        return out
    code=level(f.level); code="for (u32 i = 0; i < (p->a & 3); i++, at += 128) { "+code+" }" if f.loop else code
    assert col[0]<=128
    b=f"static u32 run{k}(struct P* p, u32* z, const unsigned char* at) {{ u32 x = 0; {code} return x; }}\n"
    pick=""
    for n,(first,ids,bad,rows) in enumerate(tabs):
        if not ids: continue
        if not rows: rows=[bad]
        b+=f"static const unsigned char tab{k}_{n}[][{len(ids)}] = {{ {', '.join('{'+','.join(map(str,q))+'}' for q in [bad]+rows)} }};\n"
        pick+=f"if (l == 0 || how != 2) row[{n}] = how == 0 ? 0 : 1 + any(any(2) ? {min(len(rows),40)} : {len(rows)}); memcpy(at + {first}, tab{k}_{n}[row[{n}]], {len(ids)}); "
    return b+f"static void pick{k}(unsigned char* at, u32 how) {{ static u32 row[64]; for (u32 l = 0; l < 4; l++, at += 128) {{ {pick} }} }}\n"
if __name__=="__main__":
    pairs=[l.split()[:2] for l in sys.stdin if l.strip()]; c=int(sys.argv[1]); TRIES=int(sys.argv[2]) if len(sys.argv)>2 else 20000; RUNS=int(sys.argv[3]) if len(sys.argv)>3 else 1500
    body=H+"static u64 rs = 1; static u32 any(u32 n) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (u32)((rs >> 20) % n); }\n"; main=""; made=None
    for k,(seed,fn) in enumerate(pairs):
        if made!=seed: fs=gen.make(int(seed),c)[3]; made=seed
        body+=run(k,fs[fn])+"static "+fix(fs[fn].ours).replace(fn+"(",f"ours{k}(",1)+"\n"
        main+=f' for (u64 i = 0, bad = 0; i < {RUNS} && !bad; i++) {{ static unsigned char at[512]; start(i); keep(&y, ours{k}(&p0, z)); int same = 0; for (u32 n = 0; n < {TRIES} && !same; n++) {{ pick{k}(at, 1 + (n & 1)); start(i); keep(&x, run{k}(&p0, z, at)); same = memcmp(&x, &y, sizeof(x)) == 0; }} if (!same) {{ printf("{seed} {fn}\\n"); fflush(stdout); bad = 1; }} }}\n'
    out=build(body,main,"harm"+os.environ.get("PART","")); print("no allowed order does the same:",len(out.splitlines()),"of",len(pairs)); print(out,end="")
