# lvfuzz.py DRVDIR SEED N [bad%]: random nested expressions with & ++ -- and assignments, one per function; refusals compared with clang's
import random,subprocess,sys,os,glob,re,collections,multiprocessing as mp
S=os.environ['S']; D,seed,N=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); BAD=float(sys.argv[4])/100 if len(sys.argv)>4 else 0.03
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
PRE='struct T { int z; const int cz; }; struct S { int x; struct S* n; int a[3]; int* q; struct T t; const int c; const struct S* k; struct T u[2]; }; typedef struct S SS; typedef const struct S CS; typedef int I; struct S fs(void); struct S* fp(int); int* fq(int); int fi(int); struct S gs; int gx, ga[4]; const int gc; struct S* gp; int two(int, int);\n'
HEAD='int f%d(int x, int* q, int** pp, struct S s, struct S* p, struct S** ps, const struct S* k, const int* cq, const int c, int i) { int a[4]; struct S b; struct S* const h = p; '
def P(r,e): return '('+e+')' if r.random()<.35 else e
class G:
    def __init__(s,r): s.r=r
    def pick(s,*o): return s.r.choice(o)()
    def bad(s): return s.r.random()<BAD
    def li(s,d):  # lvalue int
        r=s.r
        if s.bad(): return P(r,r.choice([lambda:s.vi(d-1),lambda:'c',lambda:'gc',lambda:'cq[1]',lambda:'*cq',lambda:s.ls(d-1)+'.c',lambda:s.ls(d-1)+'.t.cz',lambda:s.vps(d-1)+'->c',lambda:'k->x',lambda:'k->n->c',lambda:'fs().x',lambda:'k->a[1]',lambda:s.ls(d-1)+'.k->x',lambda:'(('+s.vi(d-1)+'), '+s.li(d-1)+')',lambda:'__func__[0]'])())
        if d<=0: return P(r,r.choice(['x','gx','a[1]','ga[i]','s.x','p->x','*q','q[1]','b.x','gs.x','h->x']))
        return P(r,r.choice([lambda:'*'+P(r,s.vq(d-1)),lambda:s.pq(d-1)+'['+s.vi(d-1)+']',lambda:s.ls(d-1)+'.x',lambda:s.pps(d-1)+'->x',lambda:s.ls(d-1)+'.a['+s.vi(d-1)+']',lambda:s.pps(d-1)+'->a['+s.vi(d-1)+']',lambda:s.ls(d-1)+'.t.z',lambda:s.pps(d-1)+'->u[1].z',lambda:'(*'+P(r,s.vps(d-1))+').x',lambda:'k->n->x',lambda:'*(int*)'+P(r,s.vq(d-1)),lambda:'(&'+s.li(d-1)+')['+s.vi(d-1)+']',lambda:'*&'+s.li(d-1),lambda:'fq('+s.vi(d-1)+')[1]',lambda:'fp('+s.vi(d-1)+')->x',lambda:'x',lambda:s.vi(0)+'[a]',lambda:'*(1, '+s.vq(d-1)+')',lambda:'({ '+s.vps(d-1)+'; })->x'])())
    def ls(s,d):
        r=s.r
        if d<=0: return P(r,r.choice(['s','b','gs','*p','p[1]','**ps','*h']))
        return P(r,r.choice([lambda:'(*'+P(r,s.vps(d-1))+')',lambda:s.pps(d-1)+'['+s.vi(d-1)+']',lambda:'(&'+s.ls(d-1)+')[1]',lambda:'s',lambda:'(*(SS*)'+P(r,s.vps(d-1))+')'])())
    def pq(s,d): # postfix-able int pointer
        r=s.r
        return r.choice([lambda:'q',lambda:'a',lambda:'ga',lambda:'('+s.vq(d-1)+')',lambda:s.ls(d-1)+'.q',lambda:s.pps(d-1)+'->a',lambda:'fq(1)',lambda:'(*pp)',lambda:'pp[1]'])() if d>0 else r.choice(['q','a','ga'])
    def pps(s,d):
        r=s.r
        return r.choice([lambda:'p',lambda:'h',lambda:'gp',lambda:'('+s.vps(d-1)+')',lambda:s.ls(d-1)+'.n',lambda:s.pps(d-1)+'->n',lambda:'fp(1)',lambda:'(*ps)',lambda:'ps[1]'])() if d>0 else r.choice(['p','h','gp'])
    def vq(s,d):
        r=s.r
        if d<=0: return r.choice(['q','a','&x','ga','*pp'])
        return P(r,r.choice([lambda:'&'+s.li(d-1),lambda:P(r,s.vq(d-1))+' + '+s.vi(d-1),lambda:'q++',lambda:'++q',lambda:'*pp',lambda:'(q = '+s.vq(d-1)+')',lambda:'(x ? '+s.vq(d-1)+' : '+s.vq(d-1)+')',lambda:'(int*)'+P(r,s.vps(d-1)),lambda:s.ls(d-1)+'.q',lambda:'(1, '+s.vq(d-1)+')',lambda:'&'+s.ls(d-1)+'.x',lambda:'&'+s.pps(d-1)+'->x',lambda:s.pps(d-1)+'->q++',lambda:'--'+s.pps(d-1)+'->q'])())
    def vps(s,d):
        r=s.r
        if d<=0: return r.choice(['p','&s','gp','*ps','h'])
        return P(r,r.choice([lambda:'&'+s.ls(d-1),lambda:s.pps(d-1)+'->n',lambda:'p++',lambda:'--p',lambda:'(p = '+s.vps(d-1)+')',lambda:'(struct S*)'+P(r,s.vq(d-1)),lambda:'(x ? '+s.vps(d-1)+' : p)',lambda:'&'+s.pps(d-1)+'[1]',lambda:'(*ps)++',lambda:'(p += '+s.vi(d-1)+')'])())
    def vi(s,d):
        r=s.r
        if d<=0: return r.choice(['x','1','i','c','gx','k->x','*cq','sizeof(int)'])
        return P(r,r.choice([lambda:s.li(d-1)+r.choice(['++','--']),lambda:r.choice(['++','--'])+s.li(d-1),lambda:'('+s.li(d-1)+' '+r.choice(['=','+=','*=','<<='])+' '+s.vi(d-1)+')',lambda:s.vi(d-1)+' '+r.choice(['+','-','*','&','|','<','==','&&',','][:8])+' '+s.vi(d-1),lambda:'-'+P(r,s.vi(d-1)) if 0 else '- '+s.vi(d-1),lambda:'!'+s.vi(d-1),lambda:'(int)'+P(r,s.vi(d-1)),lambda:'fi('+s.vi(d-1)+')',lambda:'two('+s.vi(d-1)+', '+s.li(d-1)+'++)',lambda:s.li(d-1),lambda:'sizeof('+s.li(d-1)+')',lambda:'sizeof '+s.li(d-1),lambda:'(x ? '+s.vi(d-1)+' : '+s.vi(d-1)+')',lambda:'('+s.vi(d-1)+', '+s.vi(d-1)+')',lambda:'(&'+s.li(d-1)+' == q)',lambda:'({ '+s.vi(d-1)+'; })',lambda:'(('+s.ls(d-1)+' = '+s.ls(d-1)+', 1))' if 0 else 'fi(('+s.vi(d-1)+'))'])())
    def st(s,d):
        r=s.r
        e=r.choice([lambda:s.li(d)+' '+r.choice(['=','=','+=','|='])+' '+s.vi(d-1),lambda:s.vi(d),lambda:s.li(d)+r.choice(['++','--']),lambda:r.choice(['++','--'])+s.li(d),lambda:s.pps(d)+'->n = '+s.vps(d-1),lambda:'q = &'+s.li(d),lambda:'p = &'+s.ls(d),lambda:'*'+P(r,s.vq(d))+' = '+s.vi(1),lambda:'('+s.vi(d)+')'])()
        return r.choice(['%s;','%s;','if (i) %s;','(void)(%s);','for (; i; %s) i--;','return (int)(long)(%s);','x = 1, %s;'])%e
