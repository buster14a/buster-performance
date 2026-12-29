# castmat.py DIR : each operand cast to each type in each place, against clang and gcc
import sys,subprocess,os,glob,itertools,collections,concurrent.futures as F
S=os.environ['S']; D=sys.argv[1]; show=int(sys.argv[2]) if len(sys.argv)>2 else 25; CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]; W=S+'/castm'; os.makedirs(W,exist_ok=True)
H='typedef int V __attribute__((vector_size(16))); typedef float VF __attribute__((vector_size(16))); struct S { int a; }; union U { int a; }; enum E { E0 }; typedef int Fn(int); typedef int A3[3]; typedef struct S St; extern int i; extern char c; extern _Bool b; extern long l; extern __int128 q; extern float f; extern double d; extern long double ld; extern _Complex double z; extern _Complex float zf; extern int* p; extern void* vp; extern int a[3]; int fn(int); extern Fn* fp; extern struct S s; extern union U u; extern V v; extern enum E e; extern struct { int bf : 3; } w; extern int aa[2][3]; extern const int* cp; void vf(void);'
T=['int','char','_Bool','long','__int128','float','double','long double','_Complex double','_Complex float','int *','void *','int (*)[3]','Fn *','St','union U','V','enum E','void','A3','Fn']
O=['i','c','b','l','q','f','d','ld','z','zf','p','vp','a','fn','fp','s','u','v','e','w.bf','aa','cp','vf()','0','1.5','"x"','&i','(void*)0','L"w"','fn(1)']
P=['(void)({0})','return sizeof({0})','{{ __typeof__({0}) *t; (void)t; }}','return _Generic(({0}), default: 1)','return 0 && ({0}, 1)','(void)(0 ? ({0}, 1) : 2)','return ({0}, 1)']
def one(x):
    n,o,t,pl=x; e=f'({t}){o}' if not o[0].isdigit() else f'({t})({o})'; body=pl.format(e); u=f'{W}/m{n}'; open(u+'.c','w').write(f'{H}\nunsigned long g(void) {{ {body}; return 0; }}\n'); r=[]
    for c in ([CL,'-std=gnu17','-w','-fsyntax-only'],['gcc','-std=gnu17','-w','-fsyntax-only'],[D+'/buster-cc','-w','-o',u+'.o','-c'],[D+'/buster-opt','-O2','-w','-o',u+'.o','-c']):
        r.append(subprocess.run(c+[u+'.c'],capture_output=True,text=True))
    os.remove(u+'.c'); os.path.exists(u+'.o') and os.remove(u+'.o')
    return e,body,[1 if y.returncode else 0 for y in r],r[2].stderr.split('error: ')[-1][:80].strip()
J=[(n,o,t,pl) for n,(o,t,pl) in enumerate(itertools.product(O,T,P))]
cnt=collections.Counter(); bad=collections.defaultdict(list)
with F.ThreadPoolExecutor(4) as X:
    for e,b,r,m in X.map(one,J,chunksize=16):
        cnt[tuple(r)]+=1
        if r[0]==r[1] and (r[2]!=r[0] or r[3]!=r[0]): bad[(e,tuple(r))].append((b,m))
        elif r[0]!=r[1] and r[2]!=r[3]: bad[(e+' DRIVERS',tuple(r))].append((b,m))
print(len(J),'units; clang gcc cc opt:',{''.join(map(str,k)):n for k,n in cnt.most_common()})
print(len(bad),'casts wrong');
for (e,r),l in list(bad.items())[:show]: print(''.join(map(str,r)),e,len(l),'places e.g.',l[0][0],'|',l[0][1])
