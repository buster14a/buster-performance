# fz.py SEED COUNT DRIVER [ARGS]: static initializers that read random const objects, against clang.
import random,subprocess,sys,os,re,tempfile,shutil
seed,count,drv=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3:]
R=random.Random(seed); D=tempfile.mkdtemp(prefix='fz'); 
INTS=['signed char','unsigned char','short','unsigned short','int','unsigned','long','unsigned long','_Bool','char']
class T: pass
def scalar():
    t=T(); t.k='s'; t.n=R.choice(INTS+['int','int','float','double','long double','__int128']); return t
def arr(e):
    t=T(); t.k='a'; t.e=e; t.c=R.randint(1,3); return t
sid=[0]; decls=[]
def struct(d,union=False):
    t=T(); t.k='u' if union else 'r'; sid[0]+=1; t.tag=('U' if union else 'S')+str(sid[0]); t.m=[]
    for i in range(R.randint(1,4)):
        if not union and R.random()<.2:
            m=T(); m.k='b'; m.n=R.choice(['int','unsigned','long','unsigned long']); m.w=R.randint(1,31); t.m.append(('m%d'%i,m))
        else: t.m.append(('m%d'%i,typ(d-1)))
    decls.append('%s %s { %s };'%('union' if union else 'struct',t.tag,' '.join(decl(m,n)+(':%d'%m.w if m.k=='b' else '')+';' for n,m in t.m)))
    return t
def typ(d):
    r=R.random()
    if d<=0 or r<.45: return scalar()
    if r<.7: return arr(typ(d-1))
    return struct(d,r>.8)
def base(t):
    while t.k=='a': t=t.e
    return t.n if t.k in 'sb' else ('struct ' if t.k=='r' else 'union ')+t.tag
def decl(t,n):
    dims=''
    while t.k=='a': dims+='[%d]'%t.c; t=t.e
    return '%s %s%s'%(base(t),n,dims)
def lit(t):
    if t.n in('float','double','long double'): return R.choice(['0.5','-1.25','3','1e3','0','7.75'])
    return str(R.choice([0,1,-1,2,5,7,100,-100,127,128,255,300,-32769,70000,2147483647]))
def init(t):
    if t.k in 'sb': return lit(t)
    if t.k=='a':
        if R.random()<.15: return '{ [%d] = %s }'%(R.randrange(t.c),init(t.e))
        return '{ '+', '.join(init(t.e) for _ in range(R.randint(1,t.c)))+' }'
    if t.k=='u':
        n,m=R.choice(t.m) if R.random()<.5 else t.m[0]
        return '{ .%s = %s }'%(n,init(m)) if n!=t.m[0][0] or R.random()<.3 else '{ %s }'%init(m)
    ms=t.m[:R.randint(1,len(t.m))]
    if R.random()<.35: ms=ms[:]; R.shuffle(ms); q=R.randrange(len(ms)); return "{ "+", ".join([".%s = %s"%(n,init(m)) for n,m in ms[:q+1]]+[init(m) for n,m in t.m[[n for n,_ in t.m].index(ms[q][0])+1:][:1]])+" }" if R.random()<.5 else '{ '+', '.join('.%s = %s'%(n,init(m)) for n,m in ms)+' }'
    return '{ '+', '.join(init(m) for n,m in ms)+' }'
objs=[] # name,type,const
def path(n,t,stop=.12):
    # a random subobject: text and its type
    x=n
    while t.k in 'aru' and R.random()>stop:
        if t.k=='a':
            i=R.randrange(t.c) if R.random()<.93 else t.c
            x={0:'%s[%d]'%(x,i),1:'(*(%s + %d))'%(x,i),2:'%d[%s]'%(i,x)}[R.choice([0,0,0,1,2])] ; t=t.e
        else:
            nm,m=R.choice(t.m); x='(&%s)->%s'%(x,nm) if R.random()<.15 else '%s.%s'%(x,nm); t=m
    return x,t
def leaf(names):
    n,t=R.choice(names)
    x,t=path(n,t,0)
    if t.k=='s' and R.random()<.2: x=R.choice(['*&%s','*(&%s + 0)','(%s)','*(&%s + 1 - 1)','(0, %s)','(1 ? %s : 0)','__extension__ %s','*(const %s*)&%%s'%t.n,'*(const unsigned*)&%s','*(const int*)(const void*)&%s','({ %s; })'])%x
    return x,t
def expr(names,d=2):
    if d==0 or R.random()<.35: return leaf(names)[0]
    a,b=expr(names,d-1),expr(names,d-1)
    r=R.random()
    if r<.5: return '(%s %s %s)'%(a,R.choice(['+','-','*','<','==','!=','>=']),b)
    if r<.6: return '((int)%s %s (int)%s)'%(a,R.choice(['&','|','^']),b)
    if r<.7: return '(%s ? %s : %s)'%(a,b,expr(names,d-1))
    if r<.8: return '(%s %s %s)'%(a,R.choice(['&&','||']),b)
    if r<.9: return '%s(%s)'%(R.choice(['-','!','+','~(int)']),a)
    return '(%s)%s'%(R.choice(['int','short','unsigned char','long','float','double','_Bool','unsigned']),a)
def ptr(names,made):
    # a const pointer at a scalar inside an object
    for _ in range(20):
        n,t=R.choice(names); x,t=path(n,t,0)
        if t.k=='s' and '[%d]'%99 not in x: break
    else: return None
    m='p%d'%len(made); 
    off=R.choice(['','','',' + 1',' + 0',' - 1'])
    return m,t,'const %s* const %s = &%s%s;'%(t.n,m,x,off)
