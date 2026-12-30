# Two clocks: a stored prototype is read while a held-back body is, and a tag stands before, between or behind the two, of the same kind or another.
import itertools,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
D=sys.argv[1:]; W='/tmp/ob/c/'; subprocess.run(['mkdir','-p',W])
P=['int p(struct T *a);','int p(int (*g)(struct T *), struct T *a);','struct R *p(struct T *a, char (*q)[sizeof(struct T *)]);','int p(struct T { long l[5]; } *a);']
TAG=['struct T;','struct T { char c[7]; };','union T { char c[3]; };','enum T { TE };','struct Q { struct T *in; };']
BODY=['return __builtin_types_compatible_p(__typeof__(&p), %s) + 2;','struct T *x = 0; return __builtin_types_compatible_p(__typeof__(&p), %s) + (x == 0);','return sizeof(p(ARGS)) + __builtin_types_compatible_p(__typeof__(&p), %s);','struct T { char c[9]; } x; return sizeof x * 10 + __builtin_types_compatible_p(__typeof__(&p), %s);','struct T { char c[9]; } *x = 0; p(ARGL); return sizeof *x + __builtin_types_compatible_p(__typeof__(&p), %s);']
TY=['int (*)(struct T *)','int (*)(int (*)(struct T *), struct T *)','struct R *(*)(struct T *, char (*)[8])','int (*)(struct T *)']
AR=['0','0, 0','0, 0','0']; AL=['(void *)x','0, (void *)x','(void *)x, 0','(void *)x']
H=['static inline int h(void) { %s }','static inline __attribute__((always_inline)) int h(void) { %s }','int h(void) { %s }','static int h(void) { %s }']
U=[]
for (i,p),t,(b,body),hd in itertools.product(enumerate(P),TAG,enumerate(BODY),H):
    h=hd%(body.replace('ARGS',AR[i]).replace('ARGL',AL[i]).replace('%s',TY[i]))
    for order in ('PBT','PTB','TPB','PBTP','PTBP'):
        m={'P':p,'B':h,'T':t}; U.append(' '.join(m[c] for c in order)+' int k(void) { return h(); } struct T1 { int a; }; int p2; ')
defs=['','int p(struct T *a) { return 0; }']
def rc(c): return subprocess.run(c,capture_output=True,text=True)
def one(a):
    n,t=a; f=W+'%d'%n; 
    open(f+'.c','w').write(t+'int printf(const char *, ...); int main(void) { printf("%d\\n", k()); return 0; }\n'); open(f+'p.c','w').write('long p(void) { return 0; }\n')
    rc(['clang','-c',f+'p.c','-o',f+'p.o']); c=rc(['clang','-w',f+'.c',f+'p.o','-o',f+'.cl']).returncode==0; g=rc(['gcc','-w','-c',f+'.c','-o',f+'.g']).returncode==0
    if c!=g: return t,'differ',[]
    want=rc([f+'.cl']).stdout if c else None; r=[]
    if c:
        rc(['gcc',f+'.g',f+'p.o','-o',f+'.gx']); 
        if rc([f+'.gx']).stdout!=want: return t,'differ',[]
    for d in D:
        for x in (['buster-cc'],['buster-opt','--wf-opt','-O2']):
            q=rc([d+'/'+x[0]]+x[1:]+['-w','-c',f+'.c','-o',f+'.o']); ok=q.returncode==0
            if ok!=c: r.append((d,x[0],'accepts' if ok else q.stderr.split('\n')[0]))
            elif c:
                rc(['clang',f+'.o',f+'p.o','-o',f+'.x']); v=rc([f+'.x']).stdout
                if v!=want: r.append((d,x[0],'%s want %s'%(v.strip(),want.strip())))
    return t,'valid' if c else 'invalid',r
with ThreadPoolExecutor(4) as ex: R=list(ex.map(one,enumerate(sorted(set(U)))))
from collections import Counter
print(len(R),Counter(x[1] for x in R))
for d in D:
    for x in ('buster-cc','buster-opt'):
        b=[(t,y[2]) for t,_,r in R for y in r if y[:2]==(d,x)]; print(d,x,'bad',len(b)); [print('   ',y[1],'::',y[0][:260]) for y in b[:4]]
print('-- by kind')
import re
for d in D:
    for x in ('buster-cc','buster-opt'):
        c=Counter(); ex={}
        for t,s,r in R:
            for y in r:
                if y[:2]==(d,x):
                    second=len(re.findall(r'\bp\((?:struct T|int \(\*g\))',t))>1
                    k=(s,'accepts' if y[2]=='accepts' else ('value' if 'want' in y[2] else 'refuses'),'two prototypes' if t.count(' p(')+t.startswith('int p(')+t.count('*p(')>=2 and re.search(r'\} (?:int|struct R \*) ?p\(',t) else 'one','other kind' if ('union T' in t or 'enum T' in t) else 'same kind'); c[k]+=1; ex.setdefault(k,(y[2],t))
        print(d,x); [print('  ',k,n,ex[k][0][:90],'::',ex[k][1][:300]) for k,n in sorted(c.items())]
