# fuzz.py OLD NEW SEED FILES: random file-scope declarations and uses; both compilers must agree on the object, the exit status and the messages.
import random,subprocess,sys,os
old,new,seed,files=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]); D=os.path.dirname(os.path.abspath(__file__))+'/w%d'%seed; os.makedirs(D,exist_ok=True)
R=random.Random(seed); FUNS=float(os.environ.get('FUNS','.25'))
MIX=[['void'],['char'],['signed','char'],['unsigned','char'],['short'],['short','int'],['signed','short'],['signed','short','int'],['unsigned','short'],['unsigned','short','int'],['int'],['signed'],['signed','int'],['unsigned'],['unsigned','int'],
 ['long'],['long','int'],['signed','long'],['signed','long','int'],['unsigned','long'],['unsigned','long','int'],['long','long'],['long','long','int'],['signed','long','long'],['unsigned','long','long'],['unsigned','long','long','int'],['float'],['double'],['long','double'],['_Bool']]
ATT=['__nothrow__','__nothrow__, __leaf__','__nonnull__ (1)','__nonnull__ (1, 2)','__const__','const','__pure__','__malloc__','__warn_unused_result__','visibility("hidden")','__visibility__("default")','visibility("protected")','visibility("internal")','weak','__weak__','used','unused','cold','__deprecated__','__format__ (__printf__, 1, 2)','always_inline','gnu_inline','aligned(16)','section("xx")','','noinline, noclone','nothrow, visibility("hidden"), leaf','no_such(1, "a", x)','always_inline, visibility("hidden")','visibility("hidden"), __always_inline__','__gnu_inline__, visibility("protected")','always_inline, unused']
def att(p):
    r=''
    while R.random()<p: r+=' __attribute__ ((%s))'%R.choice(ATT); p*=.4
    return r
OATT=['visibility("hidden")','__visibility__("hidden")','visibility("default")','visibility("protected")','weak','unused','aligned(16)','section("xx")','__deprecated__','used','']+(['mode(DI)','no_such(1)'] if R.random()<.05 else ['no_such(1)','unused'])
def obj(tds,tags,i):
    """an object, mostly extern, with lists anywhere in front of its name"""
    a=lambda q: ' __attribute__ ((%s))'%R.choice(OATT) if R.random()<q else ''
    w=[R.choice(tds)] if tds and R.random()<.4 else (['struct '+R.choice(tags)] if R.random()<.12 else [x for x in R.choice(MIX)])
    if w==['void']: w=['int']
    st=R.choice([['extern']]*7+[['static'],[],['extern','__extension__']]); q=[x for x,z in (('const',.25),('volatile',.08)) if R.random()<z]
    seq=st+q+w if R.random()<.7 else st+w+q
    k=R.randrange(len(seq)+1); t=a(.12)+' '+' '.join(seq[:1])+a(.3)+' '+' '.join(seq[1:])+a(.12)
    ptr=''
    while R.random()<.35: ptr+=R.choice(['*','*','*const ','*restrict ','* volatile '])
    n='o%d'%i
    return t+' '+ptr+n+R.choice(['']*9+['[3]','[]',', *P%d'%i,', (Q%d)'%i])+a(.08)+R.choice(['']*12+[' = 0'])+';',('O',n,'')
GEN='_Generic(%s, int: 1, unsigned: 2, long: 3, unsigned long: 4, char: 5, signed char: 6, unsigned char: 7, long long: 8, unsigned long long: 9, float: 10, double: 11, long double: 12, short: 13, unsigned short: 14, _Bool: 15, char *: 16, const char *: 17, int *: 18, const int *: 19, int **: 20, default: 21)'
def par(tds,tags,n):
    """one parameter: declaration, scalar?"""
    c=R.random(); w=[R.choice(tds)] if tds and c<.4 else (['struct '+R.choice(['s0','s2'])] if c<.5 else list(R.choice([x for x in MIX if x!=['void']])))
    if len(w)>1: R.shuffle(w)
    if R.random()<.25: w.insert(R.choice([0,0,len(w)]),'const')
    if R.random()<.04: w.insert(0,R.choice(['register','volatile']))
    ptr=''
    while R.random()<.4: ptr+=R.choice(['*','* ','*const ','*restrict ','* volatile '])
    if ptr and R.random()<.1: w=['void'] if not tds or w[0] not in tds else w
    t=R.random()
    if t<.03: return ' '.join(w)+' '+ptr+n+R.choice(['[]','[4]','[2][3]']),0
    if t<.05: return ' '.join(w)+' (*%s)(int)'%n,0
    if t<.06: return ' '.join(w)+' '+ptr,None
    return ' '.join(w)+' '+ptr+n,(not ptr and not w[-1].startswith('struct') and not (tds and any(x in tds for x in w)) and 'struct s0' not in w and 'struct s2' not in w)
