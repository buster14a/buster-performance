# Every form of an assignment, compound assignment, ++ and -- used as an operand, compared between compilers. gen.py PART PARTS > x.c
import sys
part, parts = int(sys.argv[1]), int(sys.argv[2])
T = {'d':'double','f':'float','b':'_Bool','c':'signed char','us':'unsigned short','i':'int','u':'unsigned','l':'long','ul':'unsigned long'}
S = {'vi':'int','vu':'unsigned','vl':'long','vul':'unsigned long','vd':'double','vf':'float','vc':'signed char','vb':'_Bool','vld':'long double','vq':'__int128'}
srcs = list(S) + ['2','0.5','vs.w','gi(2)','(vi | 1)','(vd * 2)']
places = {'glob':'g_%s','ptr':'(*p)','mem':'m->x','loc':'x','arr':'a_%s[k]'}
ops = [f'%s {o} {s}' for o in ('=','+=','-=','*=','/=') for s in srcs] + ['++%s','--%s','%s++','%s--']
ctx = ['((jv | 4) * ((jl | 3) - ((ju | 2) + ((jv | 1) * (E)))))', '((ju | 5) + ((jv | 4) * ((jl | 3) - ((ju | 2) + ((jv | 1) * (E))))))', '((jl | 6) - ((ju | 5) + ((jv | 4) * ((jl | 3) - ((ju | 2) + ((jv | 1) * (E)))))))', '((jv | 7) * ((jl | 6) - ((ju | 5) + ((jv | 4) * ((jl | 3) - ((ju | 2) + ((jv | 1) * (E))))))))', '((ju | 8) + ((jv | 7) * ((jl | 6) - ((ju | 5) + ((jv | 4) * ((jl | 3) - ((ju | 2) + ((jv | 1) * (E)))))))))', '((jl | 3) - ((ju | 2) + ((jv | 1) * ((E) + (O += 2)))))', '((jv | 4) * ((jl | 3) - ((ju | 2) + ((jv | 1) * ((E) + (O += 2))))))', '((ju | 5) + ((jv | 4) * ((jl | 3) - ((ju | 2) + ((jv | 1) * ((E) + (O += 2)))))))', '((jl | 6) - ((ju | 5) + ((jv | 4) * ((jl | 3) - ((ju | 2) + ((jv | 1) * ((E) + (O += 2))))))))', '((jl | 3) - ((ju | 2) + ((jv | 1) * ((P = 3) - (E)))))', '((jv | 4) * ((jl | 3) - ((ju | 2) + ((jv | 1) * ((P = 3) - (E))))))', '((ju | 5) + ((jv | 4) * ((jl | 3) - ((ju | 2) + ((jv | 1) * ((P = 3) - (E)))))))', '((jl | 6) - ((ju | 5) + ((jv | 4) * ((jl | 3) - ((ju | 2) + ((jv | 1) * ((P = 3) - (E))))))))']
print('''#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include <signal.h>
typedef struct { unsigned long w : 40; int n; } W;
''')
for k,t in T.items():
    print(f'typedef struct {{ int pad; {t} x; }} M_{k}; {t} g_{k}, a_{k}[4], l_{k}; M_{k} s_{k};')
for k,t in S.items(): print(f'{t} {k} = 2;')
print('''W vs = {2, 1}; int jv = 5, J; unsigned ju = 6; long jl = 3, P; double jd = 1.25, O, D; short H; float F; int k = 1;
int ga[8] = {1, 2, 4, 8, 16, 32, 64, 128};
int gi(int v) { return v; } double gd(double a, int b) { return a * 16 + b; }
static sigjmp_buf jb; static void on(int s) { siglongjmp(jb, s); }
static void reset(void) { J = 4; P = 9; O = 0.5; D = 2.5; H = 7; F = 3.5f; }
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
