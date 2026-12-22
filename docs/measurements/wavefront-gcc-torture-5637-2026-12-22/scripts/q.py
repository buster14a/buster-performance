import sys,os,re,json,time,collections,shutil
sys.path.insert(0,'/tmp/claude-0/s/250668133554/scratchpad/gt/h');import t as B
from concurrent.futures import ThreadPoolExecutor as T
G=B.G;E=B.E;W=G+'/runq'
P={}
for l in '''void abort(void)|void exit(int)|void *memset(void*,int,unsigned long)|void *memcpy(void*,const void*,unsigned long)|void *memmove(void*,const void*,unsigned long)|void *mempcpy(void*,const void*,unsigned long)|int memcmp(const void*,const void*,unsigned long)|void *memchr(const void*,int,unsigned long)|int printf(const char*,...)|int sprintf(char*,const char*,...)|int snprintf(char*,unsigned long,const char*,...)|int puts(const char*)|int putchar(int)|unsigned long strlen(const char*)|int strcmp(const char*,const char*)|int strncmp(const char*,const char*,unsigned long)|char *strcpy(char*,const char*)|char *strncpy(char*,const char*,unsigned long)|char *strcat(char*,const char*)|char *stpcpy(char*,const char*)|char *strchr(const char*,int)|char *strrchr(const char*,int)|char *strstr(const char*,const char*)|void *malloc(unsigned long)|void *calloc(unsigned long,unsigned long)|void *realloc(void*,unsigned long)|void free(void*)|int abs(int)|long labs(long)|long long llabs(long long)|int ffs(int)|int ffsl(long)|int ffsll(long long)|int isprint(int)|int atoi(const char*)|double fabs(double)|float fabsf(float)|long double fabsl(long double)|double copysign(double,double)|float copysignf(float,float)|long double copysignl(long double,long double)|double sqrt(double)|double floor(double)|float floorf(float)|double ceil(double)|double pow(double,double)|double nan(const char*)|float nanf(const char*)|long double nanl(const char*)|double fmin(double,double)|double fmax(double,double)|long lrint(double)|int rand(void)|void srand(unsigned)|int isinff(float)|double sin(double)|double log(double)|double exp(double)|float sqrtf(float)|double round(double)|double trunc(double)|double rint(double)|int strncasecmp(const char*,const char*,unsigned long)|unsigned long strnlen(const char*,unsigned long)|char *index(const char*,int)|int sigaction(int,const void*,void*)'''.split('|'):
    P[re.search(r'(\w+)\(',l).group(1)]=l+';'
