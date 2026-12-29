# unused, used and later defined bodies with something that isn't supported: compile where main compiles
import subprocess,os,sys
S=os.environ['S']; D=sys.argv[1:]
stars='* const '*17
M=['_Float16 x;','__bf16 x;','_Float16* x;','_Float16 x[3];','__int128 x : 3;','unsigned __int128 a : 9, b : 7;','int x __attribute__((aligned(8192)));','int x; struct { _Float16 z; } in;','int x; struct { __int128 z : 5; };','struct In { _Float16 z; } in; int x;','union { int a; _Float16 b; } u;','_Alignas(16384) int x;',f'int {stars}x;','int '+'('*70+'x'+')'*70+';','int x'+'[1]'*70+';','int (*f)(_Float16);','__typeof__(_Float16) x;','int x __attribute__((ms_struct));','int (*f)(void) __attribute__((ms_abi));','int (*f)(void) __attribute__((vectorcall));','int x __attribute__((address_space(3)));','int x __attribute__((bogus));','int x[sizeof(_Float16)];','int y; int y; _Float16 x;','_Float16 x; int y; int y;','int x : 99; _Float16 z;','_Float16 z; int x : 99;','__float128 x : 3;','int x; char c[sizeof(struct Q { _Float16 v; })];','int x __attribute__((vector_size(3)));','float x __attribute__((vector_size(16)));']
U={'unused':'','ptr':'struct S* f(struct S* p) { return p; }','size':'int f(void) { return (int)sizeof(struct S); }','fnafter':'int g(int a) { return a + 1; } struct T { int a; int b; } t;','in':'struct T { struct S s; };','extern':'extern struct S s;','again':'struct S { int q; };','inner':'struct In { int k; }; struct In i;'}
bad=0; n=0
for m in M:
    for u,t in U.items():
        for kw in ('struct S','typedef struct S'):
            src=f'{kw} {{ {m} }}{" TS" if "typedef" in kw else ""};\n{t}\n'; open(S+'/t/lm.c','w').write(src); n+=1
            r=[subprocess.run([S+'/'+d,*o,'-w','-c',S+'/t/lm.c','-o',S+'/t/lm.o'],capture_output=True,text=True) for d,*o in [x.split() for x in D]]
            c=subprocess.run(['clang','-std=gnu17','-w','-fsyntax-only',S+'/t/lm.c'],capture_output=True,text=True)
            rc=[x.returncode for x in r]
            if len(set(rc))>1 and (c.returncode==0 or u!='unused'): bad+=1; print(rc,'clang',c.returncode,u,kw[:7],m[:70],'|',(r[-1].stderr or r[0].stderr).strip().split('\n')[0][-90:])
import collections
print(n,'units',bad,'differ')
