# One initializer a row, in each of several places; each compiler's bytes against clang's (read by a printing main).
import subprocess,sys,itertools
S='/tmp/claude-0/s/675215106676/scratchpad/'; A={'main':['bin/main'],'h4':['bin/h4'],'opt':['bin/buster-wf-opt','-O2'],'gcc':['gcc']}
PRE='typedef struct { int a, b; } P; int k = 7, arr[4] = {1, 2, 3, 4}; P st = {5, 6}; int fn(int x) { return x + 1; }\n'
E={'double':['0 ?: 2.5','1.5 ?: 2','0.0 ?: 7','-0.0 ?: 3.5','2 ?: 1.5','0.0 ?: 0 ?: 4.25','1 + 1 ?: 2.5','1.0 - 1.0 ?: 2.5 * 2','(0 ?: 2.5) * 3','1 ? 0 ?: 2.5 : 9.0','0 ? 1.0 : 0.0 ?: 6.5','(0.5 ?: 1) + (0 ?: 1.25)','0.5f ?: 1.0','1.0L ?: 2.0f','(float)0.1 ?: 1','!1.5 ?: 0.75','1 < 2.0 ?: 9.5','-(0 ?: 2.5)','3 ?: 0.0 ?: 2.5','(int)0.5 ?: 1.5','0u ?: -1','1u ?: -1','0 ?: -1 ?: 1u'],
'float':['0 ?: 2.5f','0.1 ?: 1','0.1f ?: 1.0','16777217 ?: 1.0f','16777217 ?: 1.0'],'long double':['0 ?: 2.5L','0.1L ?: 1','0.1 ?: 1.0L','1 ?: 2.0L'],
'int':['0.0 ?: 7','2.75 ?: 1','0 ?: 2.75','(int)(2.5 ?: 1)','0.5 ?: 3','(int)0.5 ?: 3','0 ?: 3.9f','0.0 ?: 0.0 ?: 4','(3 ?: 1.5) / 2 * 2','&arr[3] - &arr[1] ?: 9','&arr[1] - &arr[1] ?: 9','sizeof(char) ?: 2.5'],
'long':['0 ?: 5000000000','1.5 ?: 5000000000','&arr[3] - &arr[0] ?: 1.5'],'_Bool':['0.0 ?: 0.25','0 ?: 0.0','0.1 ?: 0'],'unsigned char':['0.0 ?: 200.5'],
'char*':['0 ?: "abc"','"def" ?: "abc"','(char*)0 ?: "abc"','0 ?: 0 ?: "xyz" + 1','("def" ?: "abc") + 1','(0 ?: "abc") + 1','1 ? 0 ?: "abc" : "no"','0 ? "no" : 0 ?: "abc"','0 ?: (char*)0 ?: "q"','&"hello"[1] ?: 0'],
'int*':['0 ?: &k','&k ?: 0','&k ?: arr','arr ?: &k','(int*)0 ?: arr + 2','0 ?: &arr[3]','0 ?: &st.b','&st.b ?: 0','(0 ?: arr) + 1','0 ?: (0 ?: &arr[1])','&arr[0 ?: 2]','arr + (0 ?: 3)','&arr[1] ?: &arr[2] ?: &arr[3]','&arr[(0 ?: 1) + 1]'],
'F*':['0 ?: fn','fn ?: 0','&fn ?: fn','0 ?: &fn'],'unsigned long':['0 ?: 0x1p40','(unsigned long)0 ?: 77'],
'_Complex double':['0 ?: 2.5','1.5 ?: 2.0i','0 ?: 2.0i','0.0i ?: 1.0','2.0i ?: 1.0','(0 ?: 2.0i) + 1']}
SHOW={'double':'%a','float':'%a','long double':'%La','int':'%d','long':'%ld','_Bool':'%d','unsigned char':'%d','char*':'%s','unsigned long':'%lu'}
arms=sys.argv[1:]; bad={a:0 for a in arms}; ref={a:0 for a in arms}; n=0
W={'file':'%(T)s v = %(E)s; %(T)s* get(void) { return &v; }','static':'%(T)s* get(void) { static %(T)s v = %(E)s; return &v; }','auto':'static %(T)s g; %(T)s* get(void) { %(T)s v = %(E)s; g = v; return &g; }','array':'%(T)s w[3] = {0, %(E)s}; %(T)s* get(void) { return &w[1]; }','member':'struct { char c; %(T)s m; } w = {1, .m = %(E)s}; %(T)s* get(void) { return &w.m; }','brace':'%(T)s v = {%(E)s}; %(T)s* get(void) { return &v; }','thread':'_Thread_local %(T)s v = %(E)s; %(T)s* get(void) { return &v; }','literal':'%(T)s* q = (%(T)s[]){%(E)s}; %(T)s* get(void) { return q; }'}
T2={'F*':'FP'}
from concurrent.futures import ThreadPoolExecutor
def cell(a):
    i,(t,e,w)=a; p=S+'elv/%d'%i; T=T2.get(t,t); open(p+'.c','w').write('typedef int (*FP)(int);\n'+PRE+W[w]%{'T':T,'E':e}+'\n')
    if t in SHOW: pr='printf("%s\\n", *get());'%SHOW[t]
    elif t=='int*': pr='printf("%d\\n", *get() ? **get() : -99);'
    elif t=='F*': pr='printf("%d\\n", *get() ? (*get())(4) : -99);'
    else: pr='printf("%a %a\\n", __real__ *get(), __imag__ *get());'
    open(p+'m.c','w').write('#include <stdio.h>\ntypedef int (*FP)(int); extern %s* get(void); int main(void) { %s }\n'%(T,pr))
    def run(n,cc):
        r=subprocess.run(cc+['-w','-c',p+'.c','-o',p+n+'.o'],capture_output=True,text=True)
        if r.returncode: return 'REF '+r.stderr.strip().split('): ')[-1][:90]
        r=subprocess.run(['clang','-w','-no-pie',p+'m.c',p+n+'.o','-lm','-o',p+n],capture_output=True,text=True)
        return subprocess.run([p+n],capture_output=True,text=True).stdout if r.returncode==0 else 'LINK '+r.stderr[-90:]
    return a,run('clang',['clang']),{x:run(x,[S+A[x][0] if '/' in A[x][0] else A[x][0]]+A[x][1:]) for x in arms}
import os; os.makedirs(S+'elv',exist_ok=True)
cells=list(enumerate((t,e,w) for t in E for e in E[t] for w in W)); skip=0; shown={}
with ThreadPoolExecutor(4) as X:
    for a,c,r in X.map(cell,cells):
        if c.startswith(('REF','LINK')): skip+=1; continue
        n+=1
        for x in arms:
            if r[x].startswith('REF'): ref[x]+=1
            elif r[x]!=c: bad[x]+=1
            if r[x]!=c and x!='main':
                shown[x]=shown.get(x,0)+1
                if shown[x]<=14: print(x,a[1],'got',r[x].strip(),'| clang',c.strip())
print('cells',n,'clang refused',skip,'wrong',bad,'refused',ref)