def fun(tds,tags,i):
    """a definition with prototypes and calls around it"""
    plain=R.random()<.35
    if plain: tds=[]
    n='d%d'%i; ps=[(R.choice(['int a%d','int a%d','char *a%d','const char *a%d','long *a%d','struct s0 *a%d','int *const a%d','void *a%d'])%k,None) for k in range(R.choice([0,1,2,3,4,5,6,6,7,7,8]))] if plain else [par(tds,tags,('a%d'%k) if R.random()<.95 or not tds else R.choice(tds)) for k in range(R.choice([0,0,1,1,1,2,2,2,3,3,4,5,6,7,9]))]
    st=R.choice(['static ','static ','','','extern ','static inline ','inline ','const ','__extension__ ','static const ']); w=R.choice([['void'],['int'],['long'],['unsigned','char'],['char'],['double'],['_Bool'],['struct s2'],['short'],['unsigned']]+([[R.choice(tds)]] if tds else []))
    rp=R.choice(['','','','*','*','**']); head=st+' '.join(w)+' '+rp+(n if R.random()<.95 else '(%s)'%n)
    pl=', '.join(x for x,_ in ps) or R.choice(['void','void','']); va=ps and R.random()<.06; pl+=', ...' if va else ''
    ps=[(x,not '*' in x) if z is None and plain else (x,z) for x,z in ps]
    names=['a%d'%k for k,(x,z) in enumerate(ps) if ('a%d'%k) in x and z is not None]; e=' + '.join(['(int)sizeof(%s)'%x for x in names]+[(GEN%x) for x in names if R.random()<.5]+['(int)%s'%('a%d'%k) for k,(x,z) in enumerate(ps) if z]+['(int)(long)a%d'%k for k,(x,z) in enumerate(ps) if plain and '*' in x]) or '3'
    body='{ static int r%d; r%d = %s; '%(i,i,e)+('' if w==['void'] and not rp else ('return 0; ' if rp or w[0] in ('int','long','char','double','_Bool','short','unsigned') else ('' if w[0]=='struct s2' else ' ')))+'}'
    args=', '.join('0' if '*' in x and R.random()<.4 else ('(void *)%d'%R.randrange(9) if '*' in x else R.choice(['0','3','300','-1','70000L','2.5f','(char)200','7u',"'c'",'1 == 1','(short)-9','5000000000'])) for x,z in ps); scal=all(z or '*' in x for x,z in ps); call='void c%d_@(void) { (void)%s(%s); }'%(i,n,args) if scal else ''
    out=[]
    r=R.random()
    if r<.45: out.append(att(.2)+' '+st+(att(.12)+' ' if R.random()<.5 else '')+' '.join(w)+' '+rp+n+'('+pl+')'+att(.2)+';')
    elif r<.55: out.append(st+' '.join(w)+' '+rp+n+'();')
    elif r<.65: out.append(att(.2)+' static '+' '.join(w)+' '+rp+n+'('+pl+')'+att(.1)+';')
    if out and call and R.random()<.5: out.append(call.replace('@','0'))
    out.append(head+'('+pl+')'+R.choice(['','',' '])+body)
    if call and R.random()<.8: out.append(call.replace('@','1'))
    if R.random()<.1: out.append(out[0] if out[0].endswith(';') else ';')
    return out
