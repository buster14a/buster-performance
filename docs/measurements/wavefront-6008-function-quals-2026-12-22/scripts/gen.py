# gen.py SEED N: a C file that prints, for each context and type, which of a set of near types _Generic selects.
import random,sys,os
DEEP=int(os.environ.get('DEEP','0')) # that many pointers more
seed,n=int(sys.argv[1]),int(sys.argv[2]); R=random.Random(seed)
RESTRICT=len(sys.argv)>3
BASES=['int','char','signed char','unsigned char','short','long','long long','unsigned long','double','struct S','void','_Bool','float']
# a type: base, list of quals from the innermost target (level depth) to the pointer itself (level 0)
def q(c,v,r=0): return ('const ' if c else '')+('volatile ' if v else '')+('restrict ' if r else '')
def spell(b,qs,name=''):
    s=q(*qs[0])+b
    for x in qs[1:]: s+=' *'+(q(*x).rstrip())
    return s+(' '+name if name else '')
def rq(): 
    r=R.random(); return (0,0) if r<.45 else (1,0) if r<.7 else (0,1) if r<.92 else (1,1)
def rtype(maxd=3):
    d=R.choice([1,1,1,2,2,3][:6 if maxd>=3 else 5]); d+=R.randint(0,DEEP) if DEEP else 0; b=R.choice(BASES)
    if b=='void' and d==0: d=1
    return b,[rq()+((1 if k and R.random()<.4 else 0),) for k in range(d+1)]
def near(b,qs):
    out={}
    def add(b2,q2):
        q2=q2[:-1]+[(0,0)]; out[spell(b2,q2)]=1
    add(b,qs)
    for i in range(len(qs)-1):
        for k in range(3 if i else 2):
            x=list(qs[i])+[0]*(3-len(qs[i])); x[k]^=1; add(b,qs[:i]+[tuple(x)]+qs[i+1:])
    for b2 in {'char':['signed char','unsigned char'],'signed char':['char'],'long':['long long','signed char'],'long long':['long'],'int':['unsigned int']}.get(b,[]): add(b2,qs)
    return list(out)
decl=[];fn=[];main=[]
def check(tag,expr,b,qs,sink=main):
    for t in near(b,qs): sink.append('    printf("%%s %%d\\n", "%s | %s | %s", _Generic((%s), %s: 1, default: 0));'%(tag,spell(b,qs),t,expr,t))
