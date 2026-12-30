# open_array.py BINDIR...: `int x[] = { 1, 2, 3 };`, other declarations of x in blocks and at file scope, in every order: against clang and gcc.
import itertools,subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
D=sys.argv[1:]; W='/tmp/oa/'; subprocess.run(['mkdir','-p',W]); K=os.environ.get('KIND','static inline')
P=['int x[] = { 1, 2, 3 };','int a%d(void) { extern int x[4]; return x[0]; }','int b%d(void) { extern int x[3]; return x[0]; }','int c%d(void) { extern int x[]; return x[0]; }',K+' int d%d(void) { extern int x[4]; return x[0]; }',K+' int e%d(void) { extern int x[]; return x[0]; }',K+' int g%d(void) { extern int x[3]; return x[0]; }','extern int x[];','extern int x[3];','int h%d(void) { int x = 1; { extern int x[4]; x[0] = 1; } return x; }','int i%d(void) { return sizeof(x) == 12; }']
N=['D','B4','B3','B[]','iB4','iB[]','iB3','P[]','P3','hB4','use']
F=os.environ.get('FORM','')
if F=='str': P=[p.replace('int x[] = { 1, 2, 3 }','char x[] = "ab"').replace('extern int x','extern char x').replace('== 12','== 3') for p in P]
if F=='struct': P=[('struct S { int a, b; };\n' if i==0 else '')+p for i,p in enumerate(P)]
if F=='zero': P=[p.replace('{ 1, 2, 3 }','{ 0, 0, 0 }') for p in P]
if F=='des': P=[p.replace('{ 1, 2, 3 }','{ [2] = 1 }') for p in P]
if F=='two': P=[p.replace('int x[] = { 1, 2, 3 }','int x[][2] = { 1, 2, 3, 4, 5 }').replace('x[4]','x[4][2]').replace('x[3]','x[3][2]').replace('int x[];','int x[][2];').replace('return x[0]','return x[0][0]').replace('x[0] = 1','x[0][0] = 1').replace('== 12','== 24') for p in P]
U=[c for r in (2,3,4) for c in itertools.permutations(range(len(P)),r) if 0 in c and (r<4 or (c[0]+c[1]*3+c[2]*7+c[3]*11)%int(os.environ.get("MOD","5"))==0)]
def rc(c,f): return subprocess.run(c+['-w','-std=gnu17','-c',f+'.c','-o',f+'.'+c[0].split('/')[-1]+'.o'],capture_output=True).returncode==0
def one(c):
    f=W+K[7:9]+'_'.join(map(str,c)); t='\n'.join(P[i]%n if '%d' in P[i] else P[i] for n,i in enumerate(c))+'\n'
    t+=''.join('int u%d(void) { return %s%d(); }\n'%(n,'deg'[i-4],n) for n,i in enumerate(c) if i in(4,5,6)); open(f+'.c','w').write(t)
    return c,t,rc(['clang'],f),rc(['gcc'],f),[rc([d+'/buster-cc'],f) for d in D]+[rc([d+'/buster-opt','--wf-opt','-O2'],f) for d in D]
with ThreadPoolExecutor(4) as ex: R=list(ex.map(one,U))
print(len(R),'units; clang and gcc accept',sum(a and g for _,_,a,g,_ in R),'both refuse',sum(not a and not g for _,_,a,g,_ in R),'differ',sum(a!=g for _,_,a,g,_ in R))
for i,n in enumerate([d+' cc' for d in D]+[d+' opt' for d in D]):
    fr=[r for r in R if r[2] and r[3] and not r[4][i]]; miss=[r for r in R if not r[2] and not r[3] and r[4][i]]; one_=[r for r in R if r[2]!=r[3] and not r[4][i]]
    print(n,'false refusals',len(fr),'one takes it, refused',len(one_),'missing',len(miss))
    print('  false:',' | '.join(' '.join(N[j] for j in r[0]) for r in fr[:14])); print('  missing:',' | '.join(' '.join(N[j] for j in r[0]) for r in miss if len(r[0])<9)[:1500])
    print('  differ:',' | '.join(' '.join(N[j] for j in r[0])+(' (clang)' if r[2] else ' (gcc)')+(' we take' if r[4][i] else '') for r in R if r[2]!=r[3] and len(r[0])<4)[:900])
