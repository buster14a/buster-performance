# again_matrix.py BINDIR [SHOW]: expressions with holes, filled with uses of a name in front of, inside and behind a declaration
# that hides it, inside of contexts that read their text more than once. One function a unit; clang and gcc say what is right.
import subprocess, sys, os, itertools, tempfile
from concurrent.futures import ThreadPoolExecutor
B=sys.argv[1]; SHOW=int(sys.argv[2]) if len(sys.argv)>2 else 12
PRE='''int printf(const char *, ...); void *memcpy(void *, const void *, unsigned long);
enum { K = 2, L = 5 }; struct S { char c[3]; }; struct P { int a, b; }; struct A { int m[9][9]; int k; }; typedef int V4 __attribute__((vector_size(16)));
static int g[64]; static int id(int x) { return x; } static int two(int a, int b) { return a * 10 + b; } static int *pp(int *p, int n) { return p + n; }
static int va(int n, ...) { __builtin_va_list l; __builtin_va_start(l, n); int r = n; r = r * 7 + __builtin_va_arg(l, int); __builtin_va_end(l); return r; }
'''
OV='''__attribute__((overloadable)) static int ov(int a, int b) { return a * 10 + b; } __attribute__((overloadable)) static int ov(double a, int b) { return -b; }
__attribute__((overloadable)) static int ov(int *a, int b) { return b + 1000; }
'''
# @ and # are the holes, both of type int and small
T={'add':'(@) + (#)','comma':'((@), (#))','cond':'n ? (@) : (#)','cond0':'!n ? (@) : (#)','condq':'(@) ? (#) : 7','elvis':'(@) ?: (#)','and':'(@) && (#)','or':'(@) || (#)','sub':'a[@] + a[(#)]',
 'call':'two(@, #)','callv':'va(@, #)','ptrcall':'fp(@, #)','cast':'(int)(long)(@) + (char)(#)','voidp':'(int)sizeof(*(n ? a : (void *)(@ - @))) + (#)','voidp2':'(int)((char *)((n ? a : (void *)((@) * 0)) + 1) - (char *)a) + (#)',
 'null':'(n ? (int *)(void *)((@) * 0) : a) == 0 ? (#) : 1','literal':'((struct P){ @, # }).a','literal2':'((struct P){ .b = @, .a = # }).b','litarr':'((int[]){ @, #, 3 })[1]','litarrn':'(int)sizeof((int[]){ [@] = 1, # })','litd':'((int[9]){ [(#) % 9] = @ })[K]',
 'member':'(&(struct P){ @, # })->b','deref':'*(a + (@)) + *pp(a, #)','addr':'(int)(&a[@] - &a[#])','assign':'(x = (@)) + (#)','assignop':'(x += (@), x) + (#)','incdec':'(x = @, x++) + (#)','ptrsub':'(int)((a + (@)) - (a + (#)))',
 'sizeofe':'(int)sizeof((@) + 1L) + (#)','sizeoft':'(int)sizeof(int[@]) + (#)','sizeofvm':'(int)sizeof(int[(@) + n]) + (#)','sizeofarr':'(int)sizeof(char[@][#])','alignof':'(int)_Alignof(int[@]) + (#)',
 'generic':'_Generic((@), int: (#), default: 90)','genericp':'_Generic(n ? a : (void *)((@) * 0), int *: (#), void *: 91, default: 92)','generica':'_Generic((int (*)[@])0, int (*)[#]: 3, default: 4)','genericl':'_Generic((#), long: (@), default: (@))',
 'offsetof':'(int)__builtin_offsetof(struct A, m[(@) % 9][(#) % 9])','offsetofn':'(int)__builtin_offsetof(struct A, m[(@ + n) % 9][(#) % 9])','offsetofn2':'(int)__builtin_offsetof(struct A, m[(@ + n) % 9][(# + n) % 9])',
 'stmt':'({ int q = @; q + (#); })','stmt2':'({ (void)(@); int q = 1; q + (#); })','stmt3':'({ int q = 1, r = @; r + q + (#); })','stmtout':'({ @; }) + (#)','choose':'__builtin_choose_expr(1, (@), (#))','choose0':'__builtin_choose_expr(0, (@), (#))','choosec':'__builtin_choose_expr((@) > 100, 5, (#))',
 'constp':'(__builtin_constant_p(@) ? 1 : 1) + (#)','expect':'(int)__builtin_expect(@, #)','overflow':'__builtin_add_overflow(@, #, &x) + x','popcount':'__builtin_popcount(@) + __builtin_ctz((#) | 8)','types':'__builtin_types_compatible_p(int[@], int[#])',
 'atomicl':'__atomic_load_n(&a[@], 5) + (#)','atomica':'__atomic_fetch_add(&g[@], #, 5)','atomics':'(__atomic_store_n(&g[@], #, 5), g[1])','atomicx':'__atomic_exchange_n(&g[@], #, 5)','sync':'__sync_fetch_and_add(&g[@], #)','syncc':'__sync_val_compare_and_swap(&g[@], 0, #)',
 'atomicg':'(__atomic_load(&a[@], &x, 5), x + (#))','lockfree':'(int)__atomic_is_lock_free((@) * 0 + 4, &x) + (#)','alwaysfree':'(int)__atomic_always_lock_free(4, 0) + (@) + (#)','cas':'({ int e = @; __atomic_compare_exchange_n(&g[9], &e, #, 0, 5, 5); }) + (int)sizeof(struct S)',
 'vec':'((V4){ @, #, 3, 4 })[1]','veci':'v[(@) % 4] + (#)','memcpyb':'(__builtin_memcpy(&x, &a[@], 4), x) + (#)','strlen':'(int)__builtin_strlen("abc" + (@) * 0) + (#)','string':'"abcdefghijklmnopqrstuvwxyz"[@] + (#)','neg':'-(@) + ~(#) + !(@)','shift':'((@) << 1) + (64 >> (#) % 8)','cmp':'((@) < (#)) * 4 + ((@) == (#))',
 'abs':'__builtin_abs(-(@)) + (#)','ternnest':'n ? ((@) ? (#) : 1) : (#)','fnaddr':'(&two)(@, #)','fnderef':'(*fp)(@, #)','fnsel':'(n ? two : fp)(@, #)','lval':'(*(n ? &a[@] : &a[#]))','structret':'(n ? (struct P){ @, 1 } : (struct P){ #, 2 }).a',
}
TO={'ov':'ov(@, #)','ov2':'ov((@) * 0, #)','ov3':'ov(&a[@], #)','ov4':'ov(1.5, (@) + (#))'}
D='sizeof(enum { K = 3 })'; Q='sizeof(struct S { char c[7]; })'
F={'front':('(int)(K + %s - 4)'%D,'K'),'behind':('(int)%s'%D,'K'),'both':('K','(int)(K + %s)'%D),'after':('K + 1','(int)%s'%D),'tag':('(int)(sizeof(struct S) + %s)'%Q,'(int)sizeof(struct S)'),'tag2':('(int)sizeof(struct S)','(int)(%s + sizeof(struct S))'%Q),
 'twice':('(int)(K + %s - 4 + K)'%D,'(int)(L + sizeof(enum { L = 1 }) + L)'),'cast':('(int)(K + (enum { K = 3 })1)','(int)K'),'plain':('K','L'),'self':('(int)(K + sizeof(enum { K = K + 1 }) - 4 + K)','K'),'ment':('(int)sizeof(struct N *)','(int)sizeof(struct N { char c[9]; })'),'ment2':('(int)sizeof(struct N { char c[5]; })','_Generic((struct N *)0, struct N *: K, default: 88)'),'mention':('(int)sizeof(struct N *)','K'),'mention2':('K','(int)sizeof(struct N *)'),'self2':('K','(int)(sizeof(enum { K = K + 1 }) + K)')}