def one(tds,tags,i):
    """a declaration: text, and a use"""
    if R.random()<.16: return obj(tds,tags,i)
    kind=R.random(); isT=kind<.35
    pre=att(.12)
    base=None
    c=R.random()
    if tds and c<.35: t=R.choice(tds); words=[t]
    elif c<.5: words=[R.choice(['struct ','union '])+R.choice(tags)]; words=['struct '+R.choice(tags)]
    else:
        words=list(R.choice(MIX)); R.shuffle(words)
    st=['typedef'] if isT else R.choice([['extern'],[],[],['static'],['extern'],['inline'],['static','inline'],['_Noreturn','extern'],['extern','inline']])
    q=[]
    if R.random()<.25: q.append('const')
    if R.random()<.05: q.append('volatile')
    if R.random()<.08: q.append('__extension__')
    if len(words)==1 or R.random()<.2:
        allw=st+q; R.shuffle(allw); seq=allw+words
        if R.random()<.15: seq=[w for w in seq if w!='const']+(['const'] if 'const' in seq else [])
    else: seq=st+q+words; R.shuffle(seq)
    if '__extension__' in seq and seq.index('__extension__')>0 and R.random()<.7: seq.remove('__extension__'); seq.insert(0,'__extension__')
    mid=att(.05)
    s=' '.join(seq)
    if mid and len(seq)>1: k=R.randrange(1,len(seq)+1); s=' '.join(seq[:k])+mid+' '+' '.join(seq[k:])
    ptr=''
    while R.random()<.3: ptr+=R.choice(['*','* ','*const ','*restrict ','* volatile '])
    n=('T%d' if isT else 'f%d')%i
    if isT:
        tail=R.choice(['']*8+['[3]','(int)',', *P%d'%i])
        return pre+' '+s+' '+ptr+n+tail+att(.08)+';', ('T',n,tail)
    nm='(%s)'%n if R.random()<.2 else n
    if R.random()<.18:
        w=R.choice([x for x in MIX if x!=['void']]) if not tds or R.random()<.6 else [R.choice(tds)]
        hd=R.choice(['static inline','inline static','static __inline__','static __inline','extern inline','inline','static','extern __inline__ __attribute__((__gnu_inline__))','static __inline__ __attribute__((__always_inline__, __nodebug__))','__extension__ static __inline__'])
        aa=R.choice(['','',' __attribute__((__always_inline__, __nodebug__, __target__("avx512f"), __min_vector_width__(512)))',' __attribute__((unused))',' __attribute__((always_inline))',' __attribute__((visibility("hidden")))',' __attribute__((used))',' __attribute__((gnu_inline))'])
        pp=R.choice(['void','int a','int a, char *b','double x, int a','']); bd=R.choice(['{ return 0; }','{ int z = 3; if (z) { return 0; } return 0; }','{ return "a}b"[0] ? 0 : 0; }'])
        return '%s%s%s %s%s %s(%s)%s %s'%(hd,aa if R.random()<.5 else '',' '+' '.join(w),aa if R.random()<.5 else '',R.choice(['','*'])*(R.random()<.3),n,pp,R.choice(['',' __attribute__((__nothrow__))'])*0,bd),('F',n,{'int a':'int','double x, int a':'int a, char *b'}.get(pp,pp))
    par=R.choice(['void','','int','int a, char *b','const char *fmt, ...','unsigned char, short, long long','double x','struct %s *p'%R.choice(tags),'int (*cb)(int), void *u','float, _Bool','char *restrict a, const void *restrict b, unsigned long n','int a[4]'] + (['%s z'%R.choice(tds)] if tds else []))
    return pre+' '+s+' '+ptr+nm+' ('+par+')'+R.choice(['','',' __asm__ ("ren%d")'%i])*(R.random()<.1)+att(.35)+';', ('F',n,par)
