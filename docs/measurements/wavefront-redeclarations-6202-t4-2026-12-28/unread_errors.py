# unread_errors.py BINDIR [SHOW]: an error, or its valid control, in a part of an operand that nobody evaluates, against clang and gcc.
import subprocess,sys,os,itertools,collections
from concurrent.futures import ThreadPoolExecutor
B=sys.argv[1]; SHOW=int(sys.argv[2]) if len(sys.argv)>2 else 10; W='/dev/shm/ue_'+os.path.basename(B)+'/'; subprocess.run(['mkdir','-p',W])
PRE='struct S { int a; int b[3]; }; struct T { struct S s; int c; }; extern struct S s; extern struct T t; int g(int); extern int *q; extern int v; enum { C = 2 };\n'
E={'name':('nope','v'),'deref':('*v','*q'),'struct':('s + 1','s.a + 1'),'member':('s.nope','s.b[1]'),'arrow':('q->a','(&s)->a'),'args':('g(1, 2)','g(1)'),'call':('v(1)','g(v)'),'sub':('v[v]','q[v]'),'inner':('sizeof(nope)','sizeof(v)'),'cast':('(struct S)v','(long)v'),'tag':('sizeof(union S)','sizeof(struct S)'),'cond':('v ? s : 1','v ? 2 : 1'),'deep':('g(g(nope))','g(g(v))'),'undecl':('nofn(v)','g(v)')}
P={ 'lit':'((int[]){ 1, (int)(@) })[0]','lit1':'((int[2]){ (int)(@) })[0]','litd':'((int[4]){ [1] = (int)(@), 2 })[0]','litx':'((int[]){ [C] = 1, (int)(@) })[0]','lits':'((struct S){ (int)(@), { 1 } }).a','litm':'((struct S){ .b[1] = (int)(@) }).a','litn':'((struct T){ { 1, { 2, (int)(@) } }, 3 }).c','lite':'((struct T){ .s = { .b = { [2] = (int)(@) } } }).c',
 'expr':'({ (void)(@); 1; })','expr2':'({ v; @; v; })','init':'({ int k = (int)(@); 1; })','init2':'({ int j = 1, k = (int)(@), l = 2; j; })','initl':'({ int k[] = { 1, (int)(@) }; k[0]; })','if':'({ if (@) v; 1; })','ifb':'({ if (v) { (void)(@); } else v; 1; })','else':'({ if (v) v; else (void)(@); 1; })','while':'({ while (@) v; 1; })','whileb':'({ while (v) { int k = (int)(@); } 1; })','for1':'({ for ((void)(@); v; ) v; 1; })','for2':'({ for (; @; ) v; 1; })','for3':'({ for (int i = 0; i < 2; i += (int)(@)) v; 1; })','forb':'({ for (int i = 0; i < 2; i++) { (void)(@); } 1; })','do':'({ do v; while (@); 1; })','dob':'({ do { (void)(@); } while (v); 1; })','switch':'({ switch ((int)(@)) { default: v; } 1; })','switchb':'({ switch (v) { case 1: (void)(@); break; default: v; } 1; })','block':'({ { { (void)(@); } } 1; })','label':'({ l: (void)(@); 1; })','last':'({ 1; (int)(@); })','nest':'({ int k = ({ (void)(@); 2; }); k; })',
 'choose':'__builtin_choose_expr(1, 2, @)','choose0':'__builtin_choose_expr(0, @, 2)','constp':'__builtin_constant_p(@)','comma':'((void)(@), 1)','or':'(1 || (int)(@))'}
C={'sizeof':'int f(void) { return sizeof(@); }','typeof':'int f(void) { __typeof__(@) x = 1; return x; }','size':'int f(void) { int a[sizeof(@)]; return sizeof a; }','eval':'int f(void) { return @; }','dead':'int f(void) { if (0) return @; return 0; }','file':'int a[sizeof(@)];','enum':'enum { A = sizeof(@) };','member':'struct U { char a[sizeof(@)]; };','generic':'int f(void) { return _Generic(@, default: 1); }','constp':'int f(void) { return __builtin_constant_p(@); }'}
K=[(e,p,c,w) for e in E for p in P for c in C for w in (0,1) if not (c in('file','enum','member') and '({' in P[p])]
if os.environ.get('EVERY'): K=K[int(os.environ.get('FROM','0'))::int(os.environ['EVERY'])]
def rc(c,f,n):
    r=subprocess.run(c+['-w','-std=gnu17','-c',f,'-o',f[:-2]+'.%d.o'%n],capture_output=True,text=True)
    return r.returncode==0,(r.stderr.split('\n')[0][-90:] if r.returncode else '')
def one(k):
    e,p,c,w=k; f=W+'%s_%s_%s_%d.c'%k; t=PRE+C[c].replace('@',P[p].replace('@',E[e][w]))+'\n'; open(f,'w').write(t)
    r=[rc(['clang'],f,0),rc(['gcc'],f,1),rc([B+'/buster-cc'],f,2),rc([B+'/buster-opt','--wf-opt','-O2'],f,3)]
    subprocess.run('rm -f '+f[:-2]+'.*',shell=True); return k,t,r
n=collections.Counter(); by=collections.Counter(); shown=0
with ThreadPoolExecutor(4) as ex:
    for k,t,r in ex.map(one,K):
        if r[0][0]!=r[1][0]: n['differ']+=1; continue
        n['valid' if r[0][0] else 'invalid']+=1
        for i,d in ((2,'cc'),(3,'opt')):
            if r[i][0]!=r[0][0]:
                w='missed' if r[i][0] else 'FALSE'; (os.environ.get('MISS') and w=='missed' and d=='cc' and print('MISS',k,t.split('\n')[1])); n[d+' '+w]+=1; by[(d,w,k[1])]+=1; by[(d,w,k[2])]+=1; by[(d,w,k[0])]+=1
                if w=='FALSE' and shown<SHOW: shown+=1; print(d,w,k,r[i][1],t.split('\n')[1])
print(len(K),dict(n))
for d in('cc','opt'):
    for w in('missed','FALSE'): print(d,w,sorted(((v,k[2]) for k,v in by.items() if k[0]==d and k[1]==w),reverse=True)[:60])
subprocess.run(['rm','-rf',W])
