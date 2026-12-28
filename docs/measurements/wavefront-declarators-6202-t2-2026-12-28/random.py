# rnd.py SEED N DRIVER...: random declarators against a chain of typedefs, and broken ones against clang and gcc
import random,subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
seed,N=int(sys.argv[1]),int(sys.argv[2]); drv=sys.argv[3:]
D='/tmp/claude-0/s/121489920569/scratchpad/rnd'; os.makedirs(D,exist_ok=True)
BASE=['int','char','struct P','double','unsigned long','F0','A0','enum E','signed char','long long','V0','T0']
PRE='typedef int F0(int, char *); typedef int A0[3]; struct P { int x; }; enum E { E0, E1 }; typedef void *V0; typedef const char *T0;\n'
def gen(r,depth,first=True):
    # a type as a list of steps from the base outwards: ('p',quals) ('a',n) ('f',params)
    st=[]; b=r.choice(BASE); last='f' if b=='F0' else 'a' if b=='A0' else 'o'
    for _ in range(r.randint(0,depth)):
        k=r.choice('ppppaaff' if last not in 'fa' else 'pppaa' if last=='a' else 'p')
        if last=='f' and k!='p': k='p'
        if last=='a' and k=='f': k='p'
        if k=='p': st.append(('p',r.choice(['','','','const','volatile','const volatile','restrict'] if last!='f' else ['','const'])))
        elif k=='a': st.append(('a',r.randint(1,4)))
        else: st.append(('f',r.choice(['void','int, char *','int (*)(void), ...','const int [3]','struct P, double','','F0','int (*(*)(int))[2], A0'])))
        last=k if k!='p' else 'o'
    return b,st,last
def decl(r,b,st,name,noise=True):
    d=name; prev=None
    for k,v in reversed(st):
        if k=='p':
            at=r.choice(['']*8+[' __attribute__((unused)) ']) if noise and name else ''
            d='*'+at+v+(' ' if v and d[:1].isalnum() or v else '')+d; prev='p'
        else:
            if prev=='p': d='('+d+')'
            elif noise and name and r.random()<.12: d='('+d+')'
            d=d+('[%d]'%v if k=='a' else '(%s)'%v); prev=k
    if noise and name and r.random()<.1: d='('+d+')'
    return b+' '+d
def chain(i,b,st):
    s='typedef %s C%d_0;\n'%(b,i)
    for j,(k,v) in enumerate(st):
        s+='typedef C%d_%d '%(i,j)+('*%s C%d_%d;\n'%(v,i,j+1) if k=='p' else 'C%d_%d[%d];\n'%(i,j+1,v) if k=='a' else 'C%d_%d(%s);\n'%(i,j+1,v))
    return s,'C%d_%d'%(i,len(st))
PL=['file','static','extern','list','member','block','bstatic','blist','typedef','btypedef','param','kr','name','cast','stmt','for','bextern']
def same(x,t): return '_Static_assert(_Generic((__typeof__(%s) *)0, %s *: 1, default: 0), "%s");\n'%(x,t,x)
def unit(r,n,base):
    s=PRE
    for i in range(base,base+n):
        b,st,last=gen(r,6); c,t=chain(i,b,st); s+=c; pl=r.choice(PL); x='x%d'%i; d=lambda nm:decl(r,b,st,nm); fn=last=='f'; obj=not fn
        hasconst=False
        if pl=='file': s+=d(x)+';\n'+same(x,t)
        elif pl=='static': s+='static '+d(x)+';\n'+same(x,t) if obj else 'extern '+d(x)+';\n'+same(x,t)
        elif pl=='extern': s+='extern '+d(x)+';\n'+same(x,t)
        elif pl=='list':
            dd=d(x)[len(b)+1:]; s+='extern %s y%d, *z%d, %s, *w%d;\n'%(b,i,i,dd,i)+same(x,t)
        elif pl=='member':
            if not obj: continue
            dd=d(x)[len(b)+1:]; q=r.choice(['',', *w%d'%i,' __attribute__((aligned(8)))']); s+='struct S%d { char c; %s %s%s; } s%d;\n'%(i,b,dd,q,i)+same('s%d.%s'%(i,x),t)+'_Static_assert(sizeof(s%d.%s) == sizeof(%s), "");\n'%(i,x,t)
        elif pl in('block','blist','bstatic','bextern'):
            if pl=='bstatic' and fn: pl='block'
            dd=d(x); 
            if pl=='blist': dd='extern %s *q%d, %s'%(b,i,dd[len(b)+1:])
            s+='void f%d(void) { %s%s; %s }\n'%(i,{'bstatic':'static ','bextern':'extern '}.get(pl,''),dd,same(x,t).strip())
        elif pl=='for':
            if fn: continue
            s+='void f%d(void) { for (%s;;) { %s break; } }\n'%(i,d(x),same(x,t).strip())
        elif pl=='typedef': s+='typedef '+d(x)+';\n'+same(x,t)
        elif pl=='btypedef': s+='void f%d(void) { typedef %s; %s }\n'%(i,d(x),same(x,t).strip())
        elif pl=='param': s+='void f%d(%s) { extern void g%d(%s); _Static_assert(_Generic(f%d, __typeof__(g%d) *: 1, default: 0), ""); (void)sizeof(x%d); }\n'%(i,d(x),i,t+' a',i,i,i)
        elif pl=='kr':
            s+='void f%d(x%d) %s; { %s }\n'%(i,i,d(x),same(x,('__typeof__(*(%s *)0) '%t) if False else t).strip() if last=='o' or not st and b not in('F0','A0') else '')
        elif pl=='name': s+=same(decl(r,b,st,''),t)
        elif pl=='cast':
            if last!='o' or (b=='struct P' and not st): continue
            u=st[:-1]+[('p','')] if st else st; c,t=chain(i+100000,b,u); s+=c+'_Static_assert(_Generic((%s)0, %s: 1, default: 0), "");\n'%(decl(r,b,st,''),t)
        elif pl=='stmt':
            s+='void f%d(void) { (void)sizeof(({ %s; %s 0; })); }\n'%(i,('extern ' if fn else '')+d(x),same(x,t).strip())
    return s
