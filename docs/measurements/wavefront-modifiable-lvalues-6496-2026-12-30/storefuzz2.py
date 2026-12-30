# storefuzz.py DIR SEED N: random stores, one a function: what may be changed and what not, against clang (S is the scratch directory with DIR's drivers)
import random,subprocess,sys,os,re,collections
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']+'/'; D=sys.argv[1]; seed=int(sys.argv[2]); R=random.Random(seed); N=int(sys.argv[3]); W=f'{S}t/st{seed}'; os.makedirs(W,exist_ok=True); os.chdir(W)
P=lambda t:('p',t)
A=lambda n,t:('a',n,t)
PRE='''typedef const int CI; typedef int V4 __attribute__((vector_size(16))); struct M { long double l; const long double cl; _Complex double c; __int128 i; V4 v; const V4 cv; }; typedef const char *CPC; typedef int AI[4]; typedef const AI CAI;
struct T { int a; int arr[3]; }; struct U { const int c; int a; };
struct S { int a; const int c; char b; int arr[3]; const int carr[3]; const char *z; char *w; int *const k; const int *q; struct T t; const struct T ct; struct S *next; const struct S *cn; struct S *const kn; int f : 3; const int cf : 4; int m[2][3]; struct { int in; const int cin; }; struct T ta[2]; const struct T cta[2]; union { int ua; const int uc; } un; };
typedef struct S SS; typedef const struct S CSS; typedef struct S *PS; typedef const PS CPS;
struct S fs(void); struct S *fps(void); const struct S *fcps(void); struct T ft(void); int fi(int); int *fpi(int); const int *fcpi(int); char *fpc(void); void sink(int); int *const *fpp(void);
enum { E0, E1 };
'''
MEM={'S':{'a':'int','c':'int','b':'char','arr':A(3,'int'),'carr':A(3,'int'),'z':P('char'),'w':P('char'),'k':P('int'),'q':P('int'),'t':'T','ct':'T','next':P('S'),'cn':P('S'),'kn':P('S'),'f':'int','cf':'int','m':A(2,A(3,'int')),'in':'int','cin':'int','ta':A(2,'T'),'cta':A(2,'T'),'un':'N'},
 'M':{'l':'L','cl':'L','c':'C','i':'I','v':'V','cv':'V'},
 'T':{'a':'int','arr':A(3,'int')},'N':{'ua':'int','uc':'int'},'U':{'c':'int','a':'int'}}
DECL=[('int %s','int'),('const int %s','int'),('int const %s','int'),('CI %s','int'),('volatile int %s','int'),('char %s','char'),('const char %s','char'),('int *%s',P('int')),('const int *%s',P('int')),('int *const %s',P('int')),('const int *const %s',P('int')),('CPC %s',P('char')),
 ('int **%s',P(P('int'))),('const int **%s',P(P('int'))),('int *const *%s',P(P('int'))),('int **const %s',P(P('int'))),('struct S %s','S'),('const struct S %s','S'),('CSS %s','S'),('struct S *%s',P('S')),('const struct S *%s',P('S')),('SS *const %s',P('S')),('PS %s',P('S')),('CPS %s',P('S')),('struct S **%s',P(P('S'))),
 ('int %s[4]',A(4,'int')),('const int %s[4]',A(4,'int')),('AI %s',A(4,'int')),('CAI %s',A(4,'int')),('struct S %s[2]',A(2,'S')),('const struct S %s[2]',A(2,'S')),('int %s[2][3]',A(2,A(3,'int'))),('const int %s[2][3]',A(2,A(3,'int'))),('int (*%s)[3]',P(A(3,'int'))),('const int (*%s)[3]',P(A(3,'int'))),('int *%s[2]',A(2,P('int'))),('const int *%s[2]',A(2,P('int'))),('int *const %s[2]',A(2,P('int'))),
 ('struct T %s','T'),('const struct T %s','T'),('struct U %s','U'),('register int %s','int'),('_Atomic int %s','int'),('long double %s','L'),('const long double %s','L'),('_Complex double %s','C'),('const _Complex double %s','C'),('__int128 %s','I'),('const __int128 %s','I'),('V4 %s','V'),('const V4 %s','V'),('long double *%s',P('L')),('const _Complex double *%s',P('C')),('V4 *%s',P('V')),('__int128 %s[2]',A(2,'I')),('struct M %s','M'),('const struct M *%s',P('M')),('struct M *%s',P('M')),('const _Atomic int %s','int')]
