# fuzz.py SEED COUNT OUT: random records; OUT/h.h, OUT/t.c (functions under test), OUT/m.c (harness, for clang)
import random,sys,os
seed,count,out=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3]
os.makedirs(out,exist_ok=True)
R=random.Random(seed)
INT=[('unsigned char',8,0),('signed char',8,1),('unsigned short',16,0),('short',16,1),('unsigned',32,0),('int',32,1),('unsigned long',64,0),('long',64,1),('_Bool',1,0)]
W=[1,1,1,2,2,2,4,6,5,5,4,4,2]
PLAIN=['char','unsigned char','short','int','long','double','char*']
h=['#include <stddef.h>']; t=['#include "h.h"']; m=[]; table=[]
class M: pass
def bf(name,force=None):
    x=M(); x.name=name; x.bf=True
    x.ty,x.bits,x.sg=R.choices(INT,[2,2,3,3,10,6,6,5,2])[0]
    x.w=R.choice([1,1,1,2,3,4,5,7,8,9,12,13,16,17,20,24,25,31,32,33,40,48,57,63,64]); x.w=min(x.w,x.bits) if R.random()<.7 else R.randint(1,x.bits)
    x.decl='%s %s : %d%s;'%(x.ty,name,x.w,R.choice(['']*12+[' __attribute__((packed))',' __attribute__((aligned(2)))']))
    return x
