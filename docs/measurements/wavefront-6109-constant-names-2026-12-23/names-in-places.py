# Names in integer constant expressions: each kind of name in each place. "r" refused, a number the value read, by compiler.
import subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
S='/tmp/claude-0/s/675215106676/scratchpad/'; A={'main':[S+'bin/main'],'h4':[S+'bin/h4'],'optm':[S+'bin/opt-main','-O2'],'opt':[S+'bin/buster-wf-opt','-O2']}
arms=sys.argv[1:]; D=S+'icm/'; os.makedirs(D,exist_ok=True)
FILE='enum { EN = 3 }; int var = 3; const int kc = 3; static const int skc = 3; static const unsigned long kul = 3; const int knoinit; extern const int kext; const double kd = 3.5; const int karr[2] = {3, 4}; const struct { int m; } kst = {3}; int fn(int); const int kexpr = 1 + 2; const int kchain = kc; const char kch = 3; const int* const kp = &kc;\n'
LOC='const int lc = 3; int lv = 3; static const int slc = 3; (void)lc; (void)lv; (void)slc; '
N=['EN','var','kc','skc','kul','knoinit','kext','(int)kd','karr[0]','kst.m','fn(3)','kexpr','kchain','kch','*kp','undeclared','lc','lv','slc','par','1 ? 3 : var','0 && var','1 || var','sizeof(var)','sizeof(kc) - 1','EN + 0 * var','(kc)','kc + 1 - 1','__builtin_constant_p(var)','__builtin_constant_p(3)','fn == 0','__builtin_offsetof(struct { char c[3]; int m; }, m)','__builtin_choose_expr(1, 3, var)','_Generic(var, int: 3)','_Alignof(var)','&var == 0','"abc"[0] - 94','__builtin_strlen("abc")','(int)3.7','__func__[0]','__LINE__ - __LINE__ + 3','sizeof(char[3])','__builtin_types_compatible_p(int, __typeof__(var)) + 2']
P={'enum':('enum { E = %s };','E'),'array':('typedef int T[%s];','(int)(sizeof(T) / 4)'),'arrobj':('int obj[%s];','(int)(sizeof(obj) / 4)'),'member':('struct S { int a[%s]; };','(int)(sizeof(struct S) / 4)'),'bits':('struct B { unsigned x : %s; }; ','({ struct B b; b.x = -1; (int)b.x; })'),
'desig':('int d[9] = {[%s] = 1};','(d[0] ? 0 : d[1] ? 1 : d[2] ? 2 : d[3] ? 3 : d[4] ? 4 : 9)'),'case':('','({ int r = -5; for (int i = -1; i < 9; i++) switch (i) { case %s: r = i; } r; })'),'range':('','({ int r = -5; for (int i = -1; i < 9; i++) switch (i) { case -1 ... %s: r = i; } r; })'),
'align':('struct AL { _Alignas((%s) + 5) char c; };','(int)_Alignof(struct AL)'),'gnualign':('struct GA { char c __attribute__((aligned((%s) + 5))); };','(int)_Alignof(struct GA)'),'assert':('_Static_assert((%s) == 3, "");','3'),'cast':('typedef int CT[2];','(int)sizeof(char[%s])'),'offsetof':('struct O { int a[9]; };','(int)__builtin_offsetof(struct O, a[%s]) / 4'),'static':('static int sv = %s;','sv')}
ctx=[(p,n,l) for p in P for n in N for l in (0,1)]
def cell(a):
    i,(p,n,l)=a; d,e=P[p]; d=d%n if '%s' in d else d; e=e%n if '%s' in e else e
    isl=n in('lc','lv','slc','par','__func__[0]')
    if isl and not l: return a,None
    import re; decl={'EN':0,'var':1,'kc':2,'skc':3,'kul':4,'knoinit':5,'kext':6,'kd':7,'karr':8,'kst':9,'fn':10,'kexpr':11,'kchain':12,'kch':13,'kp':14}
    dl=[y.strip()+';' for y in re.split(r';\s*(?![^{]*\})',FILE.strip()) if y.strip()]; w=re.findall(r'\w+',n); w+=['kc'] if set(w)&{'kchain','kp'} else []; w+=['var','EN'] if 0 else []
    hdr=' '.join(dl[k] for k in sorted({decl[x] for x in w if x in decl}))+'\n'
    c=hdr+(d+'\n' if not l else '')+'int get(int par) { '+(''.join(x+'; ' for x in LOC.split('; ') if x.strip() and n in x) if isl else '')+(d+' ' if l else '')+'return '+e+'; }\n'
    f=D+'c%d'%i; open(f+'.c','w').write(c); r={}
    for x in ['clang','gcc']+arms:
        cc=A.get(x,[x]); q=subprocess.run(cc+['-std=gnu17','-w','-c',f+'.c','-o',f+x+'.o'],capture_output=True,text=True)
        if q.returncode: r[x]='r'; continue
        q=subprocess.run(['clang','-w','-no-pie',S+'icm_m.c',f+x+'.o','-o',f+x],capture_output=True,text=True)
        r[x]=subprocess.run([f+x],capture_output=True,text=True).stdout.strip() if q.returncode==0 else 'L'
    return a,r
open(S+'icm_m.c','w').write('int get(int); int printf(const char*, ...); extern const int kext; __attribute__((weak)) const int kext = 3; __attribute__((weak)) int fn(int x) { return x; } int main(void) { printf("%d\\n", get(3)); }\n')
R={}
with ThreadPoolExecutor(4) as X:
    for a,r in X.map(cell,list(enumerate(ctx))):
        if r: R[a[1]]=r
import json; json.dump([[k,v] for k,v in R.items()],open(S+'icm.json','w'))
for l in (0,1):
    print('== ','function scope' if l else 'file scope',' cells: clang/gcc/'+'/'.join(arms)); print(' '*34+' '.join(p[:9].ljust(11) for p in P))
    for n in N:
        if any((p,n,l) in R for p in P): print(n[:33].ljust(34)+' '.join('/'.join(R[(p,n,l)][x] for x in ['clang','gcc']+arms).ljust(11) for p in P))
