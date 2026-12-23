#!/usr/bin/env python3
# matrix.py NAME=COMMAND...: every atomic type by every way to reach the object by every operation: which accesses have their lock,
# exchange or fence. Each cell is a unit of its own function, so a refusal hides nothing else.
import subprocess,sys,re,os,collections,concurrent.futures as cf
W='/tmp/claude-0/s/895168080754/scratchpad/atm/w'; os.makedirs(W,exist_ok=True)
T=[('char','_Atomic char','char'),('short','_Atomic short','short'),('int','_Atomic int','int'),('unsigned','_Atomic unsigned','unsigned'),('long','_Atomic long','long'),('_Bool','_Atomic _Bool','_Bool'),
   ('float','_Atomic float','float'),('double','_Atomic double','double'),('int*','int* _Atomic','int*'),('_Atomic(int*)','_Atomic(int*)','int*'),('struct*','struct Q* _Atomic','struct Q*'),('fn*','_Atomic(FP)','FP'),
   ('enum','_Atomic(enum E)','enum E'),('volatile int','volatile _Atomic int','int'),('typedef','AI','int'),('__int128','_Atomic __int128','__int128'),('long double','_Atomic long double','long double'),('struct8','_Atomic struct P8','struct P8')]
PRE='enum E { E0, E1 }; struct Q { int q; }; struct P8 { int a, b; }; typedef void (*FP)(void); typedef _Atomic int AI; extern int c;\n'
# path: declarations with A for the atomic type and V for the plain one, parameters, statements before, the object
P=[('object','extern A x;','','','x'),('static object','static A x; void* k(void) { return &x; }','','','x'),('pointer','','A* p','','*p'),('element','','A* p, int i','','p[i]'),('array object','extern A t[4];','int i','','t[i]'),
   ('pointer to pointer','','A** p','','**p'),('member','struct S { int i; A m; };','struct S* s','','s->m'),('member, struct used before','struct S { int i; A m; }; extern struct S g;','struct S* s','','s->m'),
   ('member of an object','struct S { int i; A m; }; extern struct S g;','','','g.m'),('nested','struct S { struct N { int i; A m; } n; };','struct S* s','','s->n.m'),('anonymous','struct S { int i; struct { A m; }; };','struct S* s','','s->m'),
   ('union','union S { int i; A m; };','union S* s','','s->m'),('member array','struct S { int i; A m[4]; };','struct S* s, int i','','s->m[i]'),('typedef struct','typedef struct { int i; A m; } S;','S* s','','s->m'),
   ('struct in a body','','void* v','struct L { int i; A m; }* l = v;','l->m'),('pointer member','struct S { int i; A* m; };','struct S* s','','*s->m'),('arm','','A* p, A* q','','*(c ? p : q)'),('GNU arm','','A* p, A* q','','*(p ?: q)'),
   ('address and back','extern A x;','','','*&x'),('typeof object','extern A x;','void* v','__typeof__(x)* p = v;','*p'),('typeof cast','extern A x;','void* v','','*(__typeof__(x)*)v'),('cast','','void* v','','*(A*)v'),
   ('comma','','A* p','','*(c, p)'),('call','A* give(void);','','','*give()'),('assigned','','A* p','A* q;','*(q = p)'),('statement expression','','A* p','','*({ p; })'),('auto pointer','extern A x;','','__auto_type p = &x;','*p'),
   ('parenthesis','extern A x;','','','(x)'),('pointer sum','','A* p, long i','','*(p + i)'),('row','extern A t[2][4];','int i, int k','','t[i][k]'),('compound literal','','','A* p = &(A){ 0 }; void use(A*); use(p);','*p'),
   ('_Generic','','A* p','','*_Generic(p, default: p)'),('offset member','struct S { char i[9]; A m; };','struct S* s, long i','','s[i].m'),('member of a call','struct S { int i; A m; }; struct S* give(void);','','','give()->m'),
   ('member, arm','struct S { int i; A m; };','struct S* s, struct S* t','','(c ? s : t)->m'),('address of member','struct S { int i; A m; };','struct S* s','','*&s->m'),('increment','','A* p','','*p++'),('array parameter','','A t[4], int i','','t[i]')]
