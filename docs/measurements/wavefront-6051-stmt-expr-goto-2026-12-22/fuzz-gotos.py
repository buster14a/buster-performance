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
                k=R.randrange(13)
                if k==0: x=s.e(d-1); v=s.v(); o.append('int %s = %s;'%(v,x)); s.I.append(v)
                elif k==1: x=s.p(d-1); v=s.v(); o.append('P %s = %s;'%(v,x)); s.P.append(v)
                elif k==2: x=s.st(d-1); v=s.v(); o.append('S %s = %s;'%(v,x)); s.S.append(v)
                elif k==3 and any(q[0]=='v' for q in s.I): o.append('%s = %s;'%(R.choice([q for q in s.I if q[0]=='v']),s.e(d-1))) if False else o.append(';')
                elif k==4: v=s.v(); o.append('int %s = 0; if (%s) { %s = %s; } else { %s = 2; }'%(v,s.e(d-1),v,s.e(d-1),v)); s.I.append(v)
                elif k==5: v=s.v(); o.append('int %s = 1; for (int k = 0; k < 2; k++) { %s += %s; }'%(v,v,s.e(d-1))); s.I.append(v)
                elif k==6: v=s.v(); o.append('P %s; %s = (P){%s, 3};'%(v,v,s.e(d-1))); s.P.append(v)
                elif k==7: v=s.v(); o.append('int %s; { %s = (int){%s}; }'%(v,v,s.e(d-1))); s.I.append(v)
                elif k>=9: o.append(s.ret(d))
                else: v=s.v(); o.append('int %s = 0; switch (%s & 1) { case 0: %s = 4; break; default: %s = 5; }'%(v,s.e(d-1),v,v)); s.I.append(v)
            x={'e':s.e,'p':s.p,'s':s.st}[t](d-1)
            if R.random()<.35: o.append(s.ret(d))
            return '({ '+' '.join(o)+' '+R.choice(['','','','__extension__ '])+x+'; })'
        return s.scope(f)
def ret(g,d):
    R=g.R; T=g.T; v='' if T=='v' else ' '+{'i':g.e,'d':lambda k:'(%s) * 0.5'%g.e(k),'p':g.p,'s':g.st,'l':lambda k:'(%s) * 100000000000L'%g.e(k),'c':g.e,'D':lambda k:'(%s) * 0.25L'%g.e(k)}[T](max(d-2,0)); c='(%s) %% 3 == %d'%(g.e(max(d-2,0)),R.randrange(3))
    pre='tr = %d; '%R.randrange(100) if T=='v' else ''
    q='return%s;'%v
    if pre: q='{ '+pre+q+' }' if R.random()<.5 else q
    if g.go and R.random()<.7:
        g.lab=getattr(g,'lab',0)+1
        m=R.randrange(5)
        if g.comp: q='goto *(%s ? &&L1 : &&L2);'%g.e(max(d-2,0)) if R.random()<.7 else 'goto L%d;'%R.choice([1,2])
        elif m==0: return 'if (%s) goto N%d; tr = %d; N%d: ;'%(c,g.lab,R.randrange(9),g.lab)
        elif m==1: return 'int w%d = 0; N%d: w%d++; if (w%d < 3 && %s) goto N%d;'%(g.lab,g.lab,g.lab,g.lab,c,g.lab)
        else: q='goto L%d;'%R.choice([1,1,2])
    return R.choice(['if (%s) %s'%(c,q),'if (%s) %s'%(c,q),'if (%s) { %s }'%(c,q),'if (%s) ; else %s'%(c,q),'for (int k = 0; k < 3; k++) if (k == 1 && %s) %s'%(c,q),'while (%s) %s'%(c,q),'do if (%s) %s while (0);'%(c,q),'switch (%s) { case 1: %s }'%(c,q),'if (%s) if (i) %s'%(c,q),'{ if (%s) %s }'%(c,q)])
