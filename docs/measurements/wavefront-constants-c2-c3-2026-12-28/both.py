# both.py SEED SECONDS FIRST SECOND [ARGS]: random integer initializers, by a build that asks the evaluator of integers first and one that never does,
# and by clang: what is accepted, the bytes, and the object
import random,subprocess,sys,time,tempfile
seed,secs,A,B=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3],sys.argv[4]; extra=sys.argv[5:]
R=random.Random(seed); D=tempfile.mkdtemp()
PRE='''typedef long I; typedef unsigned char B8; enum E { E0, E3 = 3, EN = -2 }; extern unsigned u; extern int n; extern unsigned long ul; extern double d; extern unsigned char uc; int fn(void);
struct S { int m[4]; char c; long l; }; const int k = 5; const unsigned ku = 7; const struct S ks = { { 1, 2, 3 }, 4, 5 };
'''
NUM=['0','1','2','3','7','-1','255','65536','2147483647','4294967295u','1ul','-9223372036854775807l','E0','E3','EN',"'a'",'0x80000000','5ll']
NAME=['u','n','ul','uc','d','fn()','k','ku','ks.c','ks.m[1]']
SIZE=['sizeof(int)','sizeof(struct S)','sizeof(char[E3 + 1])','sizeof(u)','_Alignof(long)','__builtin_offsetof(struct S, m[1])','__builtin_offsetof(struct S, m[k - 4])','sizeof(struct { int q : 3; })','sizeof(enum { Z%d = 4 })','sizeof(1 ? u : -1)','sizeof(int (*)[2])']
z=[0]
def size(): z[0]+=1; s=R.choice(SIZE); return s%z[0] if '%d' in s else s
def e(p):
    if p==0 or R.random()<.25: r=R.random(); return R.choice(NUM) if r<.7 else size() if r<.9 else R.choice(NAME)
    r=R.random(); a=e(p-1); b=e(p-1)
    if r<.4: return '(%s %s %s)'%(a,R.choice('+ - * / % << >> < > == != & | ^'.split()),b)
    if r<.62: return '(%s ? %s : %s)'%(a,*R.choice([(b,R.choice(NAME)),(R.choice(NAME),b),(b,e(p-1)),(b,'(%s + %s)'%(R.choice(NAME),b))]))
    if r<.7: return '(%s %s %s)'%(a,R.choice(['&&','||']),R.choice(NAME+[b]))
    if r<.9: return '(%s)%s'%(R.choice(['I','int','unsigned','char','B8','short','long','unsigned long','_Bool','__int128']),a)
    if r<.95: return '%s%s'%(R.choice(['-','~','!','+']),a)
    return '((%s))'%a
SZ={'int':4,'long':8,'unsigned':4,'short':2,'char':1,'unsigned long':8,'_Bool':1,'__int128':16,'signed char':1}
TY=['int','long','unsigned','short','char','unsigned long','_Bool','__int128','signed char']
def comp(c,src,o): open(D+'/a.c','w').write(src); r=subprocess.run(c+['-c',D+'/a.c','-o',o],capture_output=True,text=True); return r.returncode==0,r.stderr
def data(o):
    subprocess.run(['llvm-objcopy','-O','binary','-j','.data',o,D+'/bin'],check=True); return open(D+'/bin','rb').read()
CL=['clang','-std=gnu17','-w','-O0','-fno-common']
end=time.time()+secs; n=ok=0; diff=vs=0; good=[]
def flush():
    global good,vs,diff
    if not good: return
    src=PRE+'\n'.join('%s v%d[2] = { %s, 77 };'%(t,i,x) for i,(t,x) in enumerate(good)); r=[comp(c,src,D+'/%s.o'%nme) for nme,c in(('a',[A]+extra),('b',[B]+extra))]
    if not(r[0][0] and r[1][0]) or open(D+'/a.o','rb').read()!=open(D+'/b.o','rb').read(): diff+=1; print('OBJECT differs',[x[1][:120] for x in r]); 
    good=[]
while time.time()<end:
    x=e(R.randint(1,5)); t=R.choice(TY); n+=1; s=PRE+'%s v[2] = { %s, %d };\n'%(t,x,1 if t=='_Bool' else 77)
    a,ea=comp([A]+extra,s,D+'/a.o'); b,eb=comp([B]+extra,s,D+'/b.o'); c,_=comp(CL,s,D+'/c.o')
    if a!=b or (a and open(D+'/a.o','rb').read()!=open(D+'/b.o','rb').read()): diff+=1; print('BUILDS',a,b,t,x,'|',ea[-80:].strip(),'|',eb[-80:].strip())
    if not a and not b and ea.split('error: ')[-1]!=eb.split('error: ')[-1]: print('MESSAGE',t,x,'|',ea.split('error: ')[-1].strip(),'|',eb.split('error: ')[-1].strip())
    if a!=c or (a and data(D+'/a.o').rstrip(b'\0')[-SZ[t]-1:]!=data(D+'/c.o').rstrip(b'\0')[-SZ[t]-1:]): vs+=1; print('CLANG',a,c,t,x,'|',ea[-90:].strip())
    ok+=a
    if a: good.append((t,x))
    if len(good)>=50: flush()
flush(); print('seed',seed,'units',n,'accepted',ok,'builds differ',diff,'clang differs',vs)
