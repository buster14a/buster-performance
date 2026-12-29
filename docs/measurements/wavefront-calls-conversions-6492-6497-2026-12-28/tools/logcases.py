# units for the call log: (name, source, valid)
import subprocess,sys,random,os
S='/tmp/claude-0/s/459211951832/scratchpad'; D=sys.argv[1]; TC=subprocess.run('ls -d /root/.cache/buster/toolchain/*/llvm-*/bin | head -1',shell=True,capture_output=True,text=True).stdout.strip()
H='void f(int*); int g(int, int); int v(const char*, ...); int* p; char* c; double d; struct s { int a; } x; int k(void); int o(int*); int n1(int); int n2(int,int); \n'
U=[]
def u(n,b,pre=''): U.append((n,H+pre+'void t(void)\n{\n'+b+'}\n'))
IGN='#pragma GCC diagnostic push\n#pragma GCC diagnostic ignored "-Wincompatible-pointer-types"\n'; POP='#pragma GCC diagnostic pop\n'
u('ign_ok',IGN+'    f(c);\n'+POP); u('ign_before','    f(c);\n'+IGN+POP); u('ign_after',IGN+POP+'    f(c);\n'); u('ign_inside_args','    f(p);\n'+IGN+'    f(c);\n'+POP+'    f(p);\n')
u('ign_nested',IGN+'    g(o(c), 1);\n'+POP); u('ign_nested_after',IGN+POP+'    g(o(c), 1);\n')
u('ign_whole','    f(c);\n','#pragma GCC diagnostic ignored "-Wincompatible-pointer-types"\n')
u('ign_stmtexpr','    g(({\n'+IGN+'        o(c);\n'+POP+'        1; }), 2);\n'); u('ign_stmtexpr2','    g(({ o(c);\n'+IGN+POP+'        1; }), 2);\n')
for N in (3,127,128,129,130,300,700):
    for bad in (None,0,N//2,N-1):
        u(f'many_{N}_{bad}',''.join('    f(%s);\n'%('c' if i==bad else 'p') for i in range(N)))
        u(f'count_{N}_{bad}',''.join('    g(%s);\n'%('1' if i==bad else '1, 2') for i in range(N)))
for N in (3,60,127,130,200):
    for bad in (None,0,N//2,N-1):
        e='1'
        for i in range(N): e=f'g({e}, {"d ? 1 : 2" if i%7==3 else "x" if i==bad else "3"})'
        u(f'nest_{N}_{bad}','    '+e+';\n')
        u(f'wide_{N}_{bad}','    int r = '+' + '.join('g(%d, %s)'%(i,'c' if i==bad else '2') for i in range(N))+';\n')
        u(f'args_{N}_{bad}','    f(p);\n'*100+'    v("%d", '+', '.join('g(%d, %s)'%(i,'c' if i==bad else '2') for i in range(N))+');\n')
AI='static inline __attribute__((always_inline)) int ai(int* q, const char* s) { return o(q) + v(s, q) + g(1, 2); }\n'
AB='static inline __attribute__((always_inline)) int ai(int* q, const char* s) { return o(q) + v(s, q) + g(1); }\n'
AC='static inline __attribute__((always_inline)) int ai(int* q, const char* s) { return o(s) + v(s, q) + g(1, 2); }\n'
for n,a in (('ok',AI),('count',AB),('type',AC)):
    u('ai_'+n,'    f(p);\n    g(ai(p, "abc"), ai(p, "def"));\n    v("x", 1);\n',a); u('ai_caller_'+n,'    f(p);\n    g(ai(p, "abc"), ai(c, "def"));\n',a); u('ai_strings_'+n,'    v("a", ai(p, "b"), v("c", ai(p, "d")));\n    v("e");\n',a)
u('ai_prag',IGN+'    g(ai(p, "abc"), o(c));\n'+POP,AI); u('ai_prag2','    g(o(c), ai(p, "abc"));\n'+IGN+POP,AI)
u('str_uchar','    void w(unsigned char*); w("abc");\n'); u('str_void','    void w(void*); w("abc"); f(0); f((void*)0);\n'); u('str_int','    f("abc");\n'); u('str_wide','    v(L"abc");\n'); u('str_int2','    n1("abc");\n')
u('variadic','    v("a"); v("a", 1); v("a", 1, 2, 3, 4, 5, 6, 7, 8, d);\n'); u('variadic0','    v();\n'); u('void_more','    k(1);\n'); u('void_ok','    k();\n'); u('kr','    int old(); old(1, 2); old(); old(x);\n'); u('late','    int l(int,int,int,int,int,int,int*,int*); l(1,2,3,4,5,6,p,p);\n'); u('late2','    int l(int,int,int,int,int,int,int*,int*); l(1,2,3,4,5,6,p,c);\n'); u('late3','    int l(int,int,int,int,int,int,int*,int*); l(1,2,3,4,c,6,p,p);\n')
u('dead','    if (0) { f(c); }\n'); u('dead2','    return; f(c);\n'); u('sizeof','    (void)sizeof(o(c));\n'); u('ternary','    0 ? f(c) : f(p);\n'); u('shortcut','    0 && o(c);\n')
u('second','    f(p);\n}\nvoid t2(void)\n{\n    f(c);\n'); u('first','    f(c);\n}\nvoid t2(void)\n{\n    f(p);\n')
u('narrow','    void ch(char, short); ch(1, 2); ch(d, 2); ch(c, 1);\n'); u('narrow_ok','    void ch(char, short, _Bool); ch(1, 2, p); ch(d, 2, 0);\n')
os.makedirs(S+'/t/log',exist_ok=True); bad=0; inv=0
def run(a): r=subprocess.run(a,capture_output=True,text=True); return r.returncode,(r.stderr.strip().split('\n')[0] if r.returncode else '')
for n,s in U:
    f=f'{S}/t/log/{n}.c'; open(f,'w').write(s)
    k=run([TC+'/clang','-std=gnu17','-fsyntax-only','-w','-Werror=incompatible-pointer-types','-Werror=int-conversion',f]); 
    a=run([D+'/buster-cc','-w','-c',f,'-o','/dev/null']); b=run([D+'/buster-opt','-w','-c',f,'-o','/dev/null']); inv+=k[0]!=0
    if (k[0]!=0)!=(a[0]!=0) or (a[0]!=0)!=(b[0]!=0) or a[0] not in(0,1) or b[0] not in (0,1) or a[1]!=b[1]: bad+=1; print(n,'clang',k,'cc',a,'opt',b)
print(len(U),'units',inv,'refused by clang',bad,'differ')