C={'value':'long r = (long)({E});','type':'__typeof__({E}) y = 1; long r = (long)sizeof({E}) * 100 + (long)y;','auto':'__auto_type y = {E}; long r = (long)y;','init':'int r[] = {{ {E}, K, {E} }}; r[0] = r[0] * 100 + r[1] * 10 + r[2];','sizevla':'long r = (long)sizeof(int[({E}) % 11 + 12]);',
 'typeofvm':'__typeof__((int (*)[({E}) % 11 + 12])0) y = 0, z = 0; long r = (long)(sizeof(*y) * 1000 + sizeof(*z));','autostruct':'__auto_type y = (struct {{ int a, b; }}){{ {E}, K }}; long r = y.a * 100L + y.b;','autotag':'__auto_type y = (struct S {{ int a, b; }}){{ {E}, K }}; struct S w = y; long r = w.a * 100L + w.b;','if':'long r = 0; if ({E}) r = K; else r = -K; r = r * 10 + K;',
 'for':'long r = 0; for (int i = 0; i < 2 + 0 * ({E}); i += 1 + 0 * ({E})) r = r * 3 + K;','switch':'long r = 0; switch ({E}) {{ case 0: r = 1; break; case 5: r = 2; break; default: r = 3; }} r = r * 10 + K;','sizeofst':'long r = (long)sizeof(({{ (void)({E}); int q = {E}; q + K; }})) * 100 + ({{ (void)({E}); int q = {E}; q + K; }});',
 'argval':'long r = two({E}, K);','ret':'long r = ({{ long q = {E}; q * 10 + K; }}); r = r * 10 + K;','nullof':'long r = (long)sizeof(*(n ? a : (void *)(long)(0 * ({E})))) * 10 + K;','genctl':'long r = _Generic({E}, int: K, long: K + 1, unsigned long: K + 2, default: 77);','mentblock':'long r = (long)({E}); {{ struct N *p = 0; struct N {{ int a; }} z; r = r * 10 + _Generic(p, struct N *: 1, default: 2); (void)z; }}','mentsize':'long r = (long)sizeof({E}); {{ struct N *p = 0; struct N {{ int a; }} z; r = r * 10 + _Generic(p, struct N *: 1, default: 2); (void)z; }}','autoptr':'__auto_type y = ({{ (void)({E}); struct M *p = 0; struct M {{ int a; }} q = {{ K }}; p = &q; *p; }}); struct M {{ char c[11]; }} w; long r = y.a * 100L + (long)sizeof w;','automent':'__auto_type y = (struct M *)(void *)(long)(0 * ({E})); struct M {{ int a; }} w = {{ K }}; y = &w; long r = y->a;','asm':'long r = 0; __asm__("" : "=r"(r) : "0"((long)({E})), "r"(K));'}
