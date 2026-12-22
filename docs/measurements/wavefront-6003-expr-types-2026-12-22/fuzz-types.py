import random,subprocess,sys,concurrent.futures as cf
import importlib.util
S='/tmp/claude-0/s/675215106676/scratchpad/'
sys.argv,av=['x'],sys.argv
spec=importlib.util.spec_from_file_location('ty',S+'ty.py'); ty=importlib.util.module_from_spec(spec); spec.loader.exec_module(ty)
class G:
    def __init__(s,R): s.R=R; s.n=0; s.vars=[{}]
    def nm(s): s.n+=1; return 'v%d'%s.n
    def loc(s,t): return [v for f in s.vars for v,k in f.items() if k==t]
    def c(s,*a): return s.R.choice(a)()
    def block(s,t,d):
        R=s.R; s.vars.append({}); o=[]
        for _ in range(R.randrange(3)):
            k=R.choice('ISLFDP'); v=s.nm()
            if R.random()<.3 and s.vars[0] is not None: v=R.choice(['i','c','x1','x2'])
            if v in s.vars[-1]: continue
            T={'I':'int','S':'short','L':'long','F':'float','D':'double','P':'double*'}[k]
            f=R.randrange(5)
            if k=='P': o.append('%s %s = %s;'%(T,v,s.p(d-1)))
            elif f==0: o.append('__auto_type %s = (%s)1;'%(v,T))
            else: o.append('%s %s = 1;'%(T,v))
            s.hide(v); s.vars[-1][v]=k
        if R.random()<.3: o.append(R.choice(['if (1) { ; }','while (0) { }','{ int zz = 1; }','do { ; } while (0);',';','(void)0;']))
        e=(s.i if t=='i' else s.f if t=='f' else s.p)(d-1)
        s.vars.pop(); return '({ '+' '.join(o)+' '+e+'; })'
    def hide(s,v):
        s.hid=getattr(s,'hid',{})
    def cur(s,v):
        for f in reversed(s.vars):
            if v in f: return f[v]
        return {'i':'I','c':'C'}.get(v)
    def names(s,ks): 
        out=[]
        for v in {v for f in s.vars for v in f}|{'i','c'}:
            if s.cur(v) in ks: out.append(v)
        return sorted(out)
    def i(s,d):
        R=s.R; n=s.names('ISLC'); at=[lambda:R.choice(n) if n else '1',lambda:R.choice(['vl','vs','sa[1]','lst.h[1]','lsp->h[2]','(short)3','1L','2u',"'a'",'sa2[1]','__builtin_offsetof(S, d)','__builtin_bswap16(1)','__builtin_clz(1u)','b2'])]
        if d<=0: return s.c(*at)
        r=lambda:s.i(d-1)
        return s.c(at[0],at[1],lambda:'(%s %s %s)'%(r(),R.choice(['+','-','*','&','|','^','<<','>>','/','%','==','<','&&','||']),r()),lambda:'%s %s %s'%(s.u(d-1),R.choice('+-*'),s.u(d-1)),lambda:R.choice(['-','~','!','+'])+s.u(d-1),lambda:'(%s)%s'%(R.choice(['char','short','long','unsigned','unsigned char','_Bool']),s.u(d-1)),
          lambda:'++'+R.choice(['vl','vs','sa[1]','*&vs','*&vl','lsp->h[1]','*lsp->h','sa2[2]']),lambda:R.choice(['vl','vs','sa[1]'])+R.choice(['++','--']),lambda:s.block('i',d),lambda:s.gen('i',d),lambda:'(%s ? %s : %s)'%(r(),r(),r()),lambda:'(%s, %s)'%(s.f(d-1),r()),lambda:'__builtin_expect(%s, 1)'%r(),lambda:'__atomic_%s(&%s, 1, 0)'%(R.choice(['fetch_add','sub_fetch','exchange_n','fetch_or']),R.choice(['vl','vs'])),lambda:'__atomic_load_n(%s, 0)'%R.choice(['&vl','&vs','lsp->h','&sa[1]','sa2 + 1']),lambda:'(%s - %s)'%(s.p(d-1),s.p(d-1)),lambda:'(int)sizeof(%s)'%s.f(d-1),lambda:'(vs %s %s)'%(R.choice(['=','+=','<<=']),r()))
    def u(s,d):
        e=s.i(d); return e if e[0]=='(' and e[-1]==')' and False else '('+e+')'
    def f(s,d):
        R=s.R; n=s.names('FD'); at=[lambda:R.choice(n) if n else '1.5',lambda:R.choice(['1.5f','2.5','da[1]','lst.d','lsp->d','lp[0]','1.5L','__builtin_inf()','__builtin_inff()','fr0(1)','(*fp)(1)','fr(1).d','(*fr0)(1)','*pp[0]'])]
        if d<=0: return s.c(*at)
        r=lambda:s.f(d-1)
        return s.c(at[0],at[1],lambda:'(%s %s %s)'%(r(),R.choice('+-*/'),R.choice([s.i,s.f])(d-1)),lambda:'(%s %s %s)'%(s.i(d-1),R.choice('+-*/'),r()),lambda:'-(%s)'%r(),lambda:'(float)(%s)'%s.i(d-1),lambda:'*'+s.p(d-1),lambda:'++*'+s.p(d-1),lambda:'(*%s)++'%s.p(d-1),lambda:'%s[%s]'%(s.p(d-1),s.i(d-1)),lambda:'(1)[%s]'%s.p(d-1),lambda:s.block('f',d),lambda:s.gen('f',d),lambda:'(%s ? %s : %s)'%(s.i(d-1),r(),s.i(d-1)),lambda:'(%s, %s)'%(s.i(d-1),r()),lambda:'__builtin_floor(%s)'%r())
    def p(s,d):
        R=s.R; n=s.names('P'); at=[lambda:'('+R.choice(n)+')' if n else 'da',lambda:R.choice(['da','lp','pp[1]','(da + 1)','(&lsp->d)','ppp[0]','(++lp)','lp2'])]
        if d<=0: return s.c(*at)
        return s.c(at[0],at[1],lambda:s.block('p',d),lambda:s.gen('p',d),lambda:'(%s + %s)'%(s.p(d-1),s.i(d-1)),lambda:'(%s ? %s : %s)'%(s.i(d-1),s.p(d-1),s.p(d-1)),lambda:'(&%s[1])'%s.p(d-1),lambda:'(%s, %s)'%(s.i(d-1),s.p(d-1)))
    def gen(s,t,d):
        T=['char','short','int','long','unsigned','unsigned long','float','double','double*','unsigned char','unsigned short','long double','_Bool']; s.R.shuffle(T)
        e=s.i if t=='i' else s.f if t=='f' else s.p
        A=['%s: %s'%(x,e(d-2)) for x in T[:s.R.randrange(1,4)]]; A.insert(s.R.randrange(len(A)+1),'default: '+e(d-1))
        return '_Generic((%s), %s)'%(s.R.choice([s.i,s.f,s.p])(d-1),', '.join(A))
