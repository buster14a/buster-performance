#!/usr/bin/env python3
# contexts.py CC...: 20 projects whose last unit has a header declaration that was right in the units before and is wrong there, and that it does not
# name. Says for each compiler whether the unit gets the same exit status and words in a batch as alone.
import os,subprocess,sys,shutil
# each case: files, units in order; the last one must give alone what it gives behind the others
C={
'typeof_obj':({'h.h':'extern __typeof__(ctx) v2;\n'},['int ctx;\n#include "h.h"\n','int ctx;\n#include "h.h"\n','#include "h.h"\nint u;\n']),
'bound_enum':({'h.h':'extern int arr[N];\n','n.h':'enum { N = 3 };\n'},['#include "n.h"\n#include "h.h"\n']*2+['#include "h.h"\nint u;\n']),
'bound_sizeof':({'h.h':'extern int arr[sizeof(ctx)];\n','n.h':'extern int ctx;\n'},['#include "n.h"\n#include "h.h"\n']*2+['#include "h.h"\nint u;\n']),
'param_type':({'h.h':'int f(int a, T b);\n','n.h':'typedef int T;\n'},['#include "n.h"\n#include "h.h"\n']*2+['#include "h.h"\nint u;\n']),
'conflict':({'a.h':'int foo(void);\n','b.h':'long foo(void);\n'},['#include "a.h"\n','#include "b.h"\n','#include "a.h"\n','#include "b.h"\n','#include "a.h"\n#include "b.h"\nint u;\n']),
'incomplete_member':({'a.h':'typedef struct s T;\n','b.h':'struct s { int x; };\n','c.h':'struct q { T m; };\n'},['#include "a.h"\n#include "b.h"\n#include "c.h"\n']*2+['#include "a.h"\n#include "c.h"\nint u;\n']),
'incomplete_array':({'a.h':'typedef struct s T;\n','b.h':'struct s { int x; };\n','c.h':'extern T m[2];\n'},['#include "a.h"\n#include "b.h"\n#include "c.h"\n']*2+['#include "a.h"\n#include "c.h"\nint u;\n']),
'inline_member':({'b.h':'struct s { int x; };\n','c.h':'struct s;\nstatic inline int g(struct s* p) { return p->x; }\n'},['#include "b.h"\n#include "c.h"\n']*2+['#include "c.h"\nint u;\n']),
'inline_callee':({'b.h':'int callee(int);\n','c.h':'static inline int g(int p) { return callee(p); }\n'},['#include "b.h"\n#include "c.h"\n']*2+['#include "c.h"\nint u;\n']),
'enum_value':({'b.h':'enum { E0 = 3 };\n','c.h':'enum { E1 = E0 + 1 };\n'},['#include "b.h"\n#include "c.h"\n']*2+['#include "c.h"\nint u;\n']),
'bitfield':({'b.h':'enum { W = 3 };\n','b2.h':'enum { W = 70 };\n','c.h':'struct bf { int x : W; };\n'},['#include "b.h"\n#include "c.h"\n']*2+['#include "b2.h"\n','#include "b2.h"\n#include "c.h"\nint u;\n']),
'type_changes':({'c.h':'extern int a[(int)(T)1];\n'},['typedef int T;\n#include "c.h"\n']*2+['typedef struct { int a; } T;\n#include "c.h"\nint u;\n']),
'type_changes_h':({'b.h':'typedef int T;\n','b2.h':'typedef struct { int a; } T;\n','c.h':'extern int a[(int)(T)1];\n'},['#include "b.h"\n#include "c.h"\n']*2+['#include "b2.h"\n','#include "b2.h"\n#include "c.h"\nint u;\n']),
'tag_kind':({'a.h':'struct k;\nint fa(struct k*);\n','b.h':'union k;\nint fb(union k*);\n'},['#include "a.h"\n','#include "b.h"\n','#include "a.h"\n','#include "b.h"\n','#include "a.h"\n#include "b.h"\nint u;\n']),
'redefined_struct':({'a.h':'struct k { int a; };\n','b.h':'struct k { int b; };\n'},['#include "a.h"\n','#include "b.h"\n','#include "a.h"\n','#include "b.h"\n','#include "a.h"\n#include "b.h"\nint u;\n']),
'typedef_conflict':({'a.h':'typedef int K;\n','b.h':'typedef long K;\n'},['#include "a.h"\n','#include "b.h"\n','#include "a.h"\n','#include "b.h"\n','#include "a.h"\n#include "b.h"\nint u;\n']),
'late_type':({'a.h':'int fa(T);\n','b.h':'typedef int T;\n'},['#include "b.h"\n#include "a.h"\n']*2+['#include "a.h"\n#include "b.h"\nint u;\n']),
'object_not_type':({'a.h':'typedef int T;\n','a2.h':'extern int T;\n','c.h':'int fc(int, T);\n'},['#include "a.h"\n#include "c.h"\n']*2+['#include "a2.h"\n','#include "a2.h"\n#include "c.h"\nint u;\n']),
'own_between':({'a.h':'typedef struct s T;\n','c.h':'extern T m[2];\n'},['#include "a.h"\nstruct s { int x; };\n#include "c.h"\n']*2+['#include "a.h"\n#include "c.h"\nint u;\n']),
'alignas':({'b.h':'enum { AL = 8 };\n','b2.h':'enum { AL = 7 };\n','c.h':'extern _Alignas(AL) int z;\n'},['#include "b.h"\n#include "c.h"\n']*2+['#include "b2.h"\n','#include "b2.h"\n#include "c.h"\nint u;\n']),
}
ccs=sys.argv[1:]; W='/dev/shm/contexts'
only=os.environ.get('ONLY')
bad={c:0 for c in ccs}
for name,(hs,us) in C.items():
    if only and only!=name: continue
    shutil.rmtree(W,ignore_errors=True); os.makedirs(W)
    for f,t in hs.items(): open(f'{W}/{f}','w').write(t)
    names=[]
    for i,u in enumerate(us): open(f'{W}/u{i}.c','w').write(u); names.append(f'u{i}.c')
    out=[]
    for c in ccs:
        a=subprocess.run([c,'-w','-c',names[-1],'-o','alone.o'],cwd=W,capture_output=True,text=True)
        b=subprocess.run([c,'-w','-c']+names,cwd=W,capture_output=True,text=True)
        lines=[l for l in b.stderr.splitlines() if names[-1] in l or 'h:' in l]
        same=(a.returncode==0)==(b.returncode==0) and a.stderr==b.stderr
        bad[c]+=not same
        out.append(f"{'same' if same else 'LOST'} alone {a.returncode} batch {b.returncode} [{(a.stderr or '-').strip()[:70]}]")
    print(f'{name:18}',' | '.join(out))
print(bad)