SKIP={'-fno-trapping-math','-fmodulo-sched','-mno-mmx','-fnon-call-exceptions','-fno-early-inlining','-fno-ira-share-spill-slots','-ftree-loop-distribution','-fexpensive-optimizations','-fno-vect-cost-model','-fno-tree-coalesce-vars','-foptimize-strlen','-mpc64','-std=gnu89','-std=c89','-fpic'}
for l in 'float fmaxf(float,float)|long double fmaxl(long double,long double)|float fminf(float,float)|long double fminl(long double,long double)|int clrsb(int)'.split('|')[:-1]: P[re.search(r'(\w+)\(',l).group(1)]=l+';'
MA={'isunordered':'(a,b) ((a)!=(a)||(b)!=(b))','isless':'(a,b) ((a)<(b))','isgreater':'(a,b) ((a)>(b))','islessequal':'(a,b) ((a)<=(b))','isgreaterequal':'(a,b) ((a)>=(b))','islessgreater':'(a,b) ((a)<(b)||(a)>(b))','isinf':'(x) ((x)==(x)&&((x)-(x))!=((x)-(x)))','isinff':'(x) ((x)==(x)&&((x)-(x))!=((x)-(x)))','isfinite':'(x) (((x)-(x))==((x)-(x)))','infl':'() ((long double)__builtin_inf())','huge_valf':'() __builtin_inff()','huge_vall':'() ((long double)__builtin_inf())','constant_p':'(x) 0','alloca':'(n) malloc(n)'}
def one(p):
    n=os.path.relpath(p,E)[:-2];d=f'{W}/{n.replace("/","_")}';os.makedirs(d,exist_ok=True)
    s=open(p,errors='surrogateescape').read();o=B.opts(s,p);pro=[];fix=[]
    rc,e,_=B.r(['clang','-std=gnu17','-fsyntax-only','-Wno-everything','-Wimplicit-int','-Wno-error=implicit-int','-fno-caret-diagnostics',p,'-I'+os.path.dirname(p)],d,20)
    ls=s.split('\n');hits=set()
    for m in re.finditer(r'^[^\n]*?:(\d+):(\d+): (?:warning|error): type specifier missing',e,re.M): hits.add((int(m[1]),int(m[2])))
    for a,b in sorted(hits,reverse=True): ls[a-1]=ls[a-1][:b-1]+'int '+ls[a-1][b-1:]
    if hits: fix.append('implicit-int')
    body='\n'.join(ls);c=f'{d}/t.c';drop=[];last=None
    for _ in range(40):
        open(c,'w',errors='surrogateescape').write('\n'.join(pro)+f'\n#line 1 "{n}.c"\n'+body)
        oo=[x for x in o if x not in drop];rc,e,_x=B.r([B.CC['wf'][0],'-w',*oo,'-I'+os.path.dirname(p),'-c',c,'-o',d+'/wf.o'],d,20)
        if rc==0: break
        m=re.search(r"unsupported option '([^']*)'",e)
        if m: drop.append(m[1]);fix.append('opt '+m[1]);continue
        m=re.search(r"unknown builtin '__builtin_(\w+)'",e)
        if m and m[1] in P and f'#define __builtin_{m[1]} {m[1]}' not in pro: pro+=[P[m[1]],f'#define __builtin_{m[1]} {m[1]}'];fix.append('map '+m[1]);continue
        if m and m[1] in MA and not any(('__builtin_'+m[1]+'(') in z for z in pro): pro+=['void *malloc(unsigned long);',f'#define __builtin_{m[1]}{MA[m[1]]}'];fix.append('macro '+m[1]);continue
        if "undeclared function 'alloca'" in e and 'macro alloca2' not in fix: pro+=['void *malloc(unsigned long);','#define alloca(n) malloc(n)'];fix.append('macro alloca2');continue
        m=re.search(r"call of undeclared function '(\w+)'",e)
        if m and m[1] in P and P[m[1]] not in pro: pro.append(P[m[1]]);fix.append('decl '+m[1]);continue
        break
    res={}
    for w in ('gcc','clang','wf'):
        oo=[x for x in o if x not in drop] if w=='wf' else o
        rc,e,_=B.r([*B.CC[w],'-w',*oo,'-I'+os.path.dirname(p),'-c',c,'-o',f'{d}/{w}.o'],d,20)
        if rc!=0: res[w]=['compile',rc,next((l for l in e.splitlines() if 'error' in l),e[:300])[-300:]];continue
        rc,e,_=B.r(['clang','-no-pie',f'{d}/{w}.o','-lm','-o',f'{d}/{w}'],d,20)
        if rc!=0: res[w]=['link',rc,' ; '.join(sorted(set(re.findall(r"undefined reference to `[^']*'|multiple definition of `[^']*'",e))) or [e[-200:]])];continue
        rc,e,out=B.r(['unshare','-n',f'{d}/{w}'],d,8,B.lim);res[w]=['run',rc,e[-150:]];os.unlink(f'{d}/{w}')
    return n,o,res,fix
if __name__=='__main__':
    A=json.load(open(G+'/all.json'));F=[f'{E}/{n}.c' for n,x in A.items() if x[2]['wf'][0]=='compile'];k=int(sys.argv[1]);F=F[k::int(sys.argv[2])]
    t0=time.time()
    with T(4) as q: R=list(q.map(one,F))
    json.dump(R,open(f'{G}/q{k}.json','w'));print(len(R),round(time.time()-t0),'s')
    for c in('gcc','clang','wf'): print(c,collections.Counter((x[2][c][0],'ok' if x[2][c][1]==0 else x[2][c][1]) for x in R).most_common())