def refused(d,lines,tag):
    p=f'{S}/lv/{tag}.c'; open(p,'w').write(PRE+''.join(HEAD%k+l+' return 0; }\n' for k,l in lines)); r=subprocess.run(d+['-w','-c',p,'-o',p+'.o'],capture_output=True,text=True)
    m=re.search(r':(\d+): error: (.*)',r.stderr); return r.returncode,(int(m.group(1)) if m else 0),(m.group(2) if m else r.stderr[:200])
def job(k):
    r=random.Random(seed*1000+k); g=G(r); L=[(i,g.st(r.randint(1,4))) for i in range(200)]
    p=f'{S}/lv/c{k}.c'; open(p,'w').write(PRE+''.join(HEAD%i+l+' return 0; }\n' for i,l in L))
    e=subprocess.run([CL,'-w','-fsyntax-only','-ferror-limit=0',p],capture_output=True,text=True).stderr
    bad={int(x)-2:m for x,m in reversed(re.findall(r'\.c:(\d+):\d+: error: (.*)',e))}
    out=[]
    for name,d in (('cc',[D+'/buster-cc']),('opt',[D+'/buster-opt','-O2'])):
        good=[x for x in L if x[0] not in bad]
        while good:
            c,line,msg=refused(d,good,f'g{k}{name}')
            if c==0: break
            i=line-2
            if not 0<=i<len(good): out.append((name,'crash',msg,'?')); break
            out.append((name,'FALSE',msg,good[i][1])); del good[i]
        for x in L:
            if x[0] in bad and refused(d,[x],f'b{k}{name}')[0]==0: out.append((name,'missed',bad[x[0]][:70],x[1]))
    for x in L:
        if x[0] in bad:
            a=refused([D+'/buster-cc'],[x],f'b{k}m'); b=refused([D+'/buster-opt','-O2'],[x],f'b{k}m')
            if a!=b: out.append(('both','MESSAGE',a[2][:60]+' / '+b[2][:60],x[1]))
    return len(L),len(bad),out
if __name__=='__main__':
    os.makedirs(S+'/lv',exist_ok=True)
    with mp.Pool(4) as pool: R=pool.map(job,range(N),chunksize=1)
    print(sum(a for a,_,_ in R),'functions,',sum(b for _,b,_ in R),'that clang refuses')
    g=collections.OrderedDict()
    for _,_,o in R:
        for n,k,m,l in o: g.setdefault((k,n,m),[]).append(l)
    for k,v in sorted(g.items(),key=lambda t:(t[0][0],-len(t[1]))): v.sort(key=len); print(len(v),*k,'|',' ## '.join(v[:3])[:330])
