import subprocess,os,sys
S=os.environ['S']; D=sys.argv[1:]
E=['__builtin_popcount(7)','__builtin_choose_expr(1, 2, __foo)','__builtin_constant_p(__foo)','sizeof(__int128)','__builtin_offsetof(struct Q, b)','__builtin_types_compatible_p(int, __int128)','__builtin_ffs(8)','__builtin_strlen("ab")','_Generic(1, int: 2, default: __bar)','__alignof__(int)','(__INT_MAX__ > 3)','__extension__ 3','__builtin_expect(3, 1)','__builtin_clz(1)','__builtin_isnan(1.0) + 1','sizeof(__builtin_va_list)','__builtin_bswap32(1) ? 2 : 3','sizeof(__func__)','sizeof(__FUNCTION__)','sizeof(__PRETTY_FUNCTION__)','__builtin_huge_val() > 1 ? 2 : 3','sizeof(__builtin_sqrt(2.0))','sizeof(__sync_fetch_and_add((int*)0, 1))','sizeof(__atomic_load_n((int*)0, 5))','__builtin_object_size("abc", 0)','sizeof(__typeof__(__builtin_ia32_paddd128))','__builtin_inf() > 1 ? 2 : 3','sizeof(int __attribute__((aligned(8192))))','_Alignof(struct { int x __attribute__((aligned(8192))); })','__builtin_LINE()','sizeof(__builtin_memcpy)','__COUNTER__ + 1','__builtin_parity(3) + 1','__builtin_ctzll(8)','sizeof(__uint128_t)','__builtin_classify_type(1)','__builtin_add_overflow_p(1, 2, 3) + 1','__builtin_rotateleft32(1, 2)','__builtin_bitreverse8(1) ? 1 : 2','__has_builtin_x' ]
C=['char c[%s];','int f(void) { char c[%s]; return sizeof c; }','int f(int n) { char c[n + %s]; return sizeof c; }','enum { K = %s };','int x = %s;','_Static_assert(%s || 1, "");','int f(void) { return %s; }','int f(void) { return sizeof(%s); }','int f(void) { return sizeof(char[%s]); }','int f(int n) { switch (n) { case %s: return 1; } return 0; }','int g(int a[%s]);','int g(int n, int (*a)[n + %s]);','struct T { int b : %s; };','static int t[] = { [%s] = 1 };','int f(void) { static int x = %s; return x; }','int f(int* p) { return p[%s]; }','int f(int n) { return n ? %s : 2; }','int f(void) { return __builtin_choose_expr(%s, 1, 2); }','int f(void) { __typeof__(%s) x = 1; return x; }','struct T { char c[%s]; } t;','_Alignas(%s) int al;']
BAD=['struct S { int a; int a; };','int bad(int a[-1]);']
n=k=0
for e in E:
    for c in C:
        pre='struct Q { int a; int b; }; '+c.replace('%s',e)+'\n'
        open(S+'/t/ls.c','w').write(pre)
        ok=[subprocess.run([S+'/'+d,*o,'-w','-c',S+'/t/ls.c','-o',S+'/t/ls.o'],capture_output=True,text=True).returncode for d,*o in [x.split() for x in D]]
        for b in BAD:
            open(S+'/t/ls.c','w').write(pre+b+'\n'); n+=1
            r=[subprocess.run([S+'/'+d,*o,'-w','-c',S+'/t/ls.c','-o',S+'/t/ls.o'],capture_output=True,text=True).returncode for d,*o in [x.split() for x in D]]
            if 0 in r: k+=1; k<12 and print(r,pre.strip()[29:],b)
print(n,'units with a wrong declaration,',k,'accepted')