def tn(t): return {'int':'int','char':'char','S':'struct S','T':'struct T','N':'int','U':'struct U','L':'long double','C':'_Complex double','I':'__int128','V':'V4','M':'struct M'}.get(t) if isinstance(t,str) else None
FN={'S':['fs()'],P('S'):['fps()','fcps()'],'T':['ft()'],'int':['fi(1)'],P('int'):['fpi(1)','fcpi(2)'],P('char'):['fpc()'],P(P('int')):['fpp()']}
class G:
    def __init__(s,vs): s.v=vs
    def idx(s,d): return R.choice(['0','1','i','i + 1','E1','j','v0' if False else '1',s.e('int',d-1) if d>1 else '0'])
    def e(s,t,d):
        c=[]
        for n,u in s.v:
            if u==t: c+=[lambda n=n:n]*4
        if d>0:
            for st,ms in MEM.items():
                for m,mt in ms.items():
                    if mt==t and st!='N':
                        c+=[lambda st=st,m=m:f'{s.post(st,d-1)}.{m}',lambda st=st,m=m:f'{s.post(P(st),d-1)}->{m}']
                    elif mt==t: c+=[lambda m=m:f'{s.post("S",d-1)}.un.{m}',lambda m=m:f'{s.post(P("S"),d-1)}->un.{m}']
            c+=[lambda:f'{s.post(P(t),d-1)}[{s.idx(d-1)}]']*3+[lambda:f'*{s.pre(P(t),d-1)}']*4+[lambda:f'({s.e(t,d-1)})']*2
            for n in (2,3,4): c+=[lambda n=n:f'{s.post(A(n,t),d-1)}[{s.idx(d-1)}]']*2
            if R.random()<.3 and not isinstance(t,tuple) or t in FN and R.random()<.3: c+=[lambda:R.choice(FN[t])] if t in FN else []
            if R.random()<.25:
                k=[lambda:f'(i ? {s.e(t,d-1)} : {s.e(t,d-1)})',lambda:f'(i, {s.e(t,d-1)})',lambda:f'__extension__ {s.pre(t,d-1)}',lambda:f'(__extension__ {s.e(t,d-1)})',lambda:f'({{ i; {s.e(t,d-1)}; }})',lambda:f'_Generic(i, int: {s.e(t,d-1)}, default: i)']
                if t in('int','char','L','C','I','V'): k+=[lambda:'E0',lambda:'5',lambda:f'({tn(t)}){s.pre(t,d-1)}',lambda:f'+{s.pre(t,d-1)}',lambda:f'-{s.pre(t,d-1)}',lambda:f'({s.e(t,d-1)} + {s.e(t,d-1)})',lambda:f'++{s.pre(t,d-1)}',lambda:f'{s.post(t,d-1)}++',lambda:f'({s.e(t,d-1)} = 1)',lambda:f'sizeof {s.pre(t,d-1)}',lambda:f'({tn(t)}){{ 1 }}',lambda:f'(const {tn(t)}){{ 1 }}',lambda:'!i']
                if isinstance(t,tuple) and t[0]=='p' and isinstance(t[1],str) and t[1]!='N':
                    b=tn(t[1]); k+=[lambda:f'&{s.pre(t[1],d-1)}',lambda:f'({b} *){s.pre(t,d-1)}',lambda:f'(const {b} *){s.pre(t,d-1)}',lambda:f'({s.e(t,d-1)} + 1)',lambda:f'{s.post(t,d-1)}++',lambda:f'++{s.pre(t,d-1)}',lambda:f'({s.e(t,d-1)} = 0)']
                if t=='S': k+=[lambda:'(struct S){ 1 }',lambda:'(const struct S){ 1 }',lambda:f'({s.e(t,d-1)} = {s.e(t,d-1)})']
                if t=='T': k+=[lambda:'(struct T){ 1 }',lambda:'(const struct T){ 1 }',lambda:f'({s.e(t,d-1)} = {s.e(t,d-1)})']
                c=k if R.random()<.7 else c+k
        if not c: c=[lambda:FN[t][0]] if t in FN else [lambda:None]
        r=R.choice(c)()
        return r if r is not None else '('+'*'*0+('0' if not isinstance(t,tuple) or t[0]=='p' else 'BAD')+')'
    def post(s,t,d):
        x=s.e(t,d); return x if re.fullmatch(r'[A-Za-z_]\w*(\(\d?\))?((\.|->)\w+|\[\w+\])*',x) or x.startswith('(') and s.closes(x) else f'({x})'
    def pre(s,t,d):
        x=s.e(t,d); return x if not re.match(r'^\(?.* (\?|\+|,|=) ',x) or x.startswith('(') and s.closes(x) else f'({x})'
    def closes(s,x):
        k=0
        for i,ch in enumerate(x):
            k+=ch=='('; k-=ch==')'
            if k==0: return i==len(x)-1
        return False