for i in range(count):
    mem=[]; body=[]; loc=0; k=0
    def add(depth,union=False):
        global loc
    n=R.randint(2,7)
    loc=[0]
    def fresh():
        loc[0]+=1; return loc[0]
    cur=fresh(); lastbf=False
    lines=[]
    def member(depth,inunion):
        """appends to lines; returns None"""
        global k
    names=iter('abcdefghijklmnopqrstuvwxyz')
    path=[]; uids=[0]
    def gen(depth,num,union,pre):
        nonlocal_cur=[None]
        o=[]
        runid=None
        uids[0]+=1; uid=uids[0]
        for j in range(num):
            r=R.random()
            if union: path.append((uid,j))
            before=len(mem)
            if r<.55:
                x=bf(next(names))
                if union or runid is None: runid=fresh()
                x.loc=runid; mem.append(x); o.append(x.decl)
            elif r<.62 and not union:
                ty,b,_=R.choice(INT[:8]); o.append('%s : 0;'%ty); runid=None
            elif r<.68:
                ty,b,_=R.choice(INT[:8]); o.append('%s : %d;'%(ty,R.randint(1,min(b,12))))
            elif r<.76 and depth<2:
                u=R.random()<.4
                q=gen(depth+1,R.randint(1,3),u,pre)
                o.append('%s { %s };'%('union' if u else 'struct',' '.join(q))); runid=None
            else:
                x=M(); x.bf=False; x.name=next(names); x.ty=R.choice(PLAIN); x.loc=fresh(); runid=None
                x.arr=R.random()<.15
                o.append('%s %s%s;'%(x.ty,x.name,'[%d]'%R.randint(1,3) if x.arr else '')); mem.append(x)
            for q in mem[before:]:
                if not hasattr(q,'path'): q.path=dict(path)
            if union: path.pop()
        return o
    body=gen(0,n,False,'')
    fam=R.random()<.12 and len(mem)>0
    if fam:
        body.append('char z[];')
    if not any(x.bf for x in mem): continue
    p=R.random(); pre=post=''; attr=''
    if p<.08: attr='__attribute__((packed)) '
    elif p<.2: pre='#pragma pack(push, %d)\n'%R.choice([1,2,4,8]); post='\n#pragma pack(pop)'
    vol=R.random()<.1
    h.append('%sstruct %sS%d { %s };%s\ntypedef struct S%d __attribute__((aligned(1))) U%d;'%(pre,attr,i,' '.join(body),post,i,i))
    P='%sU%d'%('volatile ' if vol else '',i)
    for x in mem:
        if x.bf:
            f='%d_%s'%(i,x.name)
            c=R.choice([0,1,-1,R.getrandbits(x.w)])
            x.c=c
            s='''long get_{f}(const {P}* p) {{ return (long)p->{n}; }}
long set_{f}({P}* p, long v) {{ return (long)(p->{n} = ({t})v); }}
void con_{f}({P}* p) {{ p->{n} = ({t}){c}L; }}
long upd_{f}({P}* p, long v) {{ long r = (long)(p->{n} += ({t})(v & 1)); r ^= (long)p->{n}--; p->{n} ^= 1; r += (long)++p->{n}; return r; }}
int tst_{f}(const {P}* p) {{ return p->{n} ? 3 : 5; }}
static struct S{i} gl_{f}, ar_{f}[2];
static long fi_{f}(int a, long b, double c, _Bool d, unsigned char e) {{ return a + b * 3 + (long)c * 5 + d * 7 + e * 11; }}
long ctx_{f}({P}* p, long v, const {P}* q)
{{
    static const int ix[8] = {{ 3, 1, 4, 1, 5, 9, 2, 6 }};
    long r = 0;
    if (p->{n}) r += 1;
    if (!p->{n}) r += 2;
    while (p->{n}) {{ r += 4; break; }}
    for (; p->{n};) {{ r += 8; break; }}
    if (p->{n} && (v & 1)) r += 16;
    if ((v & 1) || p->{n}) r += 32;
    r += (p->{n} && v) * 64 + (v || p->{n}) * 128 + !p->{n} * 256 + !!p->{n} * 512;
    switch (p->{n}) {{ case 0: r += 1024; break; case 1: r += 2048; break; case 5: r += 4096; break; default: r += 8192; }}
    r += (p->{n} == v) + (p->{n} < v) * 3 + (p->{n} > 2) * 5 + (p->{n} != q->{n}) * 7 + (0 <= p->{n}) * 9 + (p->{n} >= -1) * 11;
    double d = p->{n}; float fl = p->{n}; __int128 w = p->{n}; long double ld = p->{n};
    r += (long)(d / 3) + (long)(fl / 1024) + (long)(w >> 3) + (long)(ld / 7);
    int a = p->{n}; short b = p->{n}; unsigned char c = p->{n}; _Bool e = p->{n}; unsigned long ul = p->{n}; unsigned ui = p->{n};
    r ^= a + b * 3L + c * 5L + e * 7L + (long)(ul * 9) + ui * 11L;
    r += ix[p->{n} & 7] + (v << (p->{n} & 31)) + (v >> (p->{n} & 63)) + (p->{n}, p->{n}) + (v & 2 ? p->{n} : 7) + (v & 4 ? q->{n} : p->{n}) + (long)(v & 1 ? 1.5 : p->{n});
    r += fi_{f}((int)p->{n}, p->{n}, p->{n}, p->{n}, p->{n});
    r += _Generic(+p->{n}, int: 1, unsigned: 2, long: 3, unsigned long: 4) * 100 + sizeof(p->{n} + 0) * 1000 + sizeof(__typeof__(p->{n} << 1));
    r += (long)(p->{n} * 3u) - (long)(p->{n} / 3) + (long)(p->{n} % 5) + (long)~p->{n} - (long)-(long)p->{n} + (long)(p->{n} ^ v) + (long)(p->{n} | q->{n});
    p->{n} |= v & 6; r += p->{n}; p->{n} &= v | 1; r += p->{n}; p->{n} ^= 3; r += p->{n}; p->{n} <<= v & 3; r += p->{n}; p->{n} >>= 1; r += p->{n};
    p->{n} *= 3u; r += p->{n}; p->{n} /= (v & 7) + 1; r += p->{n}; p->{n} -= 2u; r += p->{n}; p->{n} %= 7; r += p->{n};
    r += (p->{n} = q->{n}); r += (long)(p->{n} += 1u) * 2 + p->{n}; r += p->{n}++; r += --p->{n}; r += p->{n}--; r += (long)(p->{n} = 3.75);
    gl_{f}.{n} = v; ar_{f}[v & 1].{n} = p->{n}; ar_{f}[!(v & 1)].{n} = gl_{f}.{n}; r += gl_{f}.{n} + ar_{f}[0].{n} * 3L + ar_{f}[1].{n} * 5L;
    struct S{i} lo = *(const struct S{i}*)q; lo.{n} = p->{n}; if (lo.{n}) r += 17; *({P}*)p = lo; r += (lo.{n} ? lo.{n} : v);
    {P}* pp = p; r += pp->{n} + (*pp).{n};
    return r;
}}'''.format(f=f,P=P,n=x.name,t=x.ty,c=c,i=i)
            t.append(s)
    # initializers, by name so that unions behave: at most one member of each union is hard to know, so use only top scalars without anon
    simple=not any('{' in b for b in body)
    vals=[(x,R.getrandbits(x.w) if x.bf else R.randint(0,100)) for x in mem if not getattr(x,'arr',False) and (x.bf or x.ty!='char*')]
    if simple and vals:
        ini=', '.join('.%s = %s'%(x.name,('(%s)%dUL'%(x.ty,v)) if x.bf else str(v)) for x,v in vals)
        t.append('struct S%d g%d = { %s };'%(i,i,ini))
        if not fam:
            pos=all(not getattr(x,'arr',False) and (x.bf or x.ty!='char*') for x in mem)
            if pos:
                row=lambda: '{ '+', '.join(str(R.randint(0,1) if x.bf and x.w<8 else R.randint(0,100)) for x in mem)+' }'
                t.append('struct S%d ga%d[] = { %s, %s, %s };\nunsigned long gn%d = sizeof(ga%d);'%(i,i,row(),row(),row(),i,i))
            t.append('void loc_%d(struct S%d* o, long v) { struct S%d s = { %s }; %s *o = s; }'%(i,i,i,', '.join('.%s = (%s)v'%(x.name,x.ty) for x,_ in vals),'s.%s ^= 1;'%[x for x in mem if x.bf][0].name))
            t.append('long byv_%d(struct S%d s) { return %s; }'%(i,i,' + '.join('(long)s.%s'%x.name for x in mem if x.bf)))
        h.append('extern struct S%d g%d;'%(i,i))
    table.append((i,mem,simple and bool(vals),fam,vol))