def unit(t,f,c):
    e=(T[t] if t in T else TO[t]).replace('@','\x01').replace('#','\x02').replace('\x01',F[f][0]).replace('\x02',F[f][1])
    body=C[c].replace('{{','\x03').replace('}}','\x04').replace('{E}',e).replace('\x03','{').replace('\x04','}')
    r='r[0]' if c=='init' else 'r'
    return PRE+(OV if t in TO else '')+'int main(void) { int n = 1, x = 4; int a[64]; for (int i = 0; i < 64; i += 1) a[i] = i * 3, g[i] = i + 1; int (*fp)(int, int) = two; V4 v = { 1, 2, 3, 4 }; (void)n; (void)x; (void)a; (void)fp; (void)v;\n'+body+' printf("%ld %d %d", (long)'+r+', (int)K, (int)sizeof(struct S)); return 0; }\n'
def run(cmd,src,out):
    r=subprocess.run(cmd+['-w','-c',src,'-o',out],capture_output=True,text=True)
    if r.returncode: return 'NO '+r.stderr.split('\n')[0][-90:]
    if subprocess.run(['clang',out,'-o',out+'x','-lm','-latomic'],capture_output=True).returncode: return 'LINK'
    try: q=subprocess.run(['timeout','-s','KILL','5',out+'x'],capture_output=True,text=True); return '%d %s'%(q.returncode,q.stdout)
    finally: os.unlink(out+'x')
def one(k):
    t,f,c=k; d=tempfile.mkdtemp(dir='/dev/shm'); s=d+'/a.c'; open(s,'w').write(unit(*k))
    a=run(['clang','-std=gnu17'],s,d+'/c'); b=a if t in TO else run(['gcc','-std=gnu17'],s,d+'/g')
    r=[run([B+'/buster-cc'],s,d+'/x'),run([B+'/buster-opt','--wf-opt','-O2'],s,d+'/y')]
    subprocess.run(['rm','-rf',d]); return k,a,b,r
keys=[k for k in itertools.product(list(T)+list(TO),F,C)]
if os.environ.get('PICK'): keys=[k for k in keys if all(w in '/'.join(k) for w in os.environ['PICK'].split())]
if os.environ.get('EVERY'): keys=keys[int(os.environ.get('FROM','0'))::int(os.environ['EVERY'])]
n={'agree':0,'differ':0,'both refuse':0,'taken':0,'cc':0,'opt':0}; shown=0; kinds={}
with ThreadPoolExecutor(4) as ex:
    for k,a,b,r in ex.map(one,keys):
        if a[:2]=='NO' and b[:2]=='NO': n['both refuse']+=1; n['taken']+=any(x[:2]!='NO' for x in r); continue
        if a!=b: n['differ']+=1; continue
        n['agree']+=1; bad=[r[0]!=a,r[1]!=a]; n['cc']+=bad[0]; n['opt']+=bad[1]
        if any(bad):
            kinds.setdefault(k[0],0); kinds[k[0]]+=1; kinds.setdefault(k[2],0); kinds[k[2]]+=1
            if shown<SHOW: shown+=1; print('BAD','/'.join(k),[a]+r)
print(len(keys),n); print(sorted(kinds.items(),key=lambda x:-x[1])[:24])