SHOW='static void show(const void* p, int n) { for (int i = 0; i < n; i++) printf("%02x", ((const unsigned char*)p)[i]); printf("\\n"); }\n'
def run(c,o,comp):
    r=subprocess.run(comp+['-c',c,'-o',o],capture_output=True,text=True); return r.returncode==0,r.stderr
def group(g):
    # one program: some objects, many cases, half of them in a function
    global decls; decls=[]; objs=[]; glob=[]; 
    for i in range(R.randint(2,4)):
        t=typ(3); objs.append(('g%d'%i,t)); 
        glob.append('%sconst %s = %s;'%(R.choice(['','static ']),decl(t,'g%d'%i),init(t)))
    ptrs=[]; pn=[]
    for i in range(3):
        p=ptr(objs,ptrs)
        if p: ptrs.append(p[2]); pn.append((p[0],p[1]))
    lo=[]; loc=[]
    for i in range(R.randint(1,3)):
        t=typ(2); lo.append(('l%d'%i,t)); loc.append('const %s = %s;'%(decl(t,'l%d'%i),init(t)))
    if R.random()<.7: loc.append('const int l9 = %s;'%expr(objs+lo,1)); 
    cases=[]
    for i in range(24):
        inner=i%2==1; names=objs+(lo if inner else [])
        r=R.random()
        if r<.2:
            n,t=R.choice(names); x,t=path(n,t,.5)
            if t.k in 'ru': cases.append((inner,'%s = %s'%(decl(t,'c%d'%i),R.choice(['%s','(%s)','*&%s','(1 ? %s : %s)','(0, %s)']).replace('%s',x)))); continue
            if t.k=='b': continue
        if r<.35 and pn:
            m,t=R.choice(pn); e=R.choice(['*%s','%s[0]','*(%s + 1)','%s[-1]','*(%s + 0)'])%m
            cases.append((inner,'%s c%d = %s'%(t.n,i,e))); continue
        if r<.42 and pn:
            a=R.choice(pn); cases.append((inner,'long c%d = %s'%(i,R.choice(['%s - %s','%s == %s','%s != 0','%s < %s + 1']).replace('%s',a[0])))); continue
        if inner and r<.5 and any('l9' in x for x in loc): cases.append((inner,'int c%d = l9 + 1'%i)); continue
        cases.append((inner,'%s c%d = %s'%(R.choice(['int','long','double','unsigned char','_Bool','float','long double']),i,expr(names))))
    def text(cs):
        s='int printf(const char*, ...);\n'+SHOW+'\n'.join(decls+glob+ptrs)+'\n'
        for inn,c in cs:
            if not inn: s+='static %s;\n'%c
        s+='void shadow(void)\n{\n'+''.join('    %s\n'%l for l in loc)+'    {\n        enum E%d { g9 };\n'%g
        for l,t in lo[:1]: 
            if any(True for _ in [0]) and False: s+=''
        for inn,c in cs:
            if inn: s+='        static %s;\n'%c
        nm=lambda c: re.search(r'\bc\d+\b',c).group(0)
        for inn,c in cs:
            if inn: s+='        printf("%s "); show(&%s, sizeof %s == 16 && _Generic(%s, long double: 1, default: 0) ? 10 : (int)sizeof %s);\n'%((nm(c),)*5)
        s+='    }\n}\nint main(void)\n{\n'
        for inn,c in cs:
            if not inn: s+='    printf("%s "); show(&%s, sizeof %s == 16 && _Generic(%s, long double: 1, default: 0) ? 10 : (int)sizeof %s);\n'%((nm(c),)*5)
        return s+'    shadow();\n    return 0;\n}\n'
    f=D+'/g%d'%g
    def ok(comp,cs,ext):
        open(f+'.c','w').write(text(cs)); return run(f+'.c',f+ext,comp)
    CL=['clang','-std=gnu17','-w','-O0']
    good,_=ok(CL,[],'.co')
    if not good: return 0,0,0   # an object's own initializer is no constant for clang
    if not ok(drv,[],'.wo')[0]:
        print('== group',seed,g,'objects refused:',ok(drv,[],'.wo')[1][:200]); print(text([])); return 0,0,1
    yes=[];no=[]
    for c in cases: (yes if ok(CL,[c],'.co')[0] else no).append(c)
    bad=0
    fine=[]
    for c in yes:
        good,err=ok(drv,[c],'.wo')
        if good: fine.append(c)
        else: bad+=1; print('== refused',seed,g,c[1],'|',err.strip()[-150:]); keep(text([c]))
    for c in no:
        if ok(drv,[c],'.wo')[0]: bad+=1; print('== accepted',seed,g,c[1]); keep(text([c]))
    outs=[]
    for comp,ext in((CL,'.co'),(drv,'.wo')):
        ok(comp,fine,ext); r=subprocess.run(['clang','-no-pie',f+ext,'-o',f+ext+'x'],capture_output=True,text=True)
        outs.append(subprocess.run([f+ext+'x'],capture_output=True,text=True).stdout.split('\n'))
    if outs[0]!=outs[1]:
        for a,b in zip(*outs):
            if a!=b:
                bad+=1; n=a.split()[0] if a else '?'; c=[c for c in fine if re.search(r'\b%s\b'%n,c[1])]; print('== value',seed,g,c[0][1] if c else '?',a,b); keep(text(c[:1]) if c else text(fine))
    return len(yes),len(no),bad
kept=[0]
def keep(t):
    kept[0]+=1; open('./bad-%d-%d.c'%(seed,kept[0]),'w').write(t)
y=n=b=0
for g in range(count):
    a=group(g); y+=a[0]; n+=a[1]; b+=a[2]
print('seed',seed,'accepted by clang',y,'refused',n,'different',b)
shutil.rmtree(D)
