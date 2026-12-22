# Random case labels: 30 functions a seed, each called with -9..20; clang's values against each compiler's.
import random,subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
S='/tmp/claude-0/s/675215106676/scratchpad/'; ARMS={'main':[S+'bin/main'],'h4':[S+'bin/h4'],'opt':[S+'bin/buster-wf-opt','-O2','--opt-verify'],'optmain':[S+'bin/opt-main','-O2','--opt-verify'],'gcc':['gcc','-O1']}
lo,hi,arms,show=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3].split(','),int(sys.argv[4]); D=S+'cg/'; os.makedirs(D,exist_ok=True)
N={'A':1,'B':2,'C':3,'Z':0,'M':-4,'W':7}
def ex(R,d):
    m=R.randrange(12) if d else R.randrange(3)
    if m<2: k=R.choice(list(N)); return k,N[k]
    if m==2: v=R.randrange(9); return str(v),v
    if m<7:
        c,cv=ex(R,d-1); a,av=ex(R,d-1); b,bv=ex(R,d-1)
        # the condition binds tighter: no bare ?: in it
        if '?' in c: c='(%s)'%c
        return '%s ? %s : %s'%(c,a,b),(av if cv else bv)
    if m==7:
        c,cv=ex(R,d-1); b,bv=ex(R,d-1); c='(%s)'%c
        return '%s ?: %s'%(c,b),(cv if cv else bv)
    a,av=ex(R,d-1)
    if m==8: return '(%s)'%a,av
    if m==9: return '(int)(%s)'%a,av
    if m==10: return '-(%s)'%a,-av
    b,bv=ex(R,d-1); return '(%s) + (%s)'%(a,b),av+bv
def fn(R,k):
    used=set(); body=[]; labs=[n for n in N if R.random()<.4]
    for j in range(R.randrange(1,6)):
        e,v=ex(R,3)
        if R.random()<.25:
            w=v+R.randrange(4)
            if any(x in used for x in range(v,w+1)): continue
            used|=set(range(v,w+1)); e='%s ... %s ? %d : %s'%(e,R.choice(['1','A','(Z + 1)']),w,R.choice(list(N)))
        elif v in used: continue
        else: used.add(v)
        t=R.choice(['r += %d; break;'%(10*j+10),'r = r * 3 + %d;'%(j+1),'return r + %d;'%(100+j),('goto %s;'%R.choice(labs)) if labs else 'break;','{ switch (i & 3) { case %s: r += 5; } } break;'%ex(R,2)[0]])
        body.append('case %s: %s'%(e,t))
    if R.random()<.5: body.insert(R.randrange(len(body)+1),'default: r ^= 6;')
    use=''.join('%s: r += %d; '%(l,q+1) for q,l in enumerate(labs))
    return '__attribute__((noinline)) int f%d(int i) { int r = i; switch (i) { %s } r += 1000; %sreturn r; }'%(k,' '.join(body),use)
def one(seed):
    R=random.Random(seed); p=D+'c%d'%seed; fs=[fn(R,k) for k in range(30)]
    open(p+'.c','w').write('enum { A = 1, B, C, Z = 0, M = -4, W = 7 };\n'+'\n'.join(fs)+'\n')
    open(p+'m.c','w').write('#include <stdio.h>\n'+''.join('int f%d(int);\n'%k for k in range(30))+'int main(void) { int (*t[])(int) = {%s}; for (int k = 0; k < 30; k++) { for (int i = -9; i <= 20; i++) printf("%%d ", t[k](i)); puts(""); } }\n'%', '.join('f%d'%k for k in range(30)))
    def run(n,cc):
        o=p+n; r=subprocess.run(cc+['-w','-c',p+'.c','-o',o+'.o'],capture_output=True,text=True)
        if r.returncode: return 'REFUSED '+r.stderr[-160:]
        subprocess.run(['clang','-w','-no-pie',p+'m.c',o+'.o','-o',o],check=True); return subprocess.run([o],capture_output=True,text=True,timeout=10).stdout.split('\n')[:30]
    ref=run('clang',['clang','-O1'])
    if isinstance(ref,str): return seed,ref,{}
    return seed,None,{a:(lambda g:[(-1,g)] if isinstance(g,str) else [(k,fs[k]) for k in range(30) if g[k]!=ref[k]])(run(a,ARMS[a])) for a in arms}
bad={a:0 for a in arms}; ref=0; n=0; shown=0
with ThreadPoolExecutor(4) as X:
    for seed,e,r in X.map(one,range(lo,hi)):
        if e: ref+=1; print('CLANG',seed,e) if ref<3 else 0; continue
        n+=30
        for a in r:
            bad[a]+=len(r[a])
            for k,t in r[a][:1]:
                if shown<show: shown+=1; print(seed,a,k,t[:600])
print('functions',n,'clang refused units',ref,'wrong (or refused units)',bad)