ARG={'void':'','':'1, 2.0f','int':"'a'",'int a, char *b':'3, 0','const char *fmt, ...':'"x", 1.5f, (char)2','unsigned char, short, long long':'300, 70000, -1','double x':'1','int (*cb)(int), void *u':'0, 0','float, _Bool':'2, 5','char *restrict a, const void *restrict b, unsigned long n':'0, 0, 7','int a[4]':'0'}
def src(broken):
    tags=['s%d'%i for i in range(4)]; L=['struct s0 { int a; char b; }; struct s1; struct s2 { long x[3]; };']; tds=[]; use=[]
    N=R.randrange(8,60); pushed=0
    for i in range(N):
        if R.random()<FUNS: L+=fun(tds,tags,i); continue
        t,u=one(tds,tags,i); L.append(t)
        if u[0]=='O':
            use.append('long uo%d(void) { return (long)&%s + sizeof(%s); }'%(i,u[1],u[1]))
            if R.random()<.5: use.append('int go%d(void) { return _Generic(&%s, int *: 1, const int *: 2, long *: 3, const char **: 4, char *const *: 5, unsigned char *: 6, signed char *: 7, char *: 8, long long *: 9, default: 16); }'%(i,u[1]))
            if R.random()<.3: use.append('void lo%d(void) { extern int zz%d; zz%d = 1; }'%(i,i,i))
        elif u[0]=='T':
            if u[2]=='' : tds.append(u[1])
            use.append('int uT%d(void) { return (int)sizeof(%s *) + (int)sizeof(char[1 + (sizeof(%s) > 4)]); }'%(i,u[1],u[1]) if u[2]!='(int)' else 'extern %s g%d;'%(u[1],i)); use.append('long vT%d(%s *p) { return p != 0 ? (long)(p + 1) : 0; }'%(i,u[1]))
            if R.random()<.5: use.append('%s *wT%d(%s *p, int k) { return p + k; }'%(u[1],i,u[1]))
            if R.random()<.5: use.append('int xT%d(%s *p) { return _Generic(*p, int: 1, unsigned: 2, long: 3, unsigned long: 4, char: 5, signed char: 6, unsigned char: 7, long long: 8, unsigned long long: 9, float: 10, double: 11, long double: 12, short: 13, unsigned short: 14, _Bool: 15, default: 16); }'%(i,u[1]))
        else:
            a=ARG.get(u[2],'0'); use.append('void uf%d(void) { (void)%s(%s); }'%(i,u[1],a))
            if R.random()<.4: use.append('int gf%d(void) { return _Generic(&%s, default: 1) + (int)sizeof(&%s); }'%(i,u[1],u[1]))
            if R.random()<.4: use.append('int hf%d(void) { return _Generic(%s(%s), int: 1, unsigned: 2, long: 3, unsigned long: 4, char: 5, signed char: 6, unsigned char: 7, long long: 8, unsigned long long: 9, float: 10, double: 11, long double: 12, char *: 13, const char *: 14, default: 16); }'%(i,u[1],a))
        if R.random()<.06: L.append(L[-1])
        if R.random()<.04: L.append('#pragma GCC visibility pop' if pushed and R.random()<.5 else ('#pragma GCC visibility push(hidden)' if R.random()<.7 else ';')); pushed+=L[-1].endswith(')'); pushed-=L[-1].endswith('pop')
    if broken:
        k=R.randrange(1,len(L)); w=L[k].split(' '); op=R.random(); j=R.randrange(len(w))
        if op<.4: del w[j]
        elif op<.7: w.insert(j,R.choice(['int','long','unsigned','char','(',')','*','typedef','x','struct','const','{','}',';','__attribute__','"s"','3']))
        else: w[j]=R.choice(['int','x','(',')','*','T1','unk_t'])
        L[k]=' '.join(w)
    else: R.shuffle(use)
    m=R.randrange(len(use)+1); return '\n'.join(L+['struct s1 { int q; };','struct s3 { short r[5]; };']+use)+'\n'
def run(b,f,o):
    try: os.unlink(o)
    except OSError: pass
    p=subprocess.run([b,'-O0','-c',f,'-o',o],capture_output=True,timeout=20); return p.returncode,p.stderr.replace(b.encode(),b'CC'),open(o,'rb').read() if os.path.exists(o) else b''
ok=bad=fail=0
for n in range(files):
    s=src(n%3==2); f=D+'/a.c'; open(f,'w').write(s); a=run(old,f,D+'/o.o'); b=run(new,f,D+'/o.o'); ok+=1; fail+=a[0]!=0
    if a!=b:
        bad+=1; g=D+'/diff%d.c'%n; open(g,'w').write(s)
        if bad<=3: print(g,a[0],b[0],a[1][-160:],b[1][-160:],len(a[2]),len(b[2]))
print('seed %d: %d files, %d refused by the old one, %d differ'%(seed,ok,fail,bad))
