import random,sys,subprocess,os,concurrent.futures as cf
import importlib.util
S='/tmp/claude-0/s/675215106676/scratchpad/'
av=sys.argv; sys.argv=['x']; sp=importlib.util.spec_from_file_location('se',S+'se.py'); se=importlib.util.module_from_spec(sp); sp.loader.exec_module(se)
class G:
    def __init__(s,R): s.R=R; s.n=0; s.I=['i','j']; s.P=['gp0']; s.S=['gs0']
    def scope(s,f):
        a=(s.I[:],s.P[:],s.S[:]); r=f(); s.I,s.P,s.S=a; return r
    def v(s): s.n+=1; return 'v%d'%s.n
    def e(s,d):
        R=s.R; at=[lambda:R.choice(s.I),lambda:str(R.randrange(1,9)),lambda:R.choice(s.P)+R.choice(['.a','.b']),lambda:'(int)%s.d'%R.choice(s.S),lambda:'%s.h[%d]'%(R.choice(s.S),R.randrange(7))]
        if d<=0: return R.choice(at)()
        r=lambda:s.e(d-1)
        return R.choice([at[0],at[1],lambda:'(%s %s %s)'%(r(),R.choice('+-*'),r()),lambda:'(%s %s %s)'%(r(),R.choice('+-*'),r()),lambda:s.b('e',d),lambda:s.b('e',d),lambda:s.p(d-1)+R.choice(['.a','.b']),lambda:'(int)%s.d'%s.s(d-1),lambda:'%s.h[%d]'%(s.s(d-1),R.randrange(7)),lambda:'id(%s)'%r(),lambda:'id2(%s, %s)'%(r(),r()),lambda:'(int)gs(%s)'%s.s(d-1),lambda:'(int)gp(%s, %s)'%(s.p(d-1),r()),lambda:'(int){%s}'%r(),lambda:'(%s ? %s : %s)'%(r(),r(),r()),lambda:'((int[]){%s, %s, %s})[%d]'%(r(),r(),r(),R.randrange(3)),lambda:'(int)(long double){%s}'%r(),lambda:'(%s < %s)'%(r(),r())])()
    def p(s,d):
        R=s.R
        if d<=0: return R.choice(s.P)
        return R.choice([lambda:R.choice(s.P),lambda:'(P){%s, %s}'%(s.e(d-1),s.e(d-1)),lambda:'(P){.b = %s}'%s.e(d-1),lambda:s.b('p',d),lambda:s.b('p',d),lambda:'(%s ? %s : %s)'%(s.e(d-1),s.p(d-1),s.p(d-1))])()
    def s(s,d): return s.st(d)
    def st(s,d):
        R=s.R
        if d<=0: return R.choice(s.S)
        return R.choice([lambda:R.choice(s.S),lambda:'(S){{%s, %s}, %s}'%(s.e(d-1),s.e(d-1),s.e(d-1)),lambda:s.b('s',d),lambda:s.b('s',d),lambda:'fs(%s)'%s.st(d-1),lambda:'(%s ? %s : %s)'%(s.e(d-1),s.st(d-1),s.st(d-1))])()
    def b(s,t,d):
        def f():
            R=s.R; o=[]
            for _ in range(R.randrange(4)):
                k=R.randrange(9)
                if k==0: x=s.e(d-1); v=s.v(); o.append('int %s = %s;'%(v,x)); s.I.append(v)
                elif k==1: x=s.p(d-1); v=s.v(); o.append('P %s = %s;'%(v,x)); s.P.append(v)
                elif k==2: x=s.st(d-1); v=s.v(); o.append('S %s = %s;'%(v,x)); s.S.append(v)
                elif k==3 and any(q[0]=='v' for q in s.I): o.append('%s = %s;'%(R.choice([q for q in s.I if q[0]=='v']),s.e(d-1))) if False else o.append(';')
                elif k==4: v=s.v(); o.append('int %s = 0; if (%s) { %s = %s; } else { %s = 2; }'%(v,s.e(d-1),v,s.e(d-1),v)); s.I.append(v)
                elif k==5: v=s.v(); o.append('int %s = 1; for (int k = 0; k < 2; k++) { %s += %s; }'%(v,v,s.e(d-1))); s.I.append(v)
                elif k==6: v=s.v(); o.append('P %s; %s = (P){%s, 3};'%(v,v,s.e(d-1))); s.P.append(v)
                elif k==7: v=s.v(); o.append('int %s; { %s = (int){%s}; }'%(v,v,s.e(d-1))); s.I.append(v)
                else: v=s.v(); o.append('int %s = 0; switch (%s & 1) { case 0: %s = 4; break; default: %s = 5; }'%(v,s.e(d-1),v,v)); s.I.append(v)
            x={'e':s.e,'p':s.p,'s':s.st}[t](d-1)
            return '({ '+' '.join(o)+' '+R.choice(['','','','__extension__ '])+x+'; })'
        return s.scope(f)
