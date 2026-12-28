# places.py DRIVER...: each form of a declaration in each place for one, by sizes and verdicts against clang and gcc. V= takes the vector_size out.
import subprocess,sys,os,tempfile
from concurrent.futures import ThreadPoolExecutor
D=tempfile.mkdtemp(dir='/dev/shm'); V=os.environ.get('V','__attribute__((vector_size(16)))')
F={'lead':'%V int x','spec':'int %V x','spec const':'int const %V x','behind':'int x %V','star':'int %V *x','behind star':'int *%V x','pointer behind':'int *x %V','array spec':'int %V x[2]','array behind':'int x[2] %V',
'group':'int %V (x)','group in':'int (%V x)','group behind':'int (x) %V','group star':'int %V (*x)','group array':'int %V (*x)[3]','group array behind':'int (*x)[3] %V','fnptr':'int %V (*x)(int)','fnptr behind':'int (*x)(int) %V',
'float':'float x %V','twice':'int %V x %V','aligned':'int x %V __attribute__((aligned(32)))','unused first':'int x __attribute__((unused)) %V','typedef':'T x %V','unsigned':'unsigned %V x','char':'char x %V','struct':'struct S x %V','bool':'_Bool x %V','typeof':'__typeof__(int) x %V','fn':'int %V x(void)','fn behind':'int x(void) %V','fn ptr result':'int (*x(int))(void) %V','fn arr':'int (*%V x[2])(int)','row ptr fn':'int (*(*x)(int))[3] %V','fn group':'int (x)(int) %V','fn type':'__typeof__(int(int)) x %V','long fn':'long x(int, int (*)(int)) %V','qual':'const int *const x %V','arr2':'int x[2][3] %V'}
SH='sizeof(x) * 1000 + _Alignof(__typeof__(x)) * 10 + sizeof(*(__typeof__(x) *)0)'
P={'file':'%D;\nint n(void) { return %U; }','file second':'int y0, *y1;\n%D, *y2;\nint n(void) { return %U + sizeof(*y2); }','extern':'extern %D;\nint n(void) { return %U; }','static':'static %D;\nint n(void) { return %U; }',
'block':'int n(void) { %D; return %U; }','block list':'int n(void) { %D, *y2; return %U + sizeof(*y2); }','block static':'int n(void) { static %D; return %U; }','block extern':'int n(void) { extern %D; return %U; }','for':'int n(void) { for (%D;;) { return %U; } }',
'member':'struct M { char c; %D; } m;\nint n(void) { return sizeof(m) * 1000 + sizeof(m.x); }','member list':'struct M { char c; %D, *y2; } m;\nint n(void) { return sizeof(m) * 1000 + sizeof(m.x) + sizeof(*m.y2); }',
'typedef':'typedef %D;\nint n(void) { return sizeof(x) * 1000 + _Alignof(x); }','typedef block':'int n(void) { typedef %D; return sizeof(x) * 1000 + _Alignof(x); }','param':'int n1(%D) { return sizeof(x) * 1000; }\nint n(void) { return sizeof(__typeof__(n1) *); }',
'param use':'static int n1(%D) { return %U; }\nint n(void) { __typeof__(n1) *p = n1; return p != 0; }','old param':'static int n1(x) %D; { return %U; }\nint n(void) { return n1 != 0; }','proto':'int n1(%D);\nint n(void) { __typeof__(n1) *p = 0; return p == 0; }',
'expr':'int n(void) { return ({ %D; (int)(%U); }); }','size of expr':'int n(void) { return sizeof(({ %D; x; })); }','type of expr':'int n(void) { __typeof__(({ %D; &x; })) p = 0; return sizeof(*p) + (p == 0); }','size of list':'int n(void) { return sizeof(({ int *y3, %D, y4; x; })); }','size of typedef':'int n(void) { return sizeof(({ typedef %D; (x *)0; })) + sizeof(*({ typedef %D; (x *)0; })); }','again':'extern %D;\nextern %D;\nint n(void) { return %U; }'}
def unit(f,p): return 'typedef int T; struct S { int a; };\nint printf(const char *, ...);\n'+P[p].replace('%D',F[f]).replace('%U',SH).replace('%V',V)+'\nint main(void) { printf("%d\\n", n()); return 0; }\n'
C=[(f,p) for f in F for p in P]
class X: returncode=99; stdout='timeout'; stderr=''
def sh(c):
    try: return subprocess.run(c,capture_output=True,text=True,timeout=10)
    except (subprocess.TimeoutExpired,FileNotFoundError): return X
def run(i):
    s='%s/%d.c'%(D,i); open(s,'w').write(unit(*C[i])); r=[]
    for c in [['clang'],['gcc']]+[d.split(',') for d in sys.argv[1:]]:
        o='%s/%d.o'%(D,i); x=sh(c+['-w','-c',s,'-o',o])
        if x.returncode<0 or x.returncode>1: r.append('abnormal %d'%x.returncode); continue
        if x.returncode: r.append('refused'+(' '+x.stderr.split('\n')[0].split('error:')[-1] if len(r)>1 else '')); continue
        r.append((sh(['clang',o,'-o',o+'x']), sh([o+'x']))[1].stdout.strip() if True else '')
    return r
with ThreadPoolExecutor(4) as ex: A=list(ex.map(run,range(len(C))))
bad=0; cnt={}
for c,r in zip(C,A):
    for d,v in enumerate(r[2:]):
        a='refused' if v[:7]=='refused' else v
        if a not in(r[0],r[1]):
            bad+=1; k=(c[0],a[:9],r[0],r[1]); cnt.setdefault(k,[]).append((c[1],d,v[7:90]))
for k,v in sorted(cnt.items()): print(k,len(v),sorted({x[0] for x in v})[:20],v[0][2])
print(len(C),'units',bad,'bad'); import shutil; shutil.rmtree(D)
