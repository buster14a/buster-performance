# genf.py SEED N: function types: which of near ones _Generic selects, for each way to declare and name a function.
import random,sys,os
DEEP=int(os.environ.get('DEEP','0')) # that many pointers more in a parameter or result
seed,n=int(sys.argv[1]),int(sys.argv[2]); R=random.Random(seed)
B=['int','char','signed char','unsigned char','short','long','long long','unsigned long long','double','float','_Bool','struct S','void','long double']
def Q(t): return (['','const '][t[0]]+['','volatile '][t[1]]+['','restrict '][t[2]])
def rq(p): 
    r=R.random(); x=(0,0) if r<.45 else (1,0) if r<.72 else (0,1) if r<.92 else (1,1)
    return x+((1 if p and R.random()<.35 else 0),)
# type: ('b',base,quals) ('p',type,quals) ('a',type,n) ('f',ret,params,var)
def rt(d,fn=1):
    r=R.random()
    if fn and d and r<.12: return ('p',rf(d-1,1),rq(0))
    k=R.choice([0,1,1,1,2,2,3]); k+=R.randint(0,DEEP) if DEEP else 0; b=R.choice(B)
    if b=='void' and k==0: k=1
    t=('b',b,rq(0))
    for i in range(k):
        if i==1 and b!='void' and R.random()<.1: t=('a',t,R.randint(1,4))
        t=('p',t,rq(1))
    return t
NEST=int(os.environ.get('NEST','0')) # results are pointers to arrays or functions, up to this many inside one another
def rn(k):
    r=R.random(); t=rt(0,0)
    if k and r<.55: t=('p',('f',strip(rn(k-1)),[rt(0) for _ in range(R.randint(1,2))],int(R.random()<.1)),rq(0))
    elif k and r<.9:
        u=rn(k-1)
        if u[:2]==('b','void'): u=('b','int',(0,0,0))
        t=('p',('a',u,R.randint(1,4)),rq(1))
    for _ in range(R.choice([0,0,0,1,2])): t=('p',t,rq(1))
    return t
def rf(d,maxp=3):
    ret=rn(NEST) if NEST else rt(0,0)
    if ret[0]=='b' and R.random()<.5: ret=('b','void',(0,0,0))
    k=R.randint(1,maxp) if R.random()<.93 else (9 if maxp>1 else 1)
    return ('f',strip(ret),[rt(d) for _ in range(k)],int(R.random()<.12))
def strip(t): return t[:2]+((0,0,0),) if t[0] in 'bp' else t
def sp(t,x=''):
    if t[0]=='b': return Q(t[2])+t[1]+(' '+x if x else '')
    if t[0]=='p':
        y='*'+Q(t[2]).strip()+(' '+x if x else '')
        return sp(t[1],'('+y+')' if t[1][0] in 'af' else y)
    if t[0]=='a': return sp(t[1],x+'[%d]'%t[2])
    return sp(t[1],x+'('+', '.join(sp(p) for p in t[2])+(', ...' if t[3] else '')+')')
# every type reached by one flip below a parameter's or the result's top
def flips(t,top):
    if t[0] in 'bp' and not top:
        for k in range(3 if t[0]=='p' and t[1][0]!='f' else 2):
            q=list(t[2]); q[k]^=1; yield t[:2]+(tuple(q),)
    if t[0]=='b':
        for b in {'char':['signed char'],'signed char':['char'],'long':['long long'],'long long':['long']}.get(t[1],[]): yield ('b',b,t[2])
    if t[0]=='p': 
        for u in flips(t[1],0): yield ('p',u,t[2])
    if t[0]=='a':
        for u in flips(t[1],0): yield ('a',u,t[2])
    if t[0]=='f':
        for u in flips(t[1],1): yield ('f',u,t[2],t[3])
        for i,p in enumerate(t[2]):
            for u in flips(p,1): yield ('f',t[1],t[2][:i]+[u]+t[2][i+1:],t[3])
def canon(t):  # drop what a function's type doesn't have
    if t[0]=='b': return t
    if t[0]=='p': return ('p',canon(t[1]),t[2])
    if t[0]=='a': return ('a',canon(t[1]),t[2])
    return ('f',strip(canon(t[1])),[strip(canon(p)) for p in t[2]],t[3])
decl=[];main=[]
# the pointers in a type's longest chain, a parameter's counted on its own, and whether a function's result points to an array or a function
def depth(t):
    if t[0]=='b': return 0
    if t[0]=='p': return 1+depth(t[1]) if t[1][0]!='f' else max(1+depth(t[1][1]),*[depth(p) for p in t[1][2]])
    if t[0]=='a': return depth(t[1])
    return max([depth(t[1])]+[depth(p) for p in t[2]])
def nested(t):
    if t[0]=='b': return False
    if t[0] in 'pa': return nested(t[1])
    r=t[1]
    while r[0]=='p': r=r[1]
    return r[0] in 'af' or nested(t[1]) or any(nested(p) for p in t[2])
def check(tag,e,t,sink=None):
    tag+=' [%d pointers%s]'%(depth(t),', nested result' if nested(t) else '')
    o={sp(canon(t)):1}
    fl=[sp(canon(u)) for u in flips(t,0) if canon(u)[2]!=None]
    R.shuffle(fl)
    for u in fl[:7]: o[u]=1
    for u in o: (main if sink is None else sink).append('    printf("%%s %%d\\n", "%s | %s", _Generic((%s), %s: 1, default: 0));'%(tag,u,e,u))