def run(a):
    seed,arms=a; R=random.Random(seed); o=[se.PRE,'P gp0 = {3, 4}; S gs0 = {{1, 2, 3, 4, 5, 6, 7}, 2};']; E=[]
    for k in range(30):
        g=G(R); e=R.choice([g.e,g.e,lambda d:'(int)'+g.st(d)+'.d',lambda d:g.p(d)+'.b'])(R.choice([2,3,3,4])); E.append(e); o.append('__attribute__((noinline)) int f%d(int i, int j) { return %s; }'%(k,e))
    o.append('int main(void) { '+' '.join('printf("%%d\\n", f%d(1, 2)); printf("%%d\\n", f%d(0, 5)); fflush(0);'%(k,k) for k in range(30))+' return 0; }')
    D=S+'sef/'; os.makedirs(D,exist_ok=True); p=D+'z%d'%seed; open(p+'.c','w').write('\n'.join(o))
    def go(cc,o):
        r=subprocess.run(cc+['-std=gnu17','-w','-c',p+'.c','-o',o+'.o'],capture_output=True,text=True)
        if r.returncode: return 'REF '+r.stderr[-200:]
        subprocess.run(['clang','-no-pie',o+'.o','-o',o]); 
        try: return subprocess.run([o],capture_output=True,text=True,timeout=10).stdout.split()
        except subprocess.TimeoutExpired: return []
    rr=subprocess.run(['clang','-std=gnu17','-w','-O0','-fwrapv',p+'.c','-o',p+'r'],capture_output=True,text=True)
    if rr.returncode: return seed,'CLANG '+rr.stderr[:300],None,E
    ref=subprocess.run([p+'r'],capture_output=True,text=True).stdout.split()
    return seed,ref,[(n,go(cc,p+n)) for n,cc in arms],E
if __name__=='__main__':
    A={'main':['main'],'h4':['h4'],'opt':['buster-wf-opt','-O2']}; arms=[(n,[S+'bin/'+A[n][0]]+A[n][1:]) for n in av[3].split(',')]; bad={n:0 for n,_ in arms}; tot=0; show=int(av[4]); cb=0
    with cf.ThreadPoolExecutor(4) as x:
        for seed,ref,res,E in x.map(run,[(k,arms) for k in range(int(av[1]),int(av[2]))]):
            if isinstance(ref,str): cb+=1; print(ref[:300]) if cb<2 else 0; continue
            tot+=30
            for n,r in res:
                if isinstance(r,str): bad[n]+=30; print(seed,n,r[-160:]); continue
                for k in range(30):
                    a=ref[2*k:2*k+2]; b=r[2*k:2*k+2]
                    if a!=b:
                        bad[n]+=1
                        if show>0: show-=1; print(seed,k,n,a,b or 'CRASH',E[k][:400])
                        if len(b)<2: break
    print('functions',tot,'clang refused',cb,'wrong',bad)