G.ret=ret
KIND={'i':('int','f%d(%s)','printf("%%d\\n", f%d(%s));'),'d':('double','','printf("%%g\\n", f%d(%s));'),'l':('long','','printf("%%ld\\n", f%d(%s));'),'c':('signed char','','printf("%%d\\n", f%d(%s));'),'D':('long double','','printf("%%Lg\\n", f%d(%s));'),'p':('P','','{ P r = f%d(%s); printf("%%d,%%d\\n", r.a, r.b); }'),'s':('S','','{ S r = f%d(%s); printf("%%d,%%d,%%g\\n", r.h[0], r.h[1], r.d); }'),'v':('void','','{ tr = -1; f%d(%s); printf("%%d\\n", tr); }')}
def run(a):
    seed,arms=a; R=random.Random(seed); o=[se.PRE,'P gp0 = {3, 4}; S gs0 = {{1, 2, 3, 4, 5, 6, 7}, 2};']; E=[]
    o.append('int tr; int arr0[9] = {4, 5, 6}; int id3(int a, int b, int c);')
    call=[]
    for k in range(30):
        g=G(R); g.go=True; g.comp=R.random()<.25; g.T=R.choice('iiiidlcDpsv'); d=R.choice([2,3,3,4]); T=g.T
        e={'i':g.e,'d':g.e,'l':g.e,'c':g.e,'D':g.e,'p':g.p,'s':g.st,'v':g.e}[T](d)
        body=R.choice(['return %s;','return %s;','int a = i * 3, b = j + 1, c = i ^ j, q = a + b; %s'%('(void)(%s); tr = a + b + c + q;' if T=='v' else 'return ({ %s; });'),'if (i) return %s; return %s;'%('%s',{'p':'(P){1, 2}','s':'st','v':''}.get(T,'9')),'(void)(%s); return'+({'p':' gp0','s':' gs0','v':''}.get(T,' i + j'))+';'])
        if T=='v': body=R.choice(['(void)(%s); tr = 7;','int a = i * 3, b = j + 1; (void)(%s); tr = a + b;','for (int m = 0; m < 2; m++) { tr = m; (void)(%s); }'])
        dflt={'p':'(P){res, 2}','s':'st','v':''}.get(T,'res')
        x={'p':'(%s).a','s':'(int)(%s).d'}.get(T,'(%s)')%e
        body=R.choice(['int res = 0; for (int m = 0; m < 3; m++) { res += (int)X; L1: res = (res %% 1000) * 3 + m; } L2: res += 7; %s return %s;','int res = i; int n = 0; L1: n++; if (n < 4) res = id(res %% 100) + (int)X; L2: if (n < 3) { n++; res = id2(res %% 100, (int)X) + n; } %s return %s;','int res = 1, a = i * 3, b = j + 1; res = id(a) + (int)X * b; res = arr0[id(1)] + id2(id(b), (int)X); L1: res += a; L2: res = res %% 1000 + b; %s return %s;'])%('tr = res;' if T=='v' else '',dflt)
        e='%s'; import re as _re; body=body.replace('X',x,1).replace('X',_re.sub(r'\bN(\d+)\b',r'M\1',x)).replace('%','%%')+'%.0s'
        E.append((T,body%e)); o.append('__attribute__((noinline)) %s f%d(int i, int j) { %s }'%(KIND[T][0],k,body%e)); call+=[KIND[T][2]%(k,'1, 2'),KIND[T][2]%(k,'0, 5')]
    o.append('int main(void) { '+' '.join(c+' fflush(0);' for c in call)+' return 0; }')
    D=S+'sef/'; os.makedirs(D,exist_ok=True); p=D+'z%d'%seed; open(p+'.c','w').write('\n'.join(o))
    def go(cc,o):
        r=subprocess.run(cc+['-std=gnu17','-w','-c',p+'.c','-o',o+'.o'],capture_output=True,text=True)
        if r.returncode: return 'REF '+r.stderr[-200:]
        if 'clang' not in cc[0]:
            k=subprocess.run([S+'objcheck',o+'.o'],capture_output=True,text=True)
            if k.returncode: return 'OBJCHECK '+k.stdout[:200]+k.stderr[:200]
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
                        if show>0: show-=1; print(seed,k,n,a,b or 'CRASH',str(E[k])[:500])
                        if len(b)<2: break
    print('functions',tot,'clang refused',cb,'wrong',bad)