P=lambda t:('p',t,(0,0,0))
CT=['proto','static','def','named','inline','fnptr','fnptrc','member','fntd','fntd2','fntdp','block','amp','star','param','paramfn','typeof','typeofp','auto','arr','pp','redecl','ret','retcall','local','cast','cond','paren','extern','lstatic','ltd','blocktd','deffwd','tdq','paramtd']
for i in range(n):
    c=CT[i%len(CT)]; f=rf(2); x='x%d'%i; p=P(f); D=decl.append
    names=lambda t,w: sp(t[1],w+'('+', '.join(sp(a,'a%d'%k) for k,a in enumerate(t[2]))+(', ...' if t[3] else '')+')')
    body=' { __builtin_trap(); }'
    if c in('proto','amp','star','cond','typeof','typeofp','extern'):
        D(('extern ' if c=='extern' else '')+sp(f,x)+';')
        if c=='typeof': D('extern __typeof__(%s) y%d;'%(x,i)); check(c,'y%d'%i,p)
        elif c=='typeofp': D('static __typeof__(&%s) y%d;'%(x,i)); check(c,'y%d'%i,p)
        else: check(c,{'amp':'&','star':'*'}.get(c,'')+x if c!='cond' else '1 ? %s : 0'%x,p)
    elif c in('named','redecl','deffwd'):
        if c=='deffwd': D(sp(f,x)+';')
        D((names(f,x)+(body if c=='deffwd' else ';')))
        if c=='redecl': D(sp(f,x)+';')
        check(c,x,p)
    elif c in('static','def','inline'): D({'static':'static ','def':'','inline':'static inline '}[c]+names(f,x)+body); check(c,x,p)
    elif c=='paren': D(sp(f,'(%s)'%x)+';'); check(c,x,p)
    elif c=='fnptr': D('static '+sp(p,x)+';'); check(c,x,p); check(c+'*','*'+x,p); check(c+'&','&'+x,P(p))
    elif c=='fnptrc': D('extern '+sp(('p',f,(1,0,0)),x)+';'); check(c,x,p); check(c+'&','&'+x,P(('p',f,(1,0,0))))
    elif c=='member': D('struct M%d { int k; %s; };\nstatic struct M%d %s;'%(i,sp(p,'m'),i,x)); check(c,x+'.m',p); check(c+'&','&%s.m'%x,P(p))
    elif c=='fntd': D('typedef '+sp(f,'F%d'%i)+';\nextern F%d %s;'%(i,x)); check(c,x,p)
    elif c=='fntd2': D('typedef '+sp(f,'F%d'%i)+';\nstatic F%d *%s;'%(i,x)); check(c,x,p)
    elif c=='fntdp': D('typedef '+sp(p,'F%d'%i)+';\nstatic F%d %s;'%(i,x)); check(c,x,p)
    elif c=='tdq':
        f=('f',f[1],[rt(0,0)]+f[2][:1],0); a=f[2][0]; D('typedef '+sp(a,'T%d'%i)+';\nvoid %s(T%d, T%d *, const T%d *);'%(x,i,i,i)); 
        if a[2][0]: a2=a
        else: a2=a[:2]+((1,)+a[2][1:],)
        check(c,x,P(('f',('b','void',(0,0,0)),[a,P(a),P(a2)],0)))
    elif c=='arr': D('static '+sp(('a',p,3),x)+';'); check(c,x,P(p)); check(c+'[]',x+'[1]',p)
    elif c=='pp': D('static '+sp(P(p),x)+';'); check(c,x,P(p)); check(c+'*','*'+x,p)
    elif c in('ret','retcall'):
        g=('f',p,[rt(1)],0); D(sp(g,x)+';')
        if c=='ret': check(c,x,P(g)); check(c+'def',x,P(g))
        else: D('extern '+sp(P(g),'r%d'%i)+';'); D('extern '+sp(strip(rt(0,0)) if 0 else ('b','int',(0,0,0)),'u%d'%i)+';'); g2=('f',p,[('b','int',(0,0,0))],0); D(sp(g2,'q%d'%i)+';'); check(c,'q%d(1)'%i,p)
    elif c=='cast': check(c,'(%s)0'%sp(p),p)
    elif c in('block','param','paramfn','auto','local','lstatic','ltd','blocktd','paramtd'):
        b=[]; h='static void g%d(void)\n{'%i; call='g%d();'%i
        if c=='block': b.append('    '+sp(f,x)+';'); check(c,x,p,b)
        elif c=='local': b.append('    '+sp(p,x)+' = 0; (void)%s;'%x); check(c,x,p,b)
        elif c=='lstatic': b.append('    static '+sp(p,x)+'; (void)%s;'%x); check(c,x,p,b)
        elif c=='ltd': b.append('    typedef '+sp(f,'F')+'; F *%s = 0; (void)%s;'%(x,x)); check(c,x,p,b)
        elif c=='blocktd': b.append('    typedef '+sp(f,'F')+'; F %s;'%x); check(c,x,p,b)
        elif c=='auto': D(sp(f,'y%d'%i)+';'); D('static '+sp(p,'z%d'%i)+';'); b.append('    __auto_type a = z%d; (void)a;'%i); check(c,'a',p,b)
        else:
            if c=='paramtd': D('typedef '+sp(f,'F%d'%i)+';')
            h='static void g%d(int k, %s)\n{'%(i,sp(p,x) if c=='param' else sp(f,x) if c=='paramfn' else 'F%d %s'%(i,x)); call='g%d(0, 0);'%i; check(c,x,p,b); check(c+'g','g%d'%i,P(('f',('b','void',(0,0,0)),[('b','int',(0,0,0)),p],0)),b)
        D(h+'\n'+'\n'.join(b)+'\n}'); main.append('    '+call)
print('int printf(const char* restrict, ...);\nstruct S { int a; };'); print('\n'.join(decl)); print('int main(void)\n{'); print('\n'.join(main)); print('    return 0;\n}')
