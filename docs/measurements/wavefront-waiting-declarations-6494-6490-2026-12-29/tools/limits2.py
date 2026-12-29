import subprocess,os,sys
S=os.environ['S']; D=sys.argv[1:]
P=['int f(_Float16 a, int b[3]);','int f(int b[3], _Float16 a);','int f(int b[3], _Float16);','int f(int, __bf16*, int b[3]);','_Float16 f(int b[3]);','int f(int b[sizeof(_Float16)]);','int f(int b'+'[1]'*40+');','int f(int b['+'('*60+'1'+')'*60+']);','int f(int b[3]) __attribute__((bogus));','int f(int b[3], int x __attribute__((aligned(8192))));','int f(__typeof__(_Float16) b[3]);','int f(int n, int b[n]);','int f(int n, int b[static n]);','int f(int b[*]);','int f(int [*]);','int f(int b[const 3]);','int f(int (*g)(int x[4]));','int f(int b[__builtin_offsetof(struct Q { int a; int c; }, c)]);','int f(int b[2][*]);','int f(int, int b[], ...);','void f(struct U { int a; } b[2]);','extern int f(char b[__SIZEOF_INT128__]), g(char c[2]);','int f(int b[_Generic(1, int: 2)]);','int f(int b[__builtin_popcount(7)]);','int f(int b[__FOO]);','int f(FILE* p, int b[2]);','typedef int T; int f(T b[2], const T);','int f(int b[1/0]);','int f(int b[-1]);','int f(int b[1.5]);','int f(int b[y]); int y;','int y; int f(int b[y]);','int f(int b[2][]);','int f(void b[2]);','int f(int b[2](int));','int f(struct Z b[2]);','int f(struct Z* b[2]);','int f(int (*b[2])(struct Z));','int f(int a, int a[2]);']
U={'unused':'','call':'int h(void) { return 0; }','again':'{p}','def':'int k(int a[2]) { return a[0]; }'}
n=bad=0
for p in P:
    for u,t in U.items():
        for pre in ('','static ','__attribute__((nothrow)) '):
            src=f'{pre if not p.startswith(("typedef","int y","extern")) else ""}{p}\n{t.replace("{p}",p if not p.startswith(("typedef","void f(struct U")) and "struct Q" not in p else "")}\n'; open(S+'/t/lp.c','w').write(src); n+=1
            r=[subprocess.run([S+'/'+d,*o,'-w','-c',S+'/t/lp.c','-o',S+'/t/lp.o'],capture_output=True,text=True) for d,*o in [x.split() for x in D]]
            c=subprocess.run(['clang','-std=gnu17','-w','-fsyntax-only',S+'/t/lp.c'],capture_output=True,text=True)
            rc=[x.returncode for x in r]+[c.returncode]
            if len(set(rc))>1: bad+=1; (u=='unused' and pre=='') and print(rc[:-1],'clang',rc[-1],p[:80],'|',(r[-1].stderr or r[0].stderr or c.stderr).strip().split('\n')[0][-80:])
print(n,'units',bad,'differ')
