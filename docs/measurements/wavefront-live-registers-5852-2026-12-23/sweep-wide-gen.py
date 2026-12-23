# buster#5852: assignments, compound assignments, ++, --, shifts, divisions, conversions, __int128, long double, atomic,
# bit-field, struct, vector and subscript operands with 0 to 12 operands waiting. gen.py PART PARTS > x.c
import sys
part, parts = int(sys.argv[1]), int(sys.argv[2])
T = {'i':'int','u':'unsigned','c':'signed char','us':'unsigned short','l':'long','ul':'unsigned long','b':'_Bool','d':'double','f':'float','q':'__int128','uq':'unsigned __int128','ld':'long double','ai':'_Atomic int','al':'_Atomic long'}
srcs = ['3','vi / vj','vi << vj','vl % vj','(vl >> (vi & 3))','vq / vj','(vq ^ (wq & vq))','(int)(vq / wq)','vd * 0.5','vld','sel(vi, vj)','ga[vi / vj]','(vi ? vj : vi)','(vi && vl / vj)','vs.w','ni++','(*pc)--','nd--','nb++']
asg = ['=','+=','-=','*=','/=']; iasg = ['%=','<<=','>>=','&=','|=','^=']
isfp = lambda k: k in ('d','f','ld')
places = {'glob':'g_%s','ptr':'(*p_%s)','arr':'a_%s[k]'}
E = []
for k in T:
    for pk, pl in places.items():
        L = pl % k
        for s in srcs:
            fps = s in ('vd * 0.5','vld','nd--')
            for o in asg + ([] if isfp(k) or fps else iasg):
                sh = o in ('<<=','>>=')
                if k == 'b' and sh: continue
                if k in ('ai','al') and (fps or ('vq' in s and 'int' not in s)): continue # refused by name
                E.append((k, f'({L} {o} {"(" + s + ") % 7 + 1" if sh or o == "%=" else s})'))
        if k not in ('ai','al') or True:
            for u in ('(++%s)','(%s--)'): E.append((k, u % L))
for L in ('gb.x','gb.u','(*pb).x','gb.w'):
    for s in ('3','vi / vj','vi << vj','vq / vj','vd * 0.5'):
        for o in ('=','+=','*=','/='): E.append(('bf', f'({L} {o} {s})'))
    for u in ('(++%s)','(%s--)'): E.append(('bf', u % L))