O=[('store',lambda o:f'{o} = v;','V v'),('load',lambda o:f'return {o};',None),('add',lambda o:f'{o} += 1;',''),('post',lambda o:f'return {o}++;',None),('or',lambda o:f'{o} |= 1;','')]
def valid(t,o):
    if o in ('or',) and t in ('float','double','int*','_Atomic(int*)','struct*','fn*','long double','struct8'): return False
    if o in ('add','post') and t in ('fn*','struct8'): return False
    return True
cells=[(t,p[0],o[0]) for t in T for p in P for o in O if valid(t[0],o[0])]
def unit(t,p,o):
    q=next(x for x in P if x[0]==p); r=next(x for x in O if x[0]==o)
    sub=lambda s:re.sub(r'\bV\b',lambda m:t[2],re.sub(r'\bA\b(?!\w)',lambda m:t[1],s))
    ps=', '.join(x for x in (sub(q[2]),sub(r[2]) if r[2] else '') if x) or 'void'
    return PRE+sub(q[1])+f'\n{t[2] if r[2] is None else "void"} f({ps}) {{ {sub(q[3])} {r[1](q[4])} }}\n'
def ops(obj):
    d=subprocess.run(['objdump','-dr','--no-show-raw-insn','--disassemble=f',obj],capture_output=True,text=True).stdout
    n=[]
    for l in d.split('\n'):
        m=re.match(r'\s+[0-9a-f]+:\s+(.*)$',l)
        if not m: continue
        i=m.group(1)
        if i.startswith('lock '): n.append('lock')
        elif re.match(r'xchg\s.*\(',i): n.append('xchg')
        elif i.startswith('mfence'): n.append('fence')
        elif re.search(r'R_X86_64.*__atomic_|__sync_',i): n.append('libatomic')
    return n
def one(a):
    n,cmd,i=a; t,p,o=cells[i]; f=f'{W}/{n}.{i}'; open(f+'.c','w').write(unit(t,p,o))
    r=subprocess.run(cmd+['-w','-std=gnu17','-c',f+'.c','-o',f+'.o'],capture_output=True,text=True)
    if r.returncode: res='refused' if r.returncode==1 else f'exit {r.returncode}'; msg=r.stderr.strip().split('\n')[0][-160:]
    else: k=ops(f+'.o'); res='atomic' if k else 'plain'; msg=' '.join(k)
    for e in ('.c','.o'):
        try: os.remove(f+e)
        except OSError: pass
    return i,(res,msg)
if __name__=='__main__':
    A={}
    for a in sys.argv[1:]:
        n,c=a.split('=',1)
        with cf.ThreadPoolExecutor(4) as x: A[n]=dict(x.map(one,[(n,c.split(),i) for i in range(len(cells))]))
    ref=list(A)[0]; print(len(cells),'cells;',ref,dict(collections.Counter(v[0] for v in A[ref].values())))
    for n in list(A)[1:]:
        bad=[i for i in range(len(cells)) if A[ref][i][0]=='atomic' and A[n][i][0]=='plain']; rf=[i for i in range(len(cells)) if A[ref][i][0]!='refused' and A[n][i][0] not in ('atomic','plain')]
        need=sum(A[ref][i][0]=='atomic' for i in range(len(cells)))
        print(f'== {n}: {len(bad)} of {need} accesses without their lock or fence, {len(rf)} refused')
        print('  by type:',dict(collections.Counter(cells[i][0][0] for i in bad))); print('  by path:',dict(collections.Counter(cells[i][1] for i in bad))); print('  by operation:',dict(collections.Counter(cells[i][2] for i in bad)))
        m=collections.Counter((A[n][i][1][-90:]) for i in rf); print('  refusals:',m.most_common(5)); open(f'{W}/../{n}.tsv','w').write(''.join('\t'.join((cells[i][0][0],cells[i][1],cells[i][2]))+'\t'+'\t'.join(A[n][i])+'\n' for i in range(len(cells))))
