# A function with `()` in a definition, prototypes and `int x();` in blocks and at file scope, in every order: against clang and gcc.
import itertools,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
D=sys.argv[1:]; W='/tmp/el/'; subprocess.run(['mkdir','-p',W])
P=['int x() { return 1; }','int a%d(void) { int x(int); return 0; }','int b%d(void) { int x(); return 0; }','int x(int);','int x();','int c%d(void) { int x(int a, int b); return 0; }','int d%d(void) { int x(void); return 0; }','static inline int e%d(void) { int x(int); return 0; }','static inline int h%d(void) { int x(); return 0; }','int k%d(void) { int x(int a, ...); return 0; }','int l%d(void) { return x(); }','int x(void);']
U=[]
for r in (2,3,4):
    for c in itertools.permutations(range(len(P)),r):
        if 0 in c and (r<4 or (c[0]+c[1]*3+c[2]*7+c[3]*11)%4==0): U.append(c)
def rc(c,f): return subprocess.run(c+['-w','-std=gnu17','-c',f+'.c','-o',f+'.'+c[0].split('/')[-1]+'.o'],capture_output=True).returncode==0
def one(c):
    f=W+'_'.join(map(str,c)); t='\n'.join(P[i]%n if '%d' in P[i] else P[i] for n,i in enumerate(c))+'\n'; open(f+'.c','w').write(t)
    a=rc(['clang'],f); g=rc(['gcc'],f)
    return c,t,a,g,[rc([d+'/buster-cc'],f) for d in D]+[rc([d+'/buster-opt','--wf-opt','-O2'],f) for d in D]
with ThreadPoolExecutor(4) as ex: R=list(ex.map(one,U))
print(len(R),'units; clang and gcc accept',sum(a and g for _,_,a,g,_ in R),'both refuse',sum(not a and not g for _,_,a,g,_ in R))
for i,n in enumerate([d+' cc' for d in D]+[d+' opt' for d in D]):
    fr=[r for r in R if r[2] and r[3] and not r[4][i]]; miss=[r for r in R if not r[2] and not r[3] and r[4][i]]; one_=[r for r in R if (r[2] or r[3]) and not r[4][i]]
    print(n,'false refusals (both take it)',len(fr),'one takes it, refused',len(one_),'missing',len(miss))
    for r in fr[:2]+miss[:3]: print('   ',r[0],r[1].replace('\n',' '))
if len(D)==2:
    for k,n in ((1,"cc"),(3,"opt")):
        for r in [r for r in R if (r[2] or r[3]) and r[4][k-1] and not r[4][k]]: print("new refusal",n,"clang" if r[2] else "gcc","takes",r[1].replace("\n"," "))
