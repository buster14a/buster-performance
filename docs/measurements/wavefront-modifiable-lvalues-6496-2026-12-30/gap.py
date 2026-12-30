# gap.py DRV: stores behind prefix chains with ++, against clang and gcc
import subprocess,sys,os,itertools
S=os.environ['S']; D=S+'/'+sys.argv[1]
P='int** fpp(void); extern int **pp,*p,*q; extern const int* cp; extern int gi; '
heads=['','i + ','i * ','i ? 1 : ','i ? gi = 1 : ','if (i) ','L: ','(void)','sizeof ','i, ','i = ','return ','-','!','++','*&','for (;;) ']
chains=['*','**','*(long*)','*(long*)(void*)','*(int*)(long)','*__extension__ ','*__extension__ (long*)','*(long*)__extension__ ','(long)','-','~(long)','(long*)','*(int*)-(long)','*(int*)~(long)','&*','*&*','','__extension__ *','(long)*','-*','*(char**)&*']
ops=['++p','--p','++(p)','++pp[1]','++*pp','p','*pp','(p + 1)','(*pp + i)','(**pp + i)','(**fpp() - 1)','(*++*pp)','((long*)++p)','++i','++cp','p++','(p++)','fpp()']
sts=[' = 1',' += 1','++']
F=[]
for h,c,o,st in itertools.product(heads,chains,ops,sts): F.append(f'int f{len(F)}(int i, int* p) {{ {h}{c}{o}{st}; return 0; }}')
def errs(cc,f):
    r=subprocess.run([*cc,f],capture_output=True,text=True); 
    if r.returncode not in (0,1): print('died',cc,r.returncode); 
    return {int(l.split(':')[1]) for l in r.stderr.split('\n') if ' error: ' in l and l.split(':')[1].isdigit()}
N=2000; bad=0; n=0
from concurrent.futures import ThreadPoolExecutor
def one(b):
    L=F[b:b+N]; f=f'gap{b}.c'; open(f,'w').write(P+'\n'+'\n'.join(L)+'\n'); a=errs(['clang','-w','-std=gnu17','-fsyntax-only','-ferror-limit=0'],f); out=[]
    good=[x for i,x in enumerate(L) if i+2 not in a]; wr=[x for i,x in enumerate(L) if i+2 in a]
    for d in (['buster-cc'],['buster-opt','-O2']):
        def rc(xs,k): g=f'gap{b}{k}.c'; open(g,'w').write(P+'\n'+'\n'.join(xs)+'\n'); return subprocess.run([D+'/'+d[0],*d[1:],'-w','-c',g,'-o',g+'.o'],capture_output=True,text=True)
        def split(xs):
            if not xs or rc(xs,'g').returncode==0: return []
            return xs if len(xs)==1 else split(xs[:len(xs)//2])+split(xs[len(xs)//2:])
        out+=[('REFUSES',d[0],x,rc([x],'g').stderr.split('\n')[0]) for x in split(good)]
        out+=[('ACCEPTS',d[0],x,'') for x in wr if rc([x],'w').returncode==0]
    return out,len(good),len(wr)
with ThreadPoolExecutor(4) as X: R=list(X.map(one,range(0,len(F),N)))
O=[x for r in R for x in r[0]]; print(len(F),'functions,',sum(r[1] for r in R),'valid; wrong',len(O),'refuses',sum(x[0]=='REFUSES' for x in O))
import collections; seen=collections.Counter()
for x in O:
    k=(x[0],x[2].split('{ ')[1][:10]); seen[k]+=1
    if seen[k]<=2 and sum(seen.values())<int(sys.argv[2]) : print(x[0],x[1],x[2].split('{ ',1)[1].replace(' return 0; }',''),x[3][-70:])