def mutate(r,i):
    b,st,last=gen(r,4); s=PRE; x='x'; t=decl(r,b,st,x); tok=[]
    import re
    tok=re.findall(r'__attribute__\(\(unused\)\)|\.\.\.|\w+|\S',t); m=r.randint(0,4); k=r.randrange(1,len(tok)+1)
    ins=r.choice(['*','(',')','[','[2]','()','const','int','x','[]','(void)','__attribute__((unused))',','])
    if m<=1: tok.insert(k,ins)
    elif m==2 and k<len(tok): del tok[k]
    elif m==3: tok.insert(k,ins); tok.insert(r.randrange(1,len(tok)+1),r.choice(['*','(',')','const','[2]']))
    t=' '.join(tok); pl=r.choice(['file','block','member','typedef','name','param','for','btypedef'])
    if pl=='file': return s+t+';\n'
    if pl=='block': return s+'void f(void) { '+t+'; }\n'
    if pl=='member': return s+'struct S { '+t+'; } s;\n'
    if pl=='typedef': return s+'typedef '+t+';\n'
    if pl=='btypedef': return s+'void f(void) { typedef '+t+'; }\n'
    if pl=='name': return s+'int s = sizeof('+' '.join(y for y in tok if y!='x')+');\n'
    if pl=='param': return s+'void f('+t+') { }\n'
    return s+'void f(void) { for ('+t+';;); }\n'
def cc(c,f,o): 
    x=subprocess.run(c+['-c',f,'-o',o],capture_output=True,text=True); return x.returncode,(x.stderr.strip().split('\n') or [''])[0]
REF=[['clang','-std=gnu17','-w','-fsyntax-only'],['gcc','-std=gnu17','-w','-fsyntax-only']]
def job(j):
    r=random.Random(seed*100003+j); out=[]; f='%s/%d_%d.c'%(D,seed,j)
    if j%2==0:
        n=60; s=unit(r,n,0); open(f,'w').write(s)
        for c in REF:
            rc,e=cc(c,f,f+'.o')
            if rc: return ('ref',f,c[0],e)
        for d in drv:
            rc,e=cc(d.split(',')+['-w'],f,f+'.o')
            if rc: out.append((f,d.split('/')[-1],rc,e))
        return out
    for q in range(12):
        s=mutate(r,q); g=f[:-2]+'_%d.c'%q; open(g,'w').write(s); v=[cc(c,g,g+'.o')[0]!=0 for c in REF]
        if v[0]!=v[1]: continue
        for d in drv:
            rc,e=cc(d.split(',')+['-w'],g,g+'.o')
            if (rc!=0)!=v[0] or rc<0: out.append((g,d.split('/')[-1],'accepts' if rc==0 else 'refuses',s.split('\n')[1],e[-80:]))
    return out
with ThreadPoolExecutor(4) as ex: R=list(ex.map(job,range(N)))
bad=[x for r in R if isinstance(r,list) for x in r]; ref=[r for r in R if isinstance(r,tuple)]
print(N,'jobs;',len(ref),'units that a reference refuses;',len(bad),'differences')
for x in ref[:3]: print('REF',x)
for x in bad[:int(os.environ.get('SHOW','14'))]: print(*x,sep=' | ')
