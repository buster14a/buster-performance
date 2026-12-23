import random,sys
R=random.Random(int(sys.argv[1])); N=700
T=['int','unsigned','signed char','unsigned short','long','unsigned long','_Bool','double','float','__int128','long double','_Atomic int','_Atomic long']
isint=lambda t:t not in('double','float','long double')
# each statement uses an object it writes once; every other operand is one that no statement writes
cnt=[0]; fresh=[]
def ro(want_int):
    c=['ri','rj','ru','rl','rq','rs.a','rs.b','rb.x','rb.w','ra[ri & 3]','rp->a','call(ri, rj)','(ri ? rj : rl)','ra[ri / rj]','3','70000','rc','(rv + rv)[ri & 3]','(rv ^ (rv & rv))[1]']
    if not want_int: c+=['rd','rf','rld']
    return R.choice(c)
def obj():
    t=R.choice(T); i=len(fresh); k=R.choice(['g','p','a','m']); fresh.append(t)
    return t,{'g':f'w{i}','p':f'(*p{i})','a':f'a{i}[ri & 1]','m':f'(&w{i})[rz]'}[k]
def ex(d,want_int,bud):
    if d==0 or bud[0]<=0: return ro(want_int)
    bud[0]-=1; r=R.random()
    if r<0.30:
        o=R.choice(['+','-','*','&','|','^','<','==','>=']) if want_int else R.choice(['+','-','*','<','=='])
        a=ex(R.randint(0,1),want_int,bud); b=ex(d-1,want_int,bud)
        if R.random()<.2:a,b=b,a
        return f'({a} {o} {b})'
    if r<0.40: return f'((long){ex(R.randint(0,1),True,bud)} {R.choice(["/","%"])} ((int){ex(d-1,True,bud)} | 1))'
    if r<0.50: return f'((unsigned long){ex(R.randint(0,1),True,bud)} {R.choice(["<<",">>"])} ((int){ex(d-1,True,bud)} & 31))'
    if r<0.72:
        t,l=obj(); it=isint(t); e=ex(d-1,want_int or it,bud); o=R.choice(['=','=','+=','-=','&=','|=','^=']) if it else R.choice(['=','+=','-=','*='])
        if it: e=f'((int){e} & 1023)' if 'Atomic' in t or t in('signed char',) else f'((long){e} & 0xfffff)'
        s=f'({l} {o} {e})'
        return s if it or not want_int else f'({s} > 2)'
    if r<0.78:
        t,l=obj(); s=R.choice([f'(++{l})',f'({l}++)',f'(--{l})',f'({l}--)']); return s if isint(t) or not want_int else f'({s} < 9)'
    if r<0.84: return f'ra[(int){ex(d-1,True,bud)} & 7]'
    if r<0.88: return f'({ex(1,True,bud)} ? {ex(d-1,want_int,bud)} : {ex(1,want_int,bud)})'
    if r<0.91: return f'({ex(1,True,bud)} && {ex(d-1,True,bud)})'
    if r<0.94: return f'call((int){ex(d-1,True,bud)}, {ro(True)})'
    if r<0.96: return f'({{ long z = (long){ex(d-1,True,bud)}; z * 3; }})'
    if r<0.98: return f'(-(long){ex(d-1,True,bud)})' 
    return f'((__int128){ex(d-1,True,bud)} * rq)'
out=[]
for n in range(N):
    fresh.clear(); e=ex(R.randint(5,14),False,[22]); g=list(fresh)
    out.append(''.join(f'static {t} w{i}, *p{i}, a{i}[2];\n'.replace(f'w{i}',f'W{n}_{i}').replace(f'p{i}',f'P{n}_{i}').replace(f'a{i}[',f'A{n}_{i}[') for i,t in enumerate(g)))
    import re
    e=re.sub(r'\bw(\d+)\b',rf'W{n}_\1',e); e=re.sub(r'\bp(\d+)\b',rf'P{n}_\1',e); e=re.sub(r'\ba(\d+)\b',rf'A{n}_\1',e)
    out.append(f'static void f{n}(void) {{ '+' '.join(f'W{n}_{i} = A{n}_{i}[1] = 6; P{n}_{i} = &W{n}_{i};' for i in range(len(g)))+f' printf("%d %a", {n}, (double)({e}));'+''.join(f' printf(" %a %a", (double)W{n}_{i}, (double)A{n}_{i}[1]);' for i in range(len(g)))+' printf("\\n"); }\n')
print('''#include <stdio.h>
#include <signal.h>
#include <setjmp.h>
typedef int V __attribute__((vector_size(16)));
struct S { long a; int b; } rs = {5, 6}, *rp = &rs; struct { unsigned long w : 40; int x : 7; } rb = {77, 5}; V rv = {1, 2, 3, 4};
int ri = 17, rj = 5, rz; unsigned ru = 77; long rl = 1234567; __int128 rq = 99; signed char rc = -3; double rd = 2.5; float rf = 1.5f; long double rld = 3.25L; int ra[8] = {1, 2, 4, 8, 16, 32, 64, 128};
int call(int a, long b) { return a * 5 - (int)b; }
static sigjmp_buf jb; static void on(int s) { siglongjmp(jb, s); }
'''+''.join(out)+'int main(void) { signal(SIGSEGV, on); signal(SIGFPE, on); signal(SIGILL, on); signal(SIGBUS, on); int s;\n'+'\n'.join(f'if ((s = sigsetjmp(jb, 1)) == 0) f{n}(); else printf("\\n{n} signal %d\\n", s);' for n in range(N))+' return 0; }')