def file(seed,which):
    R=random.Random(seed); o=[ty.PRE,'long R[400];']; E=[]
    for k in range(40):
        g=G(R); t=R.choice('iiffp'); e={'i':g.i,'f':g.f,'p':g.p}[t](R.choice([2,3,3,4])); E.append(e)
        o.append('__attribute__((noinline)) long g%d(int i, char c) { %s return (long)(sizeof (%s)) * 100000 + (long)(_Alignof (%s)) * 1000 + %s; }'%(k,ty.L.replace('lab:;',''),e,e,ty.G%e))
    o.append('int main(void) {'+' '.join('printf("%%ld\\n", g%d(1, 2));'%k for k in range(40))+' return 0; }')
    return '\n'.join(o),E
def run(a):
    seed,arms=a; src,E=file(seed,0); p=S+'tyf/z%d'%seed; open(p+'.c','w').write(src); out=[]
    def go(cc,o):
        r=subprocess.run(cc+['-std=gnu17','-w','-c',p+'.c','-o',o+'.o'],capture_output=True,text=True)
        if r.returncode: return 'REF '+r.stderr[:300]
        subprocess.run(['clang','-no-pie',o+'.o','-o',o]); return subprocess.run([o],capture_output=True,text=True).stdout.split()
    ref=go(['clang'],p+'r')
    if isinstance(ref,str): return seed,'CLANG '+ref,None,None
    res=[]
    for n,cc in arms: res.append((n,go(cc,p+n)))
    return seed,ref,res,E
if __name__=='__main__':
    A={'main':['main'],'h4':['h4'],'opt':['buster-wf-opt','-O2']}
    arms=[(n,[S+'bin/'+A[n][0]]+A[n][1:]) for n in av[3].split(',')]; bad={n:0 for n,_ in arms}; tot=0; cb=0; shown=0
    with cf.ThreadPoolExecutor(4) as x:
        for seed,ref,res,E in x.map(run,[(k,arms) for k in range(int(av[1]),int(av[2]))]):
            if isinstance(ref,str): cb+=1; print(ref[:200]) if cb<3 else 0; continue
            tot+=40
            for n,r in res:
                if isinstance(r,str): bad[n]+=40; print(seed,n,r[-150:]); continue
                for k in range(40):
                    if r[k]!=ref[k]:
                        bad[n]+=1
                        if shown<int(av[4]): shown+=1; print(seed,n,ref[k],r[k],E[k][:300])
    print('expressions',tot,'clang refused files',cb,'wrong',bad)
