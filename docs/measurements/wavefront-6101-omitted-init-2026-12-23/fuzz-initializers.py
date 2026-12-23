# Random static initializers with `?:` and `c ?: b`: 40 objects a seed, each compiler's values against clang's.
import random,subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
S='/tmp/claude-0/s/675215106676/scratchpad/'; ARMS={'main':[S+'bin/main'],'h4':[S+'bin/h4'],'opt':[S+'bin/buster-wf-opt','-O2'],'gcc':['gcc']}
lo,hi,arms,show=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3].split(','),int(sys.argv[4]); D=S+'ig/'; os.makedirs(D,exist_ok=True)
def num(R,d):
    m=R.randrange(9) if d else 0
    if m<2: return R.choice(['0','1','3','7u','0.0','1.5','0.25f','2.5L','-1','40L','0x1p-3','100000'])
    if m<5: return '(%s) ?: %s'%(num(R,d-1),num(R,d-1)) if R.random()<.8 else '%s ?: %s'%(R.choice(['0','0.0','2','1.5']),num(R,d-1))
    if m==5: return '(%s) ? %s : %s'%(num(R,d-1),num(R,d-1),num(R,d-1))
    if m==6: return '(%s) %s (%s)'%(num(R,d-1),R.choice('+-*'),num(R,d-1))
    if m==7: return '(%s)(%s)'%(R.choice(['int','double','float','long']),num(R,d-1))
    return '%s(%s)'%(R.choice('-!'),num(R,d-1))
def ptr(R,d):
    m=R.randrange(8) if d else 0
    if m<2: return R.choice(['(int*)0','&k','arr','arr + 2','&arr[3]','&st.b','&st.a'])
    if m<5: return '(%s) ?: %s'%(ptr(R,d-1),ptr(R,d-1)) if R.random()<.8 else '0 ?: %s'%ptr(R,d-1)
    if m==5: return '(%s) ? %s : %s'%(ptr(R,d-1),ptr(R,d-1),ptr(R,d-1))
    if m==6: return '&arr[%s]'%R.choice(['0 ?: 2','(1 ?: 3) + 1','3 - 3 ?: 1'])
    return '(int*)(%s)'%ptr(R,d-1)
TY={'double':'%a','float':'%a','long double':'%La','int*':None}
def one(seed):
    R=random.Random(seed); p=D+'i%d'%seed; o=['int k = 7, arr[8] = {1, 2, 3, 4, 5, 6, 8, 9}; struct { int a, b; } st = {10, 11};']; m=['#include <stdio.h>\nint main(void) {']; ini=[]
    for v in range(40):
        t=R.choice(['double','double','float','long double','int*','int*']); e=ptr(R,3) if t=='int*' else num(R,3); ini.append((t,e))
        o.append(R.choice(['%s v%d = %s;'%(t,v,e),'%s v%d = {%s};'%(t,v,e)])); f=TY[t]
        m.append('{ extern %s v%d; %s }'%(t,v,'printf("%s\\n", v%d);'%(f,v) if f else 'printf("%%d\\n", v%d ? *v%d : -9);'%(v,v)))
    open(p+'.c','w').write('\n'.join(o)+'\n'); open(p+'m.c','w').write('\n'.join(m)+'}\n')
    def run(n,cc):
        q=p+n; r=subprocess.run(cc+['-w','-c',p+'.c','-o',q+'.o'],capture_output=True,text=True)
        if r.returncode: return 'REFUSED '+r.stderr[-150:]
        subprocess.run(['clang','-w','-no-pie',p+'m.c',q+'.o','-o',q],check=True); return subprocess.run([q],capture_output=True,text=True).stdout.split('\n')[:40]
    c=run('clang',['clang'])
    if isinstance(c,str): return seed,c,{}
    return seed,None,{a:(lambda g:[(-1,g,'','')] if isinstance(g,str) else [(i,ini[i],g[i],c[i]) for i in range(40) if len(g)<40 or g[i]!=c[i]])(run(a,ARMS[a])) for a in arms}
bad={a:0 for a in arms}; ref=n=sh=0
with ThreadPoolExecutor(4) as X:
    for seed,e,r in X.map(one,range(lo,hi)):
        if e:
            ref+=1
            if ref<3: print('CLANG',e)
            continue
        n+=40
        for a in r:
            bad[a]+=len(r[a])
            for x in r[a][:1]:
                if sh<show: sh+=1; print(seed,a,x)
print('objects',n,'clang refused units',ref,'wrong (or refused units)',bad)
