#!/usr/bin/env python3
"""Parameters that are vectors and ask for an alignment (#6624 x #5573): address modulo the alignment, _Alignof, every lane, in callers
and callees that clang and we compile in every pairing. Usage: paramvec.py CC OPT"""
import subprocess,sys,os,itertools,concurrent.futures as cf,tempfile
CC,OPT=sys.argv[1:3]; D=tempfile.mkdtemp(prefix='pv',dir=os.path.dirname(os.path.abspath(sys.argv[0])))
CON={'clang':['clang','-w','-O1'],'cc':[CC],'opt':[OPT,'-O2'],'wfopt':[OPT,'-O2','--wf-opt']}
def vec(t,b): return f'{t} __attribute__((vector_size({b})))'
SZ={'signed char':1,'short':2,'int':4,'float':4,'double':8,'long':8}
def prog(t,b,al,sp,shape):
    n=b//SZ[t]; k=min(n,1024); A=f'__attribute__((aligned({al})))' if al else ''
    hdr=f'''typedef {t} T;
typedef T V __attribute__((vector_size({b})));
{'typedef V VA '+A+';' if al else 'typedef V VA;'}
int printf(const char*, ...);
#define LANES {n}
static inline V make(int s) {{ V v; for (int i = 0; i < LANES; i += 1) v[i] = (T)(s + i * 3); return v; }}
'''
    P={'attr_after':f'V p {A}','attr_before':f'{A} V p','typedef':'VA p','direct':f'{t} __attribute__((vector_size({b}))) p {A}','direct_after':f'{t} p __attribute__((vector_size({b}))) {A}','both':f'VA p __attribute__((aligned({al or 16})))'}[sp]
    al2=al or 1
    body=f'''{{
    long s = 0;
    unsigned long a = (unsigned long)&p;
    __asm__("" : "+r"(a));
    for (int i = 0; i < LANES; i += 1) s = s * 7 + (long)p[i];
    p[LANES - 1] = (T)5;
    p += q;
    return (s & 0xFFFFFF) * 1000 + (long)(a % (_Alignof(p) == {al2}ul || {al2}ul == 1 ? _Alignof(p) : 1ul) == 0) * 100 + (long)p[LANES - 1] % 10 + (long)_Alignof(p) * 1000000000l + x;
}}
'''
    pre='int x0, int x1, int x2, ' if shape!='stack' else ''.join(f'V s{i}, ' for i in range(8))+''.join(f'long g{i}, ' for i in range(7))
    args='1, 2, 3, ' if shape!='stack' else ''.join(f'make({i}), ' for i in range(8))+''.join(f'{i}, ' for i in range(7))
    if shape=='kr':
        dec=f'long f();\n'; ps={'attr_after':f'V p {A};','attr_before':f'V p {A};','typedef':'VA p;','direct':f'{t} __attribute__((vector_size({b}))) p {A};','direct_after':f'{t} p __attribute__((vector_size({b}))) {A};','both':f'VA p __attribute__((aligned({al or 16})));'}[sp]
        fn=f'long f(x0, x1, x2, p, q, x)\nint x0, x1, x2, x;\n{ps}\nV q;\n'+body
    elif shape=='variadic':
        dec=f'long f({pre}{P}, V q, int x, ...);\n'; fn=f'long f({pre}{P}, V q, int x, ...)\n'+body
    else:
        dec=f'long f({pre}{P}, V q, int x);\n'; fn=f'long f({pre}{P}, V q, int x)\n'+body
    main='int main(void)\n{\n    V a = make(9);\n    V b = make(-4);\n    printf("%ld %ld\\n", f('+args+'a, b, 7), f('+args+'b + 1, a, 8));\n    return 0;\n}\n'
    if shape=='inline': return hdr+'static inline __attribute__((always_inline)) '+fn+main,None
    return hdr+fn,hdr+dec+main
def run(cmd,**k): return subprocess.run(cmd,capture_output=True,text=True,timeout=120,**k)
def go(k):
    n='_'.join(map(str,k)).replace(' ','-'); a,b=prog(*k); out=[]
    open(f'{D}/{n}_a.c','w').write(a)
    if b: open(f'{D}/{n}_b.c','w').write(b)
    ref=None
    for c in CON:
        for part in ('a','b') if b else ('a',):
            r=run(CON[c]+['-c',f'{D}/{n}_{part}.c','-o',f'{D}/{n}_{part}.{c}.o'])
            if r.returncode: out.append((c,part,r.returncode,r.stderr[:160]))
    if out: return k,out,0
    pairs=[(x,y) for x in CON for y in CON] if b else [(x,None) for x in CON]
    for x,y in pairs:
        e=f'{D}/{n}.{x}.{y}'; run(['clang','-no-pie',f'{D}/{n}_a.{x}.o']+([f'{D}/{n}_b.{y}.o'] if y else [])+['-o',e]); r=run([e]); os.remove(e); got=(r.returncode,r.stdout)
        if ref is None: ref=got
        elif got!=ref: out.append((x,y,ref,got))
    for f in os.listdir(D):
        if f.startswith(n+'_') and f.endswith('.o'): os.remove(f'{D}/{f}')
    return k,out,len(pairs)
K=[]
TYPES=eval(os.environ.get('TYPES','None')) or (('int',8),('double',8),('int',16),('signed char',16),('float',32),('short',64),('int',128),('signed char',4096))
for t,b in TYPES:
    for al in eval(os.environ.get('AL','(0,4,16,32,64,512,4096)')):
        for sp in os.environ.get('SP','attr_after,attr_before,typedef,direct,direct_after,both').split(','):
            for sh in ('regs','stack','variadic','kr','inline'): K.append((t,b,al,sp,sh))
if len(sys.argv)>3: K=[k for i,k in enumerate(K) if i%int(sys.argv[3])==0]
bad=pairs=0; kinds={}
with cf.ThreadPoolExecutor(8) as ex:
    for k,o,np in ex.map(go,K):
        pairs+=np
        if o:
            bad+=1; kinds.setdefault((k[0],k[1],k[2],k[4]),[]).append((k[3],o[0]))
print(len(K),'programs,',pairs,'pairings, different',bad)
for k,o in list(kinds.items())[:int(os.environ.get('N','30'))]: print(k,len(o),str(o[0])[:200])
