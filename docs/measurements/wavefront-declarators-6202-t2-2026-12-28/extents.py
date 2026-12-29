# Extents x forms of declaration: verdict and values of the size, compared with clang and gcc; and with main.
import subprocess,os,sys,concurrent.futures as cf
S=os.getcwd(); # has m12/ and mn12/, the drivers of the branch and of main
W=S+'/extw'; os.makedirs(W,exist_ok=True)
E=['3','k','(int)3.9','(int)(3.0+k-k)','1?3:n','n','c()','(c(),3)','-1','k-4','(int){3}','sizeof(int[n])','sizeof(int[c()])','__builtin_popcount(7)','2147483647+1','0*n+3','undeclared']
F={'auto':'int a[E];S(a)','static':'static int a[E];S(a)','paren':'static int (a)[E];S(a)','extern':'extern int a[E];S(a)','tls':'static _Thread_local int a[E];S(a)',
'static2':'static int a[2][E];S(a)','init':'int a[E]={1};S(a)','sinit':'static int a[E]={1};S(a)','ptr':'int (*p)[E]=0;S(*p)','sptr':'static int (*p)[E];S(*p)','eptr':'extern int (*p)[E];S(*p)',
'arrp':'static int *a[E];S(a)','fnptr':'static int (*a[E])(void);S(a)','typedef':'typedef int T[E];S(T)','name':'S(int[E])','name2':'S(int(*)[E])','lit':'S(((int[E]){1}))','cast':'S(*(int(*)[E])0)','list':'int z,a[E],*b=a;S(a)',
'member':'struct{int a[E];}s;S(s)','block_fn':'int g(int (*a)[E]);S(int)','tof':'__typeof__(int[E]) a;S(a)','atomicp':'int (*_Atomic p)[E];S(*p)'}
G={'gfile':('int a[E];','a'),'gptr':('int (*p)[E];','*p'),'gparen':('static int (a)[E];','a'),'gtypedef':('typedef int T[E];','T'),'gext':('extern int a[E];','a'),'gmem':('struct Q{int a[E];};','struct Q')}
P={'par':'int (*a)[E]','par2':'int a[2][E]','parown':'int a[E]'}
H='int calls;static int c(void){calls++;return 3;}static const int k=3;int printf(const char*,...);\n'
def units():
    for e in E:
        for f,b in F.items(): yield f,e,H+'int f(int n){'+b.replace('E',e).replace('S(','long r=(long)sizeof(',1)+';return (int)r+calls*1000;}\nint main(void){printf("%d\\n",f(3));}\n'
        for f,(d,x) in G.items(): yield f,e,H+d.replace('E',e)+'int main(void){printf("%d\\n",(int)sizeof('+x+')+calls*1000);}\n'
        for f,d in P.items(): yield f,e,H+'int f(int n,'+d.replace('E',e)+'){return (int)sizeof(*a)+calls*1000;}\nint main(void){printf("%d\\n",f(3,0));}\n'
def one(t):
    i,(f,e,src)=t; base='%s/%d'%(W,i); open(base+'.c','w').write(src); r=[]
    for j,c in enumerate(CC):
        q=subprocess.run(c+['-std=gnu17','-w','-c',base+'.c','-o',base+'.%d.o'%j],capture_output=True,text=True)
        if q.returncode: r.append('refused' if q.returncode==1 else 'CRASH%d'%q.returncode); continue
        if subprocess.run(['clang',base+'.%d.o'%j,'-o',base+'.%d'%j],capture_output=True).returncode: r.append('ok'); continue
        r.append(subprocess.run([base+'.%d'%j],capture_output=True,text=True).stdout.strip())
    return f,e,r
CC=[['clang'],['gcc'],[S+'/m12/buster-cc'],[S+'/m12/buster-opt','--wf-opt','-O2'],[S+'/mn12/buster-cc'],[S+'/mn12/buster-opt','--wf-opt','-O2']]
n=bad=worse=0
with cf.ThreadPoolExecutor(4) as x:
    for f,e,r in x.map(one,enumerate(units())):
        n+=1; right=r[2] in r[:2] and r[3] in r[:2]; mright=r[4] in r[:2] and r[5] in r[:2]
        bad+=not right; worse+=(not right and mright)
        if not right: print(f,e,'| clang',r[0],'gcc',r[1],'| T2',r[2],r[3],'| main',r[4],r[5])
print(n,'units',bad,'like neither',worse,'of them right on main')
