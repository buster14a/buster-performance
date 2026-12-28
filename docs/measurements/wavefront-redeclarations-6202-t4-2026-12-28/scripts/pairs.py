#!/usr/bin/env python3
# Crosses declarations of one name at file scope and compares the drivers with clang and gcc.
# usage: pairs.py DRIVERDIR [ref-only]
import subprocess,sys,os,concurrent.futures as cf,json,itertools
D=os.environ.get('OUT','/tmp/claude-0/s/779057794139/scratchpad/pairs'); os.makedirs(D,exist_ok=True)
HEAD='''typedef int T; typedef const int CT; typedef int A3[3]; typedef int A[]; typedef int F(int); typedef int FN(); typedef void V;
struct S { int a; }; struct I; union U { int a; }; enum E { E0 }; enum N { N0 = -1 }; extern int other; int fother(int);
'''
DECL='''int x;
extern int x;
static int x;
int x = 1;
static int x = 1;
extern int x = 1;
T x;
CT x;
signed x;
unsigned x;
long x;
long long x;
char x;
signed char x;
const int x;
volatile int x;
_Atomic int x;
double x;
int *x;
const int *x;
int *const x;
void *x;
enum E x;
enum N x;
struct S x;
union U x;
extern struct I x;
_Thread_local int x;
extern _Thread_local int x;
static _Thread_local int x;
_Thread_local int x = 0;
_Thread_local int x = 1;
int x[];
extern int x[];
int x[3];
extern int x[3];
extern A3 x;
extern A x;
int x[4];
int x[3] = { 1 };
int x[] = { 1, 2, 3 };
int x[] = { 1, 2 };
static int x[3];
int x[0];
extern int x[][3];
extern int x[2][3];
extern int (*x)[];
extern int (*x)[3];
extern int (*x)[4];
int x(void);
extern int x(void);
static int x(void);
int x(void) { return 1; }
static int x(void) { return 1; }
static inline int x(void) { return 1; }
static inline int x(void);
inline int x(void) { return 1; }
extern inline int x(void) { return 1; }
extern inline __attribute__((gnu_inline)) int x(void) { return 1; }
int x();
int x() { return 1; }
int x(int);
int x(const int a);
int x(T);
int x(int a) { return a; }
static inline int x(int a) { return a; }
F x;
FN x;
int x(a) int a; { return a; }
int x(a) float a; { return 1; }
int x(a, b) int a, b; { return a; }
int x(unsigned);
int x(char);
int x(float);
int x(double);
int x(int, int);
int x(int, ...);
long x(void);
void x(void);
const int x(void);
_Atomic int x(void);
double x(void);
int *x(void);
int x(int *);
int x(int[3]);
int x(const int *);
int x(int (*)[]);
int x(int (*)[3]);
int x(int (*)[4]);
int x(int (*a)[]) { return 0; }
int x(int (*)(int));
int x(int (int));
int x(int (*)());
int x(struct S);
int x(struct S *);
int x(enum E);
int x(void (*cb)(int, char *), int n);
int x(void (*)(int, char *), int);
double x(double);
double x(double a) { return a; }
struct S x(void);
struct S x(struct S);
int (*x(void))[];
int (*x(void))[3];
int (*x(int))(int);
typedef int x;
typedef T x;
typedef long x;
typedef const int x;
typedef int x[];
typedef int x[3];
typedef int x(void);
typedef int x();
typedef int x(int);
typedef struct S x;
typedef union U x;
typedef struct S *x;
typedef int *x;
typedef enum E x;
typedef int (*x)(int);
typedef int x __attribute__((aligned(16)));
enum { x };
enum { x = 1 };
enum { x = 1l << 40 };
struct x;
struct x { int a; };
union x;
union x { int a; };
enum x { x_y };
enum x { x_z };
struct x *x_p;
union x *x_u;
extern enum x *x_e;
typedef struct x x;
typedef struct x { int a; } x;
typedef union x { int a; } x;
extern int x __attribute__((aligned(64)));
int x __attribute__((weak));
int x(void) __attribute__((noreturn));
int x(void) __asm__("y");
extern __typeof(fother) x __attribute__((alias("fother_def")));'''.split('\n')
DECL=[d for d in DECL if 'fother_def' not in d]
def run(cmd):
    try: r=subprocess.run(cmd,capture_output=True,text=True,timeout=30)
    except subprocess.TimeoutExpired: return ('time','')
    return (r.returncode,(r.stderr or '').strip())
def ref(a,b,fn):
    p='%s/%s.c'%(D,fn)
    open(p,'w').write(HEAD+a+'\n'+b+'\n')
    c=run(['clang','-std=gnu17','-w','-fsyntax-only',p]); g=run(['gcc','-std=gnu17','-w','-fsyntax-only',p])
    return c[0]==0,g[0]==0,[l for l in c[1].split('\n') if 'error' in l][:1],[l for l in g[1].split('\n') if 'error' in l][:1]
if __name__=='__main__':
    cells=[(a,b) for a in DECL for b in DECL]
    rf=os.path.expanduser('~/t4/pairs.ref.json')
    refs=json.load(open(rf)) if os.path.exists(rf) else {}
    ex=cf.ThreadPoolExecutor(6)
    todo=[(i,a,b) for i,(a,b) in enumerate(cells) if a+'\n'+b not in refs]
    for (i,a,b),r in zip(todo,ex.map(lambda t: ref(t[1],t[2],'r%d'%t[0]),todo)): refs[a+'\n'+b]=r
    if todo: json.dump(refs,open(rf,'w'))
    if len(sys.argv)<2: print(len(cells),'cells; clang ok',sum(refs[a+'\n'+b][0] for a,b in cells),'gcc ok',sum(refs[a+'\n'+b][1] for a,b in cells),'differ',sum(refs[a+'\n'+b][0]!=refs[a+'\n'+b][1] for a,b in cells)); sys.exit()
    B=sys.argv[1]
    drivers={'cc':[B+'/buster-cc','-c'],'opt':[B+'/buster-opt','--wf-opt','-O2','-c']}
    for name,cmd in drivers.items():
        def one(t):
            i,(a,b)=t; p='%s/%s%d.c'%(D,name,i); open(p,'w').write(HEAD+a+'\n'+b+'\n')
            return run(cmd+[p,'-o',p+'.o'])
        n={'missing':[], 'false':[], 'split':[], 'odd':[]}; good=0
        for (a,b),r in zip(cells,ex.map(one,enumerate(cells))):
            c,g,ce,ge=refs[a+'\n'+b]; ok=r[0]==0
            if r[0] not in (0,1) or (r[0]==1 and not r[1]): n['odd'].append((a,b,r))
            if c==g:
                if ok==c: good+=1
                elif ok: n['missing'].append((a,b,ce))
                else: n['false'].append((a,b,r[1]))
            else: n['split'].append((a,b,'clang '+('ok' if c else 'no')+' gcc '+('ok' if g else 'no')+' we '+('ok' if ok else 'no'),ce or ge))
        print(name,'right',good,{k:len(v) for k,v in n.items()})
        json.dump(n,open('%s/%s.json'%(os.path.expanduser('~/t4'),name),'w'),indent=0)
