import os,subprocess,sys,shutil,random,re
# For each form of use: units where something completes or declares its names behind it, then one where that comes in another way or not at all.
src=open(''+__import__('os').path.dirname(__import__('os').path.abspath(__file__))+'/fuzz_contexts.py').read()
forms=re.search(r"    uses = \[(.*?)\]\n    return",src,re.S)[1]
n,m,k=1,0,0; t=lambda i:random.choice([f'T{i}',f'struct s{i}'])
F=[]
for seed in range(3):
    random.seed(seed); F+=eval('['+forms+']')
F=sorted(set(F))
F+=['typedef T0 T9; extern T9 v9[2];','struct q { T0 m; };','struct q { T0 m; }; struct r { struct q a; };','struct q { T0 m; }; extern struct q v9;','struct q { T0 m; }; int f9(struct q);','T0 v9;','struct s0 v9;','static T0 v9;','int f9(T0 a); int f9(T0 a);','enum { E9 = sizeof(T0*) };','extern T0 v9[];','T0 v9[];','static inline T0 f9(T0 a) { return a; }','static inline int f9(void) { T0 a; return sizeof a; }']
A={'a typedef':'typedef struct s0 T0;\n','nothing':'','a struct':'struct s0;\ntypedef struct s0 T0;\nextern int o0;\n'}
L={'none':'','header':'#include "l.h"\n','own':'struct s0 { int a; };\n','own enum':'struct s0 { int a; };\nenum { E0 = 2 };\nextern int o0;\n'}
cc=sys.argv[1]; W='/dev/shm/later'; shutil.rmtree(W,ignore_errors=True); os.makedirs(W)
open(W+'/l.h','w').write('struct s0 { int a; };\nenum { E0 = 2 };\n')
run=lambda *a:subprocess.run([cc,'-w','-c',*a],cwd=W,capture_output=True)
total=bad=refused=waited=0
for an,a in A.items():
    open(W+'/a.h','w').write(a)
    for f in F:
        open(W+'/s.h','w').write(f+'\n')
        for i,(ln,l) in enumerate(L.items()): open(f'{W}/u{i}.c','w').write('#include "a.h"\n#include "s.h"\n'+l+'int u;\n')
        al=[run(f'u{i}.c','-o','one.o') for i in range(len(L))]
        for i in range(len(L)):
            if al[i].returncode: refused+=1; continue
            for j in range(len(L)):
                if i==j: continue
                total+=1
                q=run(f'u{i}.c',f'u{i}.c',f'u{j}.c')
                if (q.returncode,q.stderr)!=(al[j].returncode,al[j].stderr):
                    bad+=1; print('BAD',an,'|',f,'| before:',list(L)[i],'| then:',list(L)[j],'| alone',al[j].returncode,al[j].stderr[:80],'batch',q.returncode,q.stderr[:80])
print(len(F),'forms',total,'pairs',refused,'refused alone',bad,'bad')
for name,h,u in (('object memcpy','extern int memcpy;\n','struct b { char c[4000]; }; struct b x, y; void f(void) { x = y; }\n'),('object memset','extern int memset[4];\n','void f(void) { char c[5000] = {0}; extern void g(char*); g(c); }\n'),('static memcpy','static void* memcpy(void*, const void*, unsigned long);\n','struct b { char c[4000]; }; struct b x, y; void f(void) { x = y; }\n'),('hidden memcpy','__attribute__((visibility("hidden"))) void* memcpy(void*, const void*, unsigned long);\n','struct b { char c[4000]; }; struct b x, y; void f(void) { x = y; }\n'),('object strlen','extern int strlen;\n','unsigned long f(const char* p) { return __builtin_strlen(p); }\n')):
    open(W+'/s.h','w').write(h); open(W+'/v.c','w').write('#include "s.h"\nint v;\n'); open(W+'/w.c','w').write('#include "s.h"\n'+u)
    x=run('w.c','-o','one.o'); xo=open(W+'/one.o','rb').read() if x.returncode==0 else b''; y=run('v.c','v.c','w.c'); yo=open(W+'/w.o','rb').read() if y.returncode==0 else b''
    print(name,'same' if (x.returncode,x.stderr,xo)==(y.returncode,y.stderr,yo) else 'DIFFERS',x.returncode,x.stderr[:110],y.returncode,y.stderr[:110])
