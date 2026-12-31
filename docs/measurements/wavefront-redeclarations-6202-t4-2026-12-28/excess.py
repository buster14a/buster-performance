# excess.py BINDIR... : values that have no place in their object, right and wrong, in objects that are made and in ones that are not, against clang and gcc
import subprocess,sys,os,collections
from concurrent.futures import ThreadPoolExecutor
W='/dev/shm/ex/'; os.makedirs(W,exist_ok=True)
PRE='struct P { int x, y; }; union U { int i; double d; }; extern int v; extern int *q; int g(int); extern struct P sp; enum { C = 1 };\n'
O={'int':('int',"1"),'arr':('int',"1, 2"),'rec':('struct P',"1, 2"),'recs':('struct P',"{ 1, 2 }"),'un':('union U',"1"),'ptr':('int *',"q"),'str':('char',"'a'")}
X=['3','v','nope','*q','*v','g(1)','g(1, 2)','sp','sp.x','sp.z','{ 3 }','{ nope }','{ 1, { 2, nope } }','{ .x = 3 }','{ .x = nope }','{ x: 3 }','{ x: nope }','{ [0] = 3 }','{ [0] = *v }','"abc"','(struct P){ 1, 2 }','(struct P){ 1, nope }','v ? 1 : 2','v ? sp : 2','(int)sizeof(enum { K = 4 }) + K','K','({ 1; })','({ nope; })','&v','&nope','1, 2, nope','1, 2, 3','','+','{ }',"'a', \"b\" \"c\"",'(1, 2)','{ { { v } } }']
C={'auto':'int f(void) { %s; return sizeof o; }','static':'int f(void) { static %s; return sizeof o; }','file':'%s;','unread':'int f(void) { return sizeof(({ %s; 1; })); }','late':'static inline int h(void) { %s; return sizeof o; } int f(void) { return h(); }'}
def one(k):
    o,x,c=k; t,first=O[o]; decl='%s o%s = { %s, %s }'%(t,{'arr':'[2]','recs':'[1]','str':'[1]'}.get(o,''),first,X[x]); f=W+'%s_%d_%s.c'%k; open(f,'w').write(PRE+C[c]%decl+'\n')
    r=[subprocess.run(['timeout','-s','KILL','20']+d+['-w','-std=gnu17','-c',f,'-o',f+'.%d.o'%n],capture_output=True,text=True) for n,d in enumerate([['clang'],['gcc']]+[e for b in sys.argv[1:] for e in ([b+'/buster-cc'],[b+'/buster-opt','--wf-opt','-O2'])])]
    s=open(f).read().split('\n')[1]; subprocess.run('rm -f %s*'%f,shell=True); return k,s,[(p.returncode,p.stderr.split('\n')[0][-80:]) for p in r]
n=collections.Counter(); names=[os.path.basename(b)+'-'+d for b in sys.argv[1:] for d in('cc','opt')]; shown=collections.Counter()
with ThreadPoolExecutor(4) as ex:
    for k,s,r in ex.map(one,[(o,x,c) for o in O for x in range(len(X)) for c in C]):
        a,b=r[0][0]!=0,r[1][0]!=0
        if a!=b: n['differ']+=1; continue
        n['invalid' if a else 'valid']+=1
        for i,d in enumerate(names):
            if r[i+2][0] not in(0,1): print('CRASH',d,s)
            if (r[i+2][0]!=0)!=a:
                w=d+(' missed' if a else ' FALSE'); n[w]+=1; shown[w]+=1
                if shown[w]<=4: print(w,'|',s,'|',r[i+2][1])
print(dict(n))
