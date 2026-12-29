import subprocess,collections,concurrent.futures as cf
S='/tmp/claude-0/s/044765836380/scratchpad'; W=S+'/rd'; A='__attribute__((vector_size(16)))'
P=f'typedef int V {A}; typedef int H __attribute__((vector_size(8))); typedef unsigned U {A}; typedef int I;\n'
O=[f'extern int x {A};',f'extern int {A} x;',f'extern {A} int x;','extern V x;',f'extern I x {A};',f'extern __typeof__(int {A}) x;','extern H x;','extern U x;','extern int x;',f'extern int x __attribute__((vector_size(8)));',f'extern int x __attribute__((vector_size(8 * 2)));','V x;',f'int x {A};',f'int {A} x = {{ 1, 2 }};',f'const int x {A} = {{ 1 }};']
F=[f'int {A} x(int);',f'V x(int);',f'{A} int x(int a);',f'__typeof__(int {A}) x(int);','H x(int);','int x(int);','U x(int);',f'int {A} x(int a) {{ return (V){{ a }}; }}','V x(a) int a; { return (V){ a }; }',f'V x();']
G=[f'int x(int {A});','int x(V);',f'int x(int v {A});',f'int x({A} int v);',f'int x(const int v {A});','int x(H v);','int x(int v);','int x(U v);',f'int x(V v) {{ return v[0]; }}',f'int x(int v {A}) {{ return v[1]; }}',f'int x(v) int v {A}; {{ return v[0]; }}',f'int x(v) V v; {{ return v[0]; }}','int x();',f'int x(int {A} *p);','int x(V *p);',f'int x(int {A} p[3]);']
T=[f'typedef int x {A};','typedef V x;',f'typedef int {A} x;',f'typedef I x {A};','typedef H x;','typedef int x;','typedef U x;']
AR=[f'extern int {A} x[2];','extern V x[2];','extern V x[];',f'extern {A} int x[2];','extern H x[4];','extern int x[8];','V x[] = { { 1 }, { 2 } };','extern V *x;',f'extern int {A} *x;']
rows=[(k,a,b) for k,g in(('object',O),('result',F),('parameter',G),('typedef',T),('array',AR)) for a in g for b in g]
def one(i):
    k,a,b=rows[i]; n=f'{W}/r{i}'
    u={'object':'int f(void) { return (int)sizeof(x) * 100 + ((int*)&x)[0]; }','result':'int f(void) { return (int)sizeof(x(1)); }','parameter':'int f(void) { return 1; }','typedef':'int f(void) { return sizeof(x); }','array':'int f(void) { return (int)sizeof(x[0]); }'}[k]
    r=[]
    for t in((a+'\n'+b,),(a+'\n int f0(void) { return 1 + (int)sizeof('+{'object':'x','result':'x(2)','parameter':'&x','typedef':'x','array':'x[0]'}[k]+'); }\n'+b,)):
        open(n+'.c','w').write(P+t[0]+'\n'+u+'\n'); o=[]
        for c in(['clang','-w','-std=gnu17'],['gcc','-w','-std=gnu17'],[S+'/devm/buster-cc'],[S+'/dev0/buster-cc'],[S+'/dev0/buster-opt','--wf-opt','-O2']):
            x=subprocess.run(c+['-c',n+'.c','-o',n+'.o'],capture_output=True,text=True); o.append(('ok' if x.returncode==0 else 'REF' if x.returncode==1 else f'EXIT{x.returncode}',next((l for l in x.stderr.split('\n') if 'error' in l),'')[-110:]))
        r.append(o)
    return i,r
C=collections.Counter(); bad=[]
with cf.ThreadPoolExecutor(6) as e:
    for i,r in e.map(one,range(len(rows))):
        for v,o in enumerate(r):
            a=[x[0] for x in o]; both=a[0]==a[1]
            for k,w in((2,'main'),(3,'cc'),(4,'opt')): C[w,'agrees' if a[k] in(a[0],a[1]) else 'NO',]+=1
            if (a[3] not in(a[0],a[1])) or (a[4] not in(a[0],a[1])) or a[3]!=a[4]: bad.append((v,a,rows[i],o[3][1] or o[0][1]))
print(len(rows)*2,dict(C))
g=collections.defaultdict(list)
for v,a,(k,x,y),m in bad: g[k,' '.join(a),m[-70:]].append(f'[{v}] {x} | {y}')
for q,l in sorted(g.items()): print(q,len(l)); [print('      ',z[:200]) for z in l[:4]]