open(out+'/h.h','w').write('\n'.join(h)+'\n'); open(out+'/t.c','w').write('\n'.join(t)+'\n')
# harness
m=['''#define _GNU_SOURCE
#include "h.h"
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <setjmp.h>
#include <sys/mman.h>
static sigjmp_buf jb; static unsigned faults;
static void on(int s) { (void)s; siglongjmp(jb, 1); }
static unsigned char* pg; // three pages; the middle one is open
static unsigned long H = 14695981039346656037UL;
static void mix(const void* p, unsigned long n) { const unsigned char* c = p; for (unsigned long i = 0; i < n; i++) { H = (H ^ c[i]) * 1099511628211UL; }
#ifdef TRACE
    printf("m"); for (unsigned long i = 0; i < n; i++) { printf(" %02x", c[i]); } printf("\\n");
#endif
}
static void val(long v) { mix(&v, 8);
#ifdef TRACE
    printf("v %lx\\n", v);
#endif
}
typedef struct { const char* name; void* get, *set, *con, *upd, *tst, *ctx; unsigned size, lo, hi, own, vol; } F; // the run is [lo, hi), own its first byte
static void run1(const F* f, unsigned char* o, int whole)
{
    static const long vs[] = { 0, -1, 1, 0x5555555555555555L, 0x123456789abcdefL, 1L << 34, 3L << 51 };
    for (int k = 0; k < 7; k++)
    {
        val(((long (*)(void*))f->get)(o));
        val(((long (*)(void*, long))f->set)(o, vs[k]));
        val(((long (*)(void*))f->get)(o)); val(((int (*)(void*))f->tst)(o));
        val(((long (*)(void*, long))f->upd)(o, vs[k]));
        ((void (*)(void*))f->con)(o); val(((long (*)(void*))f->get)(o));
        static unsigned char other[4096]; memset(other, k * 0x3b, sizeof(other)); if (whole) ((long (*)(void*, long))f->set)(o, vs[k]); if (whole) val(((long (*)(void*, long, void*))f->ctx)(o, vs[k] ^ (k * 6), other));
    }
}
static void test(const F* f)
{
    // The whole object in the page, all bytes compared.
    unsigned char* o = pg + 4096 + 512;
    for (int k = 0; k < 2; k++) { memset(pg + 4096, k ? 0xa7 : 0, 4096); run1(f, o, 1); for (unsigned b = 0; b < 1024; b++) { if (b - 512 >= f->size) { if (pg[4096 + b] != (k ? 0xa7 : 0)) { printf("outside %s\\n", f->name); break; } } } mix(o, f->size); }
    for (int side = 0; side < 2; side++)
    {
        o = side == 0 ? pg + 4096 - f->lo : pg + 8192 - f->hi;
        if (sigsetjmp(jb, 1) == 0) { run1(f, o, 0); }
        else { faults++; printf("fault %s %s [%u, %u)\\n", f->name, side ? "behind" : "before", f->lo, f->hi); }
    }
}
#define SPAN(S, M, T, FIRST, LAST) do { S* const s = (S*)buf; memset(buf, 0, sizeof(buf)); s->M = (T)-1L; for (FIRST = 0; FIRST < sizeof(buf) && buf[FIRST] == 0; FIRST++) { } for (LAST = sizeof(buf); LAST > 0 && buf[LAST - 1] == 0; LAST--) { } } while (0)
''']
calls=[]
for (i,mem,simple,fam,vol) in table:
    b=['static void s%d(void) { static unsigned char buf[4096]; unsigned lo, hi, b, e;'%i]
    if simple: b.append('mix(&g%d, sizeof(struct S%d));'%(i,i))
    if simple and not fam:
        pos=all(not getattr(x,'arr',False) and (x.bf or x.ty!='char*') for x in mem)
        if pos: b.append('{ extern struct S%d ga%d[]; extern unsigned long gn%d; mix(ga%d, gn%d); val((long)gn%d); }'%(i,i,i,i,i,i))
        b.append('{ extern void loc_%d(struct S%d*, long); extern long byv_%d(struct S%d); static struct S%d o[3]; for (int k = 0; k < 3; k++) { loc_%d(&o[k], k * 0x3333333333333333L); val(byv_%d(o[k])); %s } }'%(i,i,i,i,i,i,i,' '.join('val((long)o[k].%s);'%x.name for x in mem if x.bf)))
    for a,x in enumerate(mem):
        if not x.bf: continue
        # neighbours: any member of another location which lies wholly before or behind; ones that overlap (unions) don't count
        b.append('{ unsigned f0, f1; SPAN(struct S%d, %s, %s, f0, f1); lo = 0; hi = sizeof(struct S%d) > f1 ? sizeof(struct S%d) : f1;'%(i,x.name,x.ty,i,i))
        for y in mem:
            if y is x or y.loc==x.loc: continue
            if any(u in y.path and y.path[u]!=v for u,v in x.path.items()): continue
            if y.bf: b.append('SPAN(struct S%d, %s, %s, b, e);'%(i,y.name,y.ty))
            else: b.append('b = offsetof(struct S%d, %s); e = b + sizeof(((struct S%d*)0)->%s);'%(i,y.name,i,y.name))
            b.append('if (e <= f0 && e > lo) { lo = e; } if (b >= f1 && b < hi) { hi = b; }')
        if fam: b.append('b = offsetof(struct S%d, z); if (b >= f1 && b < hi) { hi = b; }'%i)
        f='%d_%s'%(i,x.name)
        b.append('extern long get_%s(), set_%s(), con_%s(), upd_%s(), tst_%s(), ctx_%s(); const F f = { "%s", (void*)get_%s, (void*)set_%s, (void*)con_%s, (void*)upd_%s, (void*)tst_%s, (void*)ctx_%s, sizeof(struct S%d), lo, hi, f0, %d }; test(&f); }'%((f,)*13+(i,int(vol))))
    b.append('}'); m.append('\n'.join(b)); calls.append('s%d();'%i)
m.append('int main(void) { pg = mmap(0, 12288, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); mprotect(pg + 4096, 4096, PROT_READ | PROT_WRITE); struct sigaction a = { .sa_handler = on }; sigaction(SIGSEGV, &a, 0); sigaction(SIGBUS, &a, 0);')
for c in calls: m.append('H = 14695981039346656037UL; %s printf("%s %%lx\\n", H);'%(c,c[:-3]))
m.append('printf("%u faults\\n", faults); return 0; }')
open(out+'/m.c','w').write('\n'.join(m)+'\n')
