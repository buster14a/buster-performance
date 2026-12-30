# proto_tags.py BINDIR... : tags in prototypes, used or not, against what the file declares in front of them and behind them, with clang and gcc.
import subprocess,sys,os,itertools,collections
from concurrent.futures import ThreadPoolExecutor
W='/dev/shm/pt/'; subprocess.run(['mkdir','-p',W])
D={'none':'','s':'struct S { int a; };','sf':'struct S;','u':'union S { int a; };','uf':'union S;','e':'enum S { E };','other':'struct T { int a; };'}
L={'sp':'struct S *p','up':'union S *p','ep':'enum S *p','ev':'enum S p','two':'struct S *p, union S *q','two2':'enum S *p, struct S *q','same':'union S *p, union S *q','own':'struct S { int b; } *p, struct S *q','ownu':'struct S { int b; } *p, union S *q',
 'inner':'int (*g)(union S *)','inner2':'int (*g)(struct S *), union S *q','inner3':'int (*g)(struct S { int c; } *), union S *q','size':'int p[sizeof(union S *)]','qual':'const union S *const p','late':'int a, int b, int c, int d, const char *n, struct T *t, union S *p',
 'long':', '.join('int a%d'%i for i in range(20))+', union S *p','mixed':'struct T *t, union S *p','member':'struct T { union S *m; } *p, union S *q'}
F={'proto':'int d(@);','static':'static int d(@); int k(void) { return 1; }','twice':'int d(@); int d();','ptr':'int *d(@), x;','behind':'int c(int), d(@);','ret':'struct S *d(@);','td':'typedef int d(@);','ext':'extern int d(@);'}
def rc(c,f,n):
    r=subprocess.run(c+['-w','-std=gnu17','-c',f,'-o',f[:-2]+'.%d.o'%n],capture_output=True,text=True); return r.returncode==0,(r.stderr.split('\n')[0][-90:] if r.returncode else '')
def one(k):
    a,l,f,b,u=k; t='%s\n%s\n%s\n'%(D[a],F[f].replace('@',L[l]),D[b])+('int use(void) { return sizeof d(0) != 0; }\n' if u else ''); n=W+'_'.join(map(str,k))+'.c'; open(n,'w').write(t)
    r=[rc(['clang'],n,0),rc(['gcc'],n,1)]+[rc([B+'/'+d[0]]+d[1:],n,2) for B in sys.argv[1:] for d in (['buster-cc'],['buster-opt','--wf-opt','-O2'])]
    subprocess.run('rm -f '+n[:-2]+'.*',shell=True); return k,t,r
K=[(a,l,f,b,u) for a in D for l in L for f in F for b in ('none','s','u') for u in ((0,1) if f=='proto' else (0,))]
n=collections.Counter(); names=[os.path.basename(B)+'-'+d for B in sys.argv[1:] for d in('cc','opt')]; shown=collections.Counter()
with ThreadPoolExecutor(4) as ex:
    for k,t,r in ex.map(one,K):
        if r[0][0]!=r[1][0]: n['differ']+=1; continue
        n['valid' if r[0][0] else 'invalid']+=1
        for i,d in enumerate(names):
            if r[i+2][0]!=r[0][0]:
                w=d+(' missed' if r[i+2][0] else ' FALSE'); n[w]+=1; shown[w]+=1
                if shown[w]<=int(os.environ.get('SHOW','3')): print(w,k,r[i+2][1] or r[0][1],'|',t.replace('\n',' '))
print(len(K),dict(n)); subprocess.run(['rm','-rf',W])
