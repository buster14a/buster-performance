# scopes_rand.py BINDIR N SEED: 2 to 5 declarations of one name at file scope, in blocks, nested blocks, parameters and for clauses.
# Verdicts of clang and gcc against both drivers', and for units that both accept, the value of a use at the end of each block.
import random,subprocess,sys,tempfile
from concurrent.futures import ThreadPoolExecutor
B,N,S=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); R=random.Random(S)
OBJ=['extern int x;','extern int x;','extern long x;','extern int x[];','extern int x[3];','extern int x[4];','extern _Thread_local int x;','extern const int x;','extern int (*x)[];','extern int (*x)[2];']
FUN=['int x(void);','int x();','int x(int);','int x(int a);','int x(float);','long x(void);','FN x;','int x(int (*)[]);','int x(int (*)[3]);']
LOC0=['int x;','long x;','static int x;','static int x = 1;','int x = 2;','typedef int x;','enum { x = 3 };','char x[5];','static int x[] = { 1, 2 };']
FILE=['int x;','static int x;','int x = 1;','long x;','int x[3];','int x[] = { 1, 2, 3 };','static int x(void);','int x(void) { return 1; }','static int x(void) { return 1; }','int x() { return 1; }','int x(a) int a; { return a; }','typedef int x;','_Thread_local int x;']
OA=['extern int x;','extern int x;','extern int x;']; OB=['extern int x[];','extern int x[3];','extern int x[];']; FA=['int x();','int x(int);','int x(int a);','int x(const int);']; FB=['int x(void);','int x();','FN x;']; FC=['int x(int (*)[]);','int x(int (*a)[3]);','int x();']; OC=['extern int (*x)[];','extern int (*x)[2];']
def fam():
    f=R.random()
    return OBJ if f<.12 else FUN if f<.24 else OBJ+FUN if f<.27 else R.choice([OA,OB,OC,FA,FB,FC])
def block(f,d=0):
    out=[]
    for _ in range(R.choice([1,1,2])):
        r=R.random()
        if r<.62: out.append(R.choice(f))
        elif r<.7: out.append(R.choice(LOC0))
        elif d<2: out.append('{ '+block(f,d+1)+' }')
    if R.random()<.35: out.append('s += sizeof(x);' if f in (OBJ,OA,OB,OC) else 's += sizeof(__typeof__(x) *);')
    if d<2 and R.random()<.25: out.append('{ '+block(f,d+1)+' }')
    if R.random()<.12: out.append('for (int x = 0; x < 1; x++) { '+block(f,3)+' }')
    return ' '.join(out)
def case():
    calls=[]; f=fam(); s='typedef int FN(void);\nstatic int s;\n'; n=0
    for i in range(R.choice([2,2,3,3,4])):
        if R.random()<.45: s+=(R.choice(f) if R.random()<.6 else R.choice([d for d in FILE if ('(' in d)==(f in (FUN,FA,FB,FC)) or f is None or R.random()<.15]))+'\n'
        else:
            q=R.choice(['','','','','static inline ','static '])
            a=R.choice(['void','void','int x','int y']); s+='%sint f%d(%s) { %s return s; }\n'%(q,n,a,block(f)); calls.append('f%d(%s)'%(n,'' if a=='void' else '1')); n+=1
    return s+'int use(void) { return %s; }\n'%(' + '.join(calls) or '0')
ran=[0]
D=tempfile.mkdtemp(dir='/dev/shm'); import atexit,shutil; atexit.register(shutil.rmtree,D,True)
def run(k):
    i,s=k; f='%s/%d.c'%(D,i); open(f,'w').write(s)
    v=[subprocess.run(c+[f],capture_output=True,text=True) for c in (['clang','-std=gnu17','-w','-c','-o',f+'.c.o'],['gcc','-std=gnu17','-w','-c','-o',f+'.g.o'],
       [B+'/buster-cc','-w','-o',f+'.o','-c'],[B+'/buster-opt','--wf-opt','-O2','-w','-o',f+'2.o','-c'])]
    out=[]
    if all(x.returncode==0 for x in v):
        for o in ('.c.o','.g.o','.o','2.o'):
            l=subprocess.run(['clang','-w',f+o,'/root/t4/usemain.o','-o',f+o+'.x'],capture_output=True)
            out.append('nolink' if l.returncode else subprocess.run([f+o+'.x'],capture_output=True,text=True).stdout)
        if len(set(out))>1 and out[0]==out[1]: return s,[False,False,True,True],'VALUE '+repr(out),[0,0,0,0]
    if out and out[0]!='nolink': ran[0]+=1
    return s,[x.returncode!=0 for x in v],(v[2].stderr+v[3].stderr+v[0].stderr)[:300],[x.returncode for x in v]
late=bad=n=no=split=ab=0; kinds={}
with ThreadPoolExecutor(4) as ex:
    for s,v,e,rc in ex.map(run,enumerate(case() for _ in range(N))):
        n+=1
        if any(r not in (0,1) for r in rc[2:]): ab+=1; print('ABNORMAL',rc,s)
        if v[0]!=v[1]: split+=1; continue
        no+=v[0]
        if v[0] and v[3] and not v[2]: late+=1; continue # -O0 sees later declarations (#6172)
        if v[2]!=v[0] or v[3]!=v[0]:
            bad+=1
            if bad<=int(sys.argv[4] if len(sys.argv)>4 else 6): print('BAD cc=%d opt=%d refs=%d'%(v[2],v[3],v[0]),'\n'+s.split('\n',2)[2]+'   '+e.replace('\n','\n   '))
print(n,'units,',split,'where clang and gcc differ,',no,'refused by both,',bad,'bad,',ab,'abnormal,',late,'late,',ran[0],'run')