E += [('ch', '(' + ' = '.join(['g_i','g_l','g_c','g_d','a_i[k]','(*p_l)','g_us'][:n]) + f' = {s})') for n in range(1,8) for s in ('vi / vj','vi << vj','vi + vj','sel(vi, vj)')]
E += [('st', s) for s in ('((gs = *ps).a / vj)','((gs = ms(vi)).b << vj)','((g3 = *p3).c[vi / vj])','((gv = gv * wv)[vi / vj])','((gv + (gv ^ (wv & gv)))[1])','((vi ? gs : *ps).a % vj)','(gz = gz * 2.0, __real__ gz)','(__real__ (gz + (wz = gz)))')]
E += [('ex', s) for s in ('(vi / vj)','(vi % vj)','(vl << vj)','(vl >> vj)','(vu / 3)','(vq / vj)','(vq % wq)','(vq << vj)','(vq ^ (wq ^ (gq & vq)))','((long)(vq * wq) >> vj)','(vq < wq)','(int)vd','(double)vq','(unsigned long)vd','(vld * vi)','(vd < vld)','(!vq)','(-vq)','(~wq)','ga[vi / vj]','ps[vi / 9].b','(ga + 1)[vi % 3]','(vi % 3)[ga]','(*(ga + vi / vj))','gm[vi % 2][vj % 2]','(&ga[vi % 4] - &ga[vj % 2])','(vi ? vl / vj : vl << vj)','(vi / vj || vl)','({ int z = vi / vj; z << 1; })','(int){vi / vj}','sel(vi / vj, vl << 1)','(long)(vq = wq, vq += vd)','fp(vi)','fps[vi % 2](vj)')]
# n operands wait to the left of E; kinds of waiting operand: int value, long value, __int128, long double or double
W = {'int': ['((vj | %d) * ','((vi & %d) + ','((vu ^ %d) - ','((vj + %d) ^ '], 'mix': ['((vl | %d) - ','((vq + %d) ^ ','((vu ^ %d) + ','((wq | %d) & '], 'fp': ['((vd + %d) - ','((vld * %d) + ','((vf + %d) + ','((vi + %d) * ']}
print('''#include <stdio.h>
#include <signal.h>
#include <setjmp.h>
typedef struct { unsigned long w : 40; int x : 7; unsigned u : 11; } B; typedef struct { long a; int b; } S; typedef struct { int c[9]; } S3;
typedef int V __attribute__((vector_size(16)));
B gb, *pb = &gb, vs = {2}; S gs, as[2] = {{9, 4}, {70, 5}}, *ps = as; S3 g3, s3 = {{1,2,3,4,5,6,7,8,9}}, *p3 = &s3; V gv, wv = {3,5,7,9}; _Complex double gz, wz;
int k, vi, vj, ni; signed char nc, *pc = &nc; double nd; _Bool nb; long vl; unsigned vu; __int128 vq, wq, gq; double vd; float vf; long double vld; int ga[8] = {1,2,4,8,16,32,64,128}; int gm[2][2] = {{1,2},{3,4}};
int sel(int a, long b) { return a * 5 - (int)b; } int fp(int a) { return a + 1; } int (*fps[2])(int) = {fp, fp}; S ms(int a) { S s = {a, a + 1}; return s; }
static sigjmp_buf jb; static void on(int s) { siglongjmp(jb, s); }
''')
for k, t in T.items(): print(f'{t} g_{k}, a_{k}[4], *p_{k} = &g_{k};')
print('static void reset(void) { k = 1; ni = 4; nc = 3; nd = 6.5; nb = 0; vi = 17; vj = 5; vl = 1234567; vu = 77; vq = ((__int128)3 << 70) + 9; wq = ((__int128)1 << 66) + 5; gq = 7; vd = 2.5; vf = 1.5f; vld = 3.25L; gb.w = 5; gb.x = 6; gb.u = 7; gs = as[0]; g3 = s3; gv = wv; gz = 1.5; wz = 2;')
for k in T: print(f' g_{k} = a_{k}[1] = {1 if k == "b" else 9};')
print('} static void state(void) { printf(" %ld %d %d %d %ld %d %d %a %a %ld %ld", (long)gb.w, gb.x, gb.u, g3.c[3], gs.a, gs.b, gv[3], __real__ gz, __real__ wz, (long)vq, (long)gq);')
for k in T: print(f' printf(" %a %a", (double)g_{k}, (double)a_{k}[1]);')
print(' printf("\\n"); }')
names = []; n = 0
for kind, e in E:
    for wn, w in W.items():
        for depth in range(13):
            if wn != 'int' and depth not in (1, 2, 3, 4, 6, 9): continue
            n += 1
            if n % parts != part: continue
            e1 = f'(long)({e} != 7)' if kind == 'ld' and wn != 'fp' and depth else f'(long){e}' if wn != 'fp' and depth else e
            pre = ''.join(w[(depth - i) % 4] % (i + 1) for i in range(depth))
            if wn == 'fp': pass
            print(f'static void t{n}(void) {{ double r = (double)({pre}{e1}{")" * depth}); printf("%a", r); state(); }}')
            names.append((n, f'{kind} {wn} depth {depth} {e}'))
for i in range(0, len(names), 500):
    print(f'static void r{i}(void) {{')
    for m, d in names[i:i+500]: print(f'reset(); printf("{m} "); {{ int s = sigsetjmp(jb, 1); if (s == 0) t{m}(); else printf("signal %d\\n", s); }}')
    print('}')
print('int main(void) { signal(SIGSEGV, on); signal(SIGFPE, on); signal(SIGILL, on); signal(SIGBUS, on);' + ' '.join(f'r{i}();' for i in range(0, len(names), 500)) + ' return 0; }')
open(f'names{part}.txt','w').write(''.join(f'{m}\t{d}\n' for m, d in names))