def store(g,d):
    t=R.choice(['L','C','I','V','L','C','I','V','int','int']+['char',P('int'),P('int'),P('char'),P('S'),'S','T','U',P(P('int')),A(3,'int'),A(4,'int')])
    x=g.e(t,d); v='0' if isinstance(t,tuple) else {'V':'gv','L':'2.5L','S':'gs','T':'gt','U':'gu'}.get(t,'1')
    ops=[f'{x} = {v}']*4
    if not (isinstance(t,str) and t in 'STU'):
        ops+=[f'{g.post(t,0) if R.random()<.05 else (x if re.match(r"^[\w.>()\[\]*& +-]+$",x) and not re.match(r"^[*+&-]",x) and "= " not in x else "("+x+")")}{o}' for o in ('++','--')]+[f'{o}{x if not re.search(r" (\?|\+|,|=) ",x) else "("+x+")"}' for o in ('++','--')]+[f'{x} += 1',f'{x} -= 1']
        if not isinstance(t,tuple): ops+=[f'{x} *= 2',f'{x} <<= 1',f'{x} |= 1',f'{x} /= 3',f'{x} %= 3']
    return R.choice(ops),t
def func(k):
    ds=[]; vs=[('i','int'),('j','int'),('gs','S'),('gt','T'),('gps',P('S')),('gcp',P('S')),('gci','int'),('ga',A(4,'int'))]; ps=['int i','int j']; loc=[]; gl=[]
    for q in range(R.randrange(1,7)):
        d,t=R.choice(DECL); n=f'x{q}'; w=R.random()
        if w<.4: ps.append(d%n)
        elif w<.8 or 'register' in d: loc.append((R.choice(['','static ']) if 'register' not in d else '')+d%n+';')
        else: n=f'g{k}_{q}'; gl.append(R.choice(['extern ','static ',''])+d%n+';')
        vs.append((n,t))
    g=G(vs); x,t=store(g,R.randrange(1,5)); sc='int' if not (isinstance(t,str) and t in('S','T','U')) else None
    C=[f'{x};']*5+[f'if (i) {x};',f'if (i) j = 0; else {x};',f'L: {x};',f'switch (i) {{ case 1: {x}; break; default: {x}; }}',f'for ({x}; i < 3; i++) j = 1;',f'for (; i < 3; {x}) j = 1;',f'do {x}; while (i);',f'j = 1, {x};',f'{{ int x0 = 1; x0 = 2; }} {x};',f'for (int x1 = 0; x1 < 2; x1++) x1 = 2; {x};',f'(void)({x});',f'switch (i) {{ case 1 ? 2 : 3: {x}; break; case (0 ? 5 : 6): j = 2; {x}; }}',f'j = i ? 1 : 2; L2: {x};',f'i ? _Generic(1, int: ({x})) : ({x});',f'if (i) {{ L3: {x}; }} else if (j ? 1 : 2) {x};',f'i ? ({x}) : ({x});',f'__extension__ ({{ {x}; }});']
    if sc and not isinstance(t,tuple): C+=[f'if (({x}) == 2) j = 2;',f'sink({x});',f'return ({x}) != 0;',f'j = ({x}) + 1;',f'while (({x}) > 7) j = 1;',f'ga[({x}) & 3] = 1;',f'i = j = ({x});',f'i && ({x});',f'if (i) switch ({x}) {{ case 2: j = 1; }}']
    return ''.join(gl)+f' int f{k}({", ".join(ps)}) {{ {" ".join(loc)} {R.choice(C)} return 0; }}'
