# Every form of an assignment, compound assignment, ++ and -- used as an operand, compared between compilers. gen.py PART PARTS > x.c
import sys
X = {'vi':'-2000000001','vu':'4000000001u','vl':'-9000000000000000001','vul':'0xc000000000000401ul','vf':'1e-40f','vc':'-128','vb':'1','vld':'0x1.0000000000001p64L','vq':'0'}
part, parts = int(sys.argv[1]), int(sys.argv[2])
T = {'d':'double','f':'float','b':'_Bool'}
S = {'vi':'int','vu':'unsigned','vl':'long','vul':'unsigned long','vd':'double','vf':'float','vc':'signed char','vb':'_Bool','vld':'long double','vq':'__int128'}
srcs = list(S) + ['2','0.5','vs.w','gi(2)','(vi | 1)','(vd * 2)']
places = {'glob':'g_%s','ptr':'(*p)','mem':'m->x','loc':'x','arr':'a_%s[k]'}
ops = [f'%s {o} {s}' for o in ('=','+=','-=','*=','/=') for s in srcs] + ['++%s','--%s','%s++','%s--']
ctx = ['1 + (E)','(E) + 1','jv * 3 - (E)','(jd * 2) + (E)','(E) + (O += 2)','(E) - (P = 3)','(P = 3) - (E)','J++ + (E)','(E) < jd',
       '((jv | 1) * ((ju | 1) - (E)))','((jv | 1) * ((ju | 1) + ((jl | 1) * (E))))','(E) * gi(3)','gi(3) - (E)','gd(E, jv * 2)',
       '((E) || (O = 0)) + 1','-(E) * 2','(D++) + (E)','(E) ? (E2) : 5','(H += 3) - (E)','(double)(E) + (F++)']
print('''#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include <signal.h>
typedef struct { unsigned long w : 40; int n; } W;
''')
for k,t in T.items():
    print(f'typedef struct {{ int pad; {t} x; }} M_{k}; {t} g_{k}, a_{k}[4], l_{k}; M_{k} s_{k};')
for k,t in S.items(): print(f'{t} {k} = {X.get(k, '2')};')
print('''W vs = {0x9000000001, 1}; int jv = 5, J; unsigned ju = 6; long jl = 3, P; double jd = 1.25, O, D; short H; float F; int k = 1;
int ga[8] = {1, 2, 4, 8, 16, 32, 64, 128};
int gi(int v) { return v; } double gd(double a, int b) { return a * 16 + b; }
static volatile double zero; static sigjmp_buf jb; static void on(int s) { siglongjmp(jb, s); }
static void reset(void) { vq = 5; vq <<= 64; vd = zero / zero; J = 4; P = 9; O = 0.5; D = 2.5; H = 7; F = 3.5f; }
''')
names = []
n = 0
for tk,t in T.items():
    for pk,pl in places.items():
        L = pl % tk if '%' in pl else pl
        for op in ops:
            if tk == 'b' and op.startswith('--') : pass
            for ci,c in enumerate(ctx):
                n += 1
                if n % parts != part: continue
                e = op % L
                e2 = f'O + 1'
                body = c.replace('E2', '@').replace('E', e).replace('@', e2)
                sig = {'glob':'void','ptr':f'{t} *p','mem':f'M_{tk} *m','loc':'void','arr':'void'}[pk]
                obj = {'glob':f'g_{tk}','ptr':'*p','mem':'m->x','loc':'x','arr':f'a_{tk}[1]'}[pk]
                pre = f'{t} x = 7;' if pk == 'loc' else f'{obj} = 7;'
                arg = {'glob':'','ptr':f'&g_{tk}','mem':f'&s_{tk}','loc':'','arr':''}[pk]
                print(f'void t{n}({sig}) {{ {pre} double r = {body}; double o = {obj}; printf("%a %a %d %ld %a %a %d %a\\n", r, o, J, P, O, D, H, (double)F); }}')
                names.append((n, arg, f'{t} {pk} {op} | {c}'))
print('int main(void) { signal(SIGSEGV, on); signal(SIGFPE, on); signal(SIGILL, on); signal(SIGBUS, on);')
print('\n'.join(f'c{n}();' for n in ()))
print('extern void run_all(void); run_all(); return 0; }')
chunk = 500
fs = []
for i in range(0, len(names), chunk):
    fs.append(f'r{i}')
    print(f'void r{i}(void) {{')
    for n,arg,d in names[i:i+chunk]:
        print(f'reset(); printf("{n} "); {{ int s = sigsetjmp(jb, 1); if (s == 0) t{n}({arg}); else printf("signal %d\\n", s); }}')
    print('}')
print('void run_all(void) {' + ' '.join(f'{f}();' for f in fs) + ' }')
with open(f'names{part}.txt','w') as f:
    f.write(''.join(f'{n}\t{d}\n' for n,a,d in names))