print('#include <stdio.h>\nstruct S { int a; };\n')
CT=['global','static','extern','tentinit','local','localstatic','param','kr','member','memberp','typedef','ltypedef','tdptr','array','array2','larray','typeof','typeofT','cast','call','callp','addr','laddr','maddr','deref','index','cond','condl','comma','plus','constmember','volmember','complit','autot','stmt','paramarr','aliasq','memarr','anon','bitw','multi','lmulti','fnptrm','sizeofty','ptrarr','typeofarr','forinit','globalparen','lparen','volst','protodup','fntd']
for i in range(n):
    b,qs=rtype(); c=CT[i%len(CT)]; x='x%d'%i
    nt=qs[:-1]+[(0,0)]
    if c=='global': decl.append(spell(b,qs[:-1]+[(0,qs[-1][1])],x)+';'); check(c,x,b,qs)
    elif c=='static': decl.append('static '+spell(b,qs,x)+' = 0;'); check(c,x,b,qs)
    elif c=='extern': decl.append('extern '+spell(b,qs,x)+';\n'+spell(b,qs,x)+' = 0;'); check(c,x,b,qs)
    elif c=='tentinit': decl.append(spell(b,qs,x)+' = 0;'); check(c,x,b,qs)
    elif c=='globalparen': decl.append(spell(b,qs)+' (%s) = 0;'%x); check(c,x,b,qs)
    elif c=='multi': 
        decl.append(q(*qs[0])+b+' *y%d = 0, '%i+''.join('*'+q(*z) for z in qs[1:])+x+' = 0, *z%d;'%i)
        check(c,x,b,qs); check(c+'y','y%d'%i,b,[qs[0],(0,0)]); check(c+'z','z%d'%i,b,[qs[0],(0,0)])
    elif c in('param','kr','paramarr','stmt','autot','local','localstatic','larray','ltypedef','complit','lmulti','forinit','lparen','laddr','protodup'):
        body=[]
        if c=='param': h='static void f%d(int a, %s, int b)\n{'%(i,spell(b,qs,x)); call='f%d(0, 0, 0);'%i; check(c,x,b,qs,body); check(c+'&','&'+x,b,qs+[(0,0)],body)
        elif c=='protodup': 
            decl.append('void f%d(int, %s);'%(i,spell(b,qs,'zz'))); h='void f%d(int a, %s)\n{'%(i,spell(b,qs,x)); call='f%d(0, 0);'%i; check(c,x,b,qs,body)
        elif c=='kr': h='static void f%d(a, %s) int a; %s;\n{'%(i,x,spell(b,qs,x)); call='f%d(0, 0);'%i; check(c,x,b,qs,body)
        elif c=='paramarr':
            if b=='void' and len(qs)==2: b='int'
            h='static void f%d(%s[4])\n{'%(i,spell(b,qs[:-1],x)); call='f%d(0);'%i; check(c,x,b,nt,body)
        else:
            h='static void f%d(void)\n{'%i; call='f%d();'%i
            if c=='local': body.append('    '+spell(b,qs,x)+' = 0; (void)%s;'%x); check(c,x,b,qs,body)
            elif c=='lparen': body.append('    '+spell(b,qs)+' (%s) = 0; (void)%s;'%(x,x)); check(c,x,b,qs,body)
            elif c=='laddr': body.append('    '+spell(b,qs,x)+' = 0; (void)%s;'%x); check(c,'&'+x,b,qs+[(0,0)],body)
            elif c=='forinit': body.append('    for ('+spell(b,qs,x)+' = 0;; ) {'); check(c,x,b,qs,body); body.append('    break; }')
            elif c=='lmulti': body.append('    '+q(*qs[0])+b+' *y = 0, '+''.join('*'+q(*z) for z in qs[1:])+x+' = 0; (void)y; (void)%s;'%x); check(c,x,b,qs,body); check(c+'y','y',b,[qs[0],(0,0)],body)
            elif c=='localstatic': body.append('    static '+spell(b,qs,x)+';'); check(c,x,b,qs,body)
            elif c=='larray': body.append('    '+spell(b,[(z) for z in qs],x)+'[3] = {0}; (void)%s;'%x); check(c,x,b,qs+[(0,0)],body); check(c+'[]',x+'[1]',b,qs,body)
            elif c=='ltypedef': body.append('    typedef '+spell(b,qs,'T')+'; T v = 0; T* p = 0; (void)v; (void)p;'); check(c,'v',b,qs,body); check(c+'p','p',b,qs+[(0,0)],body)
            elif c=='complit': check(c,'(%s){0}'%spell(b,nt),b,nt,body)
            elif c=='autot': body.append('    '+spell(b,nt,'a')+' = 0; __auto_type b = a; __auto_type d = &a; (void)b; (void)d;'); check(c,'b',b,nt,body); check(c+'&','d',b,nt+[(0,0)],body)
            elif c=='stmt': check(c,'({ %s = 0; t; })'%spell(b,nt,'t'),b,nt,body) if 0 else check(c,'*&(%s){0}'%spell(b,nt),b,nt,body)
        fn.append(h+'\n'+'\n'.join(body)+'\n}'); main.append('    '+call)
    elif c in('member','memberp','maddr','constmember','volmember','memarr','anon','ptrarr','volst'):
        if c=='anon': decl.append('struct M%d { struct { int k; %s; }; };\nstatic struct M%d %s;'%(i,spell(b,qs,'m'),i,x))
        elif c=='memarr': decl.append('struct M%d { int k; %s[2]; };\nstatic struct M%d %s;'%(i,spell(b,qs,'m'),i,x))
        else: decl.append('struct M%d { int k; %s; };\nstatic struct M%d %s, *p%d = &%s;'%(i,spell(b,qs,'m'),i,x,i,x))
        if c in('member','anon'): check(c,x+'.m',b,qs)
        elif c=='memarr': check(c,x+'.m',b,qs+[(0,0)])
        elif c=='memberp': check(c,'p%d->m'%i,b,qs)
        elif c=='maddr': check(c,'&p%d->m'%i,b,qs+[(0,0)])
        elif c=='constmember': check(c,'&((const struct M%d *)p%d)->m'%(i,i),b,qs[:-1]+[(1,)+tuple(qs[-1][1:])]+[(0,0)])
        elif c=='volmember': check(c,'&((volatile struct M%d *)p%d)->m'%(i,i),b,qs[:-1]+[(qs[-1][0],1)+tuple(qs[-1][2:])]+[(0,0)])
        elif c=='ptrarr': check(c,'&(&%s)[0].m'%x,b,qs+[(0,0)])
        elif c=='volst': decl.append('volatile struct M%d w%d;'%(i,i)); check(c,'&w%d.m'%i,b,qs[:-1]+[(qs[-1][0],1)+tuple(qs[-1][2:])]+[(0,0)])
    elif c=='typedef': decl.append('typedef '+spell(b,qs,'T%d'%i)+';\nstatic T%d %s;'%(i,x)); check(c,x,b,qs)
    elif c=='tdptr': 
        k=R.randrange(len(qs)-1) if len(qs)>2 else 0
        decl.append('typedef '+spell(b,qs[:k+1],'T%d'%i)+';\nstatic '+spell('T%d'%i,[(0,0)]+qs[k+1:],x)+';'); check(c,x,b,qs)
    elif c=='aliasq':
        k=0
        decl.append('typedef '+spell(b,[(0,0)],'T%d'%i)+';\nstatic '+spell('T%d'%i,qs,x)+';'); check(c,x,b,qs)
    elif c=='array': decl.append('static '+spell(b,qs,x)+'[3];'); check(c,x,b,qs+[(0,0)]); check(c+'[]',x+'[1]',b,qs)
    elif c=='array2': decl.append('static '+spell(b,qs,x)+'[3][2];'); check(c,x+'[1]',b,qs+[(0,0)]); check(c+'&','&'+x+'[1][0]',b,qs+[(0,0)])
    elif c=='typeof': decl.append('static '+spell(b,qs,'y%d'%i)+';\nstatic __typeof__(y%d) %s;\nstatic __typeof__(&y%d) z%d;'%(i,x,i,i)); check(c,x,b,qs); check(c+'&','z%d'%i,b,qs+[(0,0)])
    elif c=='typeofT': decl.append('static __typeof__(%s) %s;'%(spell(b,qs),x)); check(c,x,b,qs)
    elif c=='typeofarr': decl.append('static __typeof__(%s[2]) %s;'%(spell(b,qs),x)); check(c,x,b,qs+[(0,0)])
    elif c=='cast': check(c,'(%s)0'%spell(b,qs),b,qs)
    elif c in('call','callp','fnptrm','fntd'):
        decl.append('static '+spell(b,nt,'g%d'%i)+'(void) { return 0; }')
        if c=='call': check(c,'g%d()'%i,b,nt)
        elif c=='callp': decl.append('static '+spell(b,nt)+' (*%s)(void) = g%d;'%(x,i)); check(c,x+'()',b,nt); check(c+'*','(*%s)()'%x,b,nt)
        elif c=='fntd': decl.append('typedef '+spell(b,nt,'F%d'%i)+'(void); static F%d *%s = g%d;'%(i,x,i)); check(c,x+'()',b,nt)
        else: decl.append('struct M%d { %s (*f)(void); };\nstatic struct M%d %s;'%(i,spell(b,nt),i,x)); check(c,x+'.f()',b,nt)
    elif c=='sizeofty': decl.append('static '+spell(b,qs,x)+'[2];'); check(c,'*'+x,b,qs); check(c+'&','&*'+x,b,qs+[(0,0)])
    else:
        decl.append('static '+spell(b,qs,x)+';')
        if c=='addr': check(c,'&'+x,b,qs+[(0,0)])
        elif c=='deref': check(c,'&*&'+x,b,qs+[(0,0)]); check(c+'*','*&'+x,b,qs)
        elif c=='index': check(c,'(&%s)[0]'%x,b,qs); check(c+'&','&(&%s)[0]'%x,b,qs+[(0,0)])
        elif c=='cond':
            q0=(rq()); b2=b; o=[q0]+[ (qs[-1]) ] if len(qs)==2 else qs
            decl.append('static '+spell(b2,o,'y%d'%i)+';'); m=[(qs[0][0]|o[0][0],qs[0][1]|o[0][1])]+qs[1:] if len(qs)==2 else qs
            check(c,'1 ? %s : y%d'%(x,i),b,m)
        elif c=='condl': 
            qs=[t[:2] for t in qs]; decl[-1]='static '+spell(b,qs,x)+';'; nt=qs[:-1]+[(0,0)]; q0=rq(); decl.append('static %svoid *y%d;'%(q(*q0),i)); m=[(qs[-2][0]|q0[0],qs[-2][1]|q0[1]),(0,0)]
            check(c,'1 ? %s : y%d'%(x,i),'void',m); check(c+'0','1 ? %s : 0'%x,b,nt); check(c+'v','1 ? (void*)0 : %s'%x,b,nt)
        elif c=='comma': check(c,'(void)0, '+x,b,qs)
        elif c=='plus': 
            if b=='void' and len(qs)==2: check(c,x,b,qs)
            else: check(c,x+' + 1',b,nt); check(c+'i','1 + '+x,b,nt)
        elif c=='bitw': check(c,'(%s)'%x,b,qs)
print('\n'.join(decl)); print('\n'.join(fn)); print('int main(void)\n{'); print('\n'.join(main)); print('    return 0;\n}')