GL='extern V4 gv; extern struct S gs; extern struct T gt; extern struct U gu; extern struct S *gps; extern const struct S *gcp; extern const int gci; extern int ga[4];\n'
OK=re.compile(r'not assignable|cannot assign to|read-only|is not an lvalue|cannot modify|non-object type')
def run(d,f,o): return subprocess.run([S+D+'/'+d[0],*d[1:],'-w','-c',f,'-o',o],capture_output=True,text=True)
stat=collections.Counter(); shown=0; pool=ThreadPoolExecutor(3)
for b in range((N+199)//200):
    F=[func(b*200+k) for k in range(200)]; F=[x for x in F if 'BAD' not in x]; head=(PRE+GL).count('\n'); open('a.c','w').write(PRE+GL+'\n'.join(F)+'\n')
    cp=subprocess.run(['clang','-w','-std=gnu17','-fsyntax-only','-ferror-limit=0','a.c'],capture_output=True,text=True); c=cp.stderr
    if cp.returncode not in (0,1): stat['clang died']+=1; continue
    wrong=collections.defaultdict(list)
    for m in re.finditer(r'^a\.c:(\d+):\d+: (?:fatal )?error: (.*)$',c,re.M): wrong[int(m[1])-head-1].append(m[2])
    good=[x for i,x in enumerate(F) if i not in wrong]; bad=[(x,wrong[i]) for i,x in enumerate(F) if i in wrong and all(OK.search(m) for m in wrong[i])]
    stat['good']+=len(good); stat['bad']+=len(bad); stat['other']+=len(F)-len(good)-len(bad)
    for d in (['buster-cc'],['buster-opt','-O2']):
        open('g.c','w').write(PRE+GL+'\n'.join(good)+'\n'); r=run(d,'g.c','g.o')
        if r.returncode:
            for x in good:
                open('h.c','w').write(PRE+GL+x+'\n'); q=run(d,'h.c','h.o')
                if q.returncode: stat[d[0]+' refuses right']+=1; shown+=1; print('FALSE',d[0],q.stderr.strip()[-90:],'|',x[:300]) if shown<14 else None
        def one(z):
            i,(x,m)=z; open(f'b{i}.c','w').write(PRE+GL+x+'\n'); return run(d,f'b{i}.c',f'b{i}.o').returncode,x,m
        for rc,x,m in pool.map(one,enumerate(bad)):
            if rc!=1:
                stat[d[0]+(' accepts wrong' if rc==0 else ' crashes')]+=1; shown+=1
                if shown<14: print('MISS',d[0],rc,m[0][:70],'|',x[:300])
print(dict(stat))
