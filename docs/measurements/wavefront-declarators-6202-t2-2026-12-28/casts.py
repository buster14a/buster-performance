import subprocess,os,itertools,concurrent.futures as cf
W='castw'; os.makedirs(W,exist_ok=True)
T=['int','double','int*','A','F','int[n]','struct S','union U','V','W','_Complex double','void','void*','int(*)[n]','_Atomic int','E','_Bool']
O=['i','d','p','a','f','s','u','v','w','z','(void)0','0','ai','e','q']
P={'run':'(void)((T)(O));','sizeof':'(void)sizeof((T)(O));','typeof':'__typeof__((T)(O)) *r = 0; (void)r;','generic':'(void)_Generic(((T)(O)), default: 1);'}
H='struct S{int x;};union U{int i;float f;};typedef int A[3];typedef int F(int);typedef int V __attribute__((vector_size(8)));typedef float W __attribute__((vector_size(16)));enum E_{e0};typedef enum E_ E;\nvoid t(int n,int i,double d,int*p,struct S s,union U u,V v,W w,_Complex double z,_Atomic int ai,E e,void*q){extern A a;extern F f;\n'
D=[['clang'],['gcc'],['m18/buster-cc'],['m18/buster-opt','--wf-opt','-O2'],['mn18/buster-cc'],['mn18/buster-opt','--wf-opt','-O2']]
def one(x):
    i,(t,o,p)=x; f='%s/%d.c'%(W,i); open(f,'w').write(H+P[p].replace('(T)','('+t+')').replace('(O)','('+o+')')+'}\n')
    return t,o,p,[subprocess.run(c+['-std=gnu17','-w','-c',f,'-o','%s/%d.%d.o'%(W,i,j)],capture_output=True).returncode for j,c in enumerate(D)]
n=0;bad=[]
with cf.ThreadPoolExecutor(4) as ex:
    for t,o,p,r in ex.map(one,enumerate(itertools.product(T,O,P))):
        n+=1; ok=lambda k:r[k] in (0,1) and (r[k]!=0)==(r[0]!=0)  or (r[k] in(0,1) and (r[k]!=0)==(r[1]!=0))
        if not(ok(2) and ok(3)): bad.append((t,o,p,r,ok(4) and ok(5)))
print(n,'units',len(bad),'like neither',sum(b[4] for b in bad),'right on main'); print(*[b for b in bad if b[4]][:12],sep='\n'); print(*[b for b in bad if not b[4]][:12],sep='\n')
