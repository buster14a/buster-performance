# Places where text is read more than once, with a statement expression whose statements declare tags and enumerators, then locals and another
# statement that declares some. Prints what the marks' check says, and compares the values with clang's.
import subprocess,sys,itertools
D=sys.argv[1]; W='/tmp/mk/'
inner=['if (sizeof(enum { K = 7 }) > 3) s = K;','if (sizeof(struct S { char c[9]; }) == 9) s = sizeof(struct S); else s = 2;',
 'while (sizeof(enum { K = 5 }) > 3 && s < 9) s += K;','for (int i = sizeof(struct S { char c[3]; }); i < 5; i++) s += sizeof(struct S);',
 'for (int i = 0; i < 2; i++) if (sizeof(enum { K = 4 }) == 4) s += K;','if (a) for (int i = 0; i < (int)sizeof(struct S { char c[2]; }); i++) s += i + sizeof(struct S);',
 'switch (sizeof(struct S { char c[6]; })) case 6: s = sizeof(struct S);','do s += sizeof(enum { K = 3 }); while (s < 9 && K);',
 'if (sizeof(enum { K = 7 }) > 3) { int t = K; if (sizeof(struct S { char c[5]; })) s = t + sizeof(struct S); }',
 'if (sizeof(enum { K = 2 }) > 3) if (sizeof(enum { K = 6 })) for (int i = 0; i < K; i++) s += sizeof(enum { K = 8 }) + K;',
 '{ if (sizeof(enum { K = 7 }) > 3) s = K; }','int q = 3; if (sizeof(enum { K = 7 }) > 3) s = K + q;', 'if (sizeof(enum { K = 7 }) > 3) goto out; s = 4; out: s += 2;']
places=['int r = sizeof(char[({ int s = a; %s s; }) + 1]);','int r = sizeof(*(char (*)[({ int s = a; %s s; }) + 1])0);','char v[({ int s = a; %s s; }) + 1]; int r = sizeof v;',
 '__typeof__(({ int s = a; %s s; })) r = 5;','int r = _Generic(({ int s = a; %s s; }), int: 6, default: 7);','int r = ({ int s = a; %s s; });','int r = __builtin_choose_expr(0, ({ int s = a; %s s; }), 8);',
 'int r = __builtin_choose_expr(1, ({ int s = a; %s s; }), 8);','int r = 1 ? 9 : ({ int s = a; %s s; });','int r = 0 && ({ int s = a; %s s; });','int r = sizeof(({ int s = a; %s s; }));',
 'int r = __builtin_constant_p(({ int s = a; %s s; }));','int r = ({ __typeof__(({ int s = a; %s s; })) z = 4; z; });','int r = *(int[]){ ({ int s = a; %s s; }) };','int r = sizeof((int (*)[({ int s = a; %s s; }) + 1])0 + 1);',
 'int r = ((char (*)[({ int s = a; %s s; }) + 1])0 == 0) + 1;','int r = (int)sizeof(struct { int x; char y[sizeof(({ int s = a; %s s; }))]; });','int u[] = { 1, [sizeof(({ int s = a; %s s; }))] = 2 }; int r = sizeof u;']
after=['int y = 11; int z = 13; if (sizeof(struct S { char c[4]; }) == 4) z += sizeof(struct S); int w = 17; y += K;',
 'int y = 11, z = 12, w = 13; { int y = 5; if (sizeof(enum { K = 30 })) z += K + y; } y += K;',
 'int y = 11; for (int j = 0; j < 2; j++) if (sizeof(enum { K = 40 })) y += K; int z = 14, w = 15; z += K + sizeof(struct S);']
hd='#define AI static inline __attribute__((always_inline))\nenum { K = 1 }; struct S { char c[20]; };\nint printf(const char *, ...);\n'
n=bad=0; stale={}; T=[]
for (i,s),(j,p),(k,q) in itertools.product(enumerate(inner),enumerate(places),enumerate(after)):
    b='{ '+p.replace('%s',s)+' '+q+' return r * 1000000 + y * 10000 + z * 100 + w; }\n'
    name='u%d_%d_%d'%(i,j,k); f=''
    for v,h in enumerate(('int f%d(int a) ','static int f%d(int a) ','static inline int f%d(int a) ','AI int f%d(int a) ')): f+=(h%v)+b
    f+='int main(void) { printf("%d %d %d %d\\n", f0(2), f1(2), f2(2), f3(2)); return 0; }\n'
    T.append((name,hd+f))
for name,src in T: open(W+name+'.c','w').write(src)
def out(cmd): return subprocess.run(cmd,capture_output=True,text=True,cwd=W)
from concurrent.futures import ThreadPoolExecutor
def one(t):
    name,_=t; r=[]
    c=out(['clang','-w','-O0',name+'.c','-o',name+'.clang'])
    if c.returncode: return name,'clang refuses '+c.stderr.split('\n')[0],[]
    want=out(['timeout','-s','KILL','1','./'+name+'.clang']).stdout
    if not want: return name,'endless',[]
    for d in (['buster-cc'],['buster-opt','--wf-opt','-O2'],['buster-opt','--wf-opt','-O0']):
        o=name+d[-1]+'.o'; q=out([D+'/'+d[0]]+d[1:]+['-w','-c',name+'.c','-o',o])
        m=sorted(set(l.split(':')[0].split(',')[0] for l in q.stderr.split('\n') if l.startswith(('STALE','LEFT'))))
        res='refused '+[l for l in q.stderr.split('\n') if 'error' in l][0][:100] if q.returncode else ''
        if not res:
            out(['clang',o,'-o',name+d[-1]+'.x','-lm']); g=out(['timeout','-s','KILL','2','./'+name+d[-1]+'.x']).stdout
            if g!=want: res='wrong %s want %s'%(g.strip(),want.strip())
        r.append((d[-1],m,res))
    return name,'',r
with ThreadPoolExecutor(4) as ex: R=list(ex.map(one,T))
no=sum(1 for r in R if r[1]); print(len(T),'units,',no,'refused by clang')
for d in ('buster-cc','-O2','-O0'):
    L=[(n,x) for n,_,r in R for x in r if x[0]==d]
    print(d,'marks:',sum(1 for n,x in L if x[1]),'wrong:',sum(1 for n,x in L if x[2]))
    seen=set()
    for n,x in L:
        key=(str(x[1]),x[2][:30] if x[2].startswith('refused') else x[2][:5])
        if (x[1] or x[2]) and key not in seen and len(seen)<60: seen.add(key); print('  ',n,x[1],x[2])
for r in R:
    if r[1]: print(r[0],r[1][:150]); break
