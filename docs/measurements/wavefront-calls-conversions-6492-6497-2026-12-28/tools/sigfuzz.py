# sigfuzz.py SEED N DIR...: random signatures and calls of them; each DIR's drivers accept what clang does, at the default tile and at random ones
import random,subprocess,sys,glob,re,os,concurrent.futures as F
S='/tmp/claude-0/s/459211951832/scratchpad'; CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]; seed,N,D=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3:]
T={'char':'char','uc':'unsigned char','sh':'short','int':'int','un':'unsigned','long':'long','ul':'unsigned long','ll':'long long','b':'_Bool','f':'float','d':'double','ld':'long double','i128':'__int128','ip':'int*','cp':'char*','ccp':'const char*','vp':'void*','cvp':'const void*','ipp':'int**','s':'struct S','sp':'struct S*','big':'struct B','bp':'struct B*','u':'union U','e':'enum E','fp':'int (*)(int)','fp2':'void (*)(char*, long)','ap':'int (*)[3]','wp':'int*'}
def decl(t,n): 
    x=T[t]
    return x.replace('(*)','(*%s)'%n,1) if '(*)' in x else x+' '+n
K=list(T)
def job(k):
    r=random.Random(seed*7919+k)
    H='struct S { int a; long b; }; struct B { long a[9]; }; union U { int a; double b; }; enum E { E0, E1 };\n'+''.join('extern %s;\n'%decl(t,'v_'+t) for t in K)+'int hh(int);\n'
    fs=[]
    for i in range(30):
        n=r.choice([0,1,1,2,2,3,3,4,5,6,7,8,9,12]); ps=[r.choice(K) for _ in range(n)]; q=r.random(); va=n>0 and q<.2; op=q>.92
        ret=r.choice(['int','long','void*','struct S','double','void']); fs.append((ps,va,op))
        H+='%s f%d(%s);\n'%(ret,i,'' if op else ', '.join([T[p] for p in ps]+(['...'] if va else [])) or 'void')
    L=[]
    for i in range(160):
        j=r.randrange(30); ps,va,op=fs[j]; a=[]
        for p in ps:
            q=r.random()
            a.append('v_'+p if q<.72 else r.choice(['0','(void*)0','1','"abc"','L"x"','u8"y"','v_'+r.choice(K),'hh(v_int)','1.5','v_ip','v_vp','&v_int','E1','(1 - 1)','(L"x")','v_e']))
        q=r.random()
        if q<.05: a.append('1')
        elif q<.1 and a: a.pop()
        if va: a+=[r.choice(['v_'+x for x in K]) for _ in range(r.randrange(4))]
        e='f%d(%s)'%(j,', '.join(a))
        if r.random()<.15 and a: e='hh((%s, 1))'%e
        L.append('void t%d(void) { %s; }\n'%(i,e))
    p=f'{S}/sf/{k}'; open(p+'.c','w').write(H+''.join(L))
    x=subprocess.run([CL,'-w','-fsyntax-only','-ferror-limit=0',p+'.c'],capture_output=True,text=True).stderr
    h=H.count('\n'); bad={int(m)-h-1 for m in re.findall(r'\.c:(\d+):\d+: error',x)}
    out=[]
    good=[l for i,l in enumerate(L) if i not in bad]
    for d in D:
        for drv in ('buster-cc','buster-opt'):
            g=list(good)
            while 1:
                open(f'{p}g.c','w').write(H+''.join(g)); y=subprocess.run([f'{d}/{drv}','-w','-c',f'{p}g.c','-o',f'{p}.o'],capture_output=True,text=True)
                if y.returncode==0: break
                m=re.search(r'\.c:(\d+): error: (.*)',y.stderr); i=int(m[1])-h-1 if m else -1
                out.append((os.path.basename(d),drv,'FALSE',g[i] if 0<=i<len(g) else '?',y.stderr[:120]))
                if not 0<=i<len(g): break
                del g[i]
            for i in bad:
                pos=r.randrange(len(good)+1) if good else 0
                open(f'{p}b.c','w').write(H+''.join(good[:0]+[L[i]])); y=subprocess.run([f'{d}/{drv}','-w','-c',f'{p}b.c','-o',f'{p}.o'],capture_output=True,text=True)
                if y.returncode==0: out.append((os.path.basename(d),drv,'MISSED',L[i],''))
    return len(good),len(bad),out
os.makedirs(S+'/sf',exist_ok=True); G=B=0; O=[]
with F.ThreadPoolExecutor(4) as ex:
    for g,b,o in ex.map(job,range(N)): G+=g; B+=b; O+=o
print(G,'valid calls,',B,'wrong ones,',len(O),'differ')
import collections
for (a,b),n in collections.Counter((x[1],x[2]) for x in O).items(): print(a,b,n)
for x in O[:14]: print(x[0],x[1],x[2],x[3].strip()[:150],x[4][-90:])
