import random,sys,subprocess as sp,os
seed=int(sys.argv[1]); w=sys.argv[2]; D=sys.argv[3].rstrip('/'); R=random.Random(seed); os.makedirs(w,exist_ok=True)
AVX=R.random()<.3
B=[('char',1),('signed char',1),('short',2),('int',4),('long',8),('float',4),('double',8),('void*',8),('float _Complex',8),('double _Complex',16),('long double',16),('__int128',16),('_Bool',1),('V4',4),('V8',8),('V8f',8),('V16',16),('V16f',16)]
if AVX: B+=[('V32',32),('V32f',32),('V32',32)]
types=[];n=0;src=[]
def scal(room):
    c=[b for b in B if b[1]<=room]; return R.choice(c) if c else None
def mk(room,depth):
    global n
    fs=[];left=room
    for i in range(R.choice([1,1,2,2,3,4])):
        if left<=0: break
        k=R.random()
        if k<.25 and depth<5:
            t,s=mk(R.randint(1,left),depth+1); 
        else:
            x=scal(left)
            if not x: break
            t,s=x
        if k>.93 and t in('char','short','int','long'): fs.append(f'{t} b{i}:{R.randint(1,s*8)};'); left-=s; continue
        if .80<k<.88:
            c=R.choice([0,1,1,2,3]); 
            if s*c<=left: fs.append(f'{t} m{i}[{c}];'); left-=s*c; continue
        if .88<k<.90 and t in('int','long','float','char'): t='_Atomic '+t
        at=R.choice(['']*12+[' __attribute__((packed))',' __attribute__((aligned(8)))',' __attribute__((aligned(2)))'])
        fs.append(f'{t} m{i}{at};'); left-=s
    if not fs: fs=['char m0;']; 
    n+=1; nm=f'T{n}'; kind='union' if R.random()<.15 else 'struct'
    at=R.choice(['','','__attribute__((packed)) ','__attribute__((packed)) ','__attribute__((packed,aligned(4))) '])
    src.append(f'{kind} {at}{nm} {{ '+' '.join(fs)+' };'); t=f'{kind} {nm}'
    if R.random()<.05:
        for _ in range(R.choice([1,30,33,40,70])):
            n+=1; src.append(f'struct T{n} {{ {t} a; }};'); t=f'struct T{n}'
    return t,room-left
def top():
    room=R.choice([8,12,16,16,16,16,20]) if not AVX or R.random()<.4 else 32
    return mk(room,0)[0]
F=[]
for k in range(16):
    F.append((k,top(),R.choice(['0','1','2']),R.random()<.25))
H='''typedef int V4 __attribute__((vector_size(4)));typedef int V8 __attribute__((vector_size(8)));typedef float V8f __attribute__((vector_size(8)));
typedef int V16 __attribute__((vector_size(16)));typedef float V16f __attribute__((vector_size(16)));typedef int V32 __attribute__((vector_size(32)));typedef float V32f __attribute__((vector_size(32)));
int printf(const char*,...);void*memset(void*,int,unsigned long);void*memcpy(void*,const void*,unsigned long);
'''+'\n'.join(src)+'\n'
def proto(k,t,pre,va):
    p={'0':'','1':'int a0, double a1, ','2':'long a0, long a1, long a2, long a3, long a4, '}[pre]
    return p
A={'0':'','1':'3, 4.5, ','2':'1, 2, 3, 4, 5, '}
callee=H;caller=H+'void fill(void*p,unsigned n,int s){unsigned char*q=p;for(unsigned i=0;i<n;i++)q[i]=(unsigned char)(s+i*7+1);}\nunsigned sum(const void*p,unsigned n){const unsigned char*q=p;unsigned h=n;for(unsigned i=0;i<n;i++)h=h*31+q[i];return h;}\n'
callee+='extern unsigned sum(const void*,unsigned);extern int obs(int,unsigned,int,double);\n'
main='int obs(int k,unsigned h,int t,double d){return printf("%d a %u %d %g\\n",k,h,t,d);}\n'
body='';mask=H
for k,t,pre,va in F:
    # padding: clear through a byte copy that only compares member bytes -> compare after storing into zeroed object via all-bytes fill
    p=proto(k,t,pre,va)
    if va:
        sig=f'{t} f{k}({p}int n, ...)'
        callee+=f'{sig}{{__builtin_va_list l;__builtin_va_start(l,n);{t} s=__builtin_va_arg(l,{t});int tail=__builtin_va_arg(l,int);double d=__builtin_va_arg(l,double);__builtin_va_end(l);obs({k},sizeof s,tail,d);return s;}}\n'
        call=f'f{k}({A[pre]}1, x, 77, 8.25)'
    else:
        sig=f'{t} f{k}({p}{t} s, int tail, double d)'
        callee+=f'{sig}{{obs({k},sizeof s,tail,d);return s;}}\n'
        call=f'f{k}({A[pre]}x, 77, 8.25)'
    main+=f'{sig};\n'
    mm=f'mask{k}'
    body+=f'{{static {t} x,y,z,m;fill(&x,sizeof x,{k});z=x;y={call};mask{k}(&m);show({k},&z,&y,&m,sizeof x);}}\n';main+=f'void mask{k}(void*);\n';mask+=f'void mask{k}(void*p){{{t}*q=p;memset(q,255,sizeof*q);__builtin_clear_padding(q);}}\n'
main+='void show(int k,const void*a,const void*b,const void*c,unsigned n){const unsigned char*p=a,*q=b,*m=c;printf("%d r ",k);for(unsigned i=0;i<n;i++)printf("%c",!((p[i]^q[i])&m[i])?\'=\':\'.\');printf("\\n");}\n'
caller+=main+'int main(void){\n'+body+'return 0;}\n'
open(f'{w}/callee.c','w').write(callee);open(f'{w}/caller.c','w').write(caller)
open(f'{w}/mask.c','w').write(mask)
r=sp.run(['gcc','-w','-Wno-psabi','-c',f'{w}/mask.c','-o',f'{w}/mask.o']+(['-mavx2'] if AVX else []),capture_output=True,text=True)
if r.returncode: print('mask',r.stderr[:300]); sys.exit()
fl=['-mavx2'] if AVX else []
CC={'c':['clang','-O1','-w'],'g':['gcc','-O1','-w','-Wno-psabi'],'b':[D+'/buster-cc','-w'],'o':[D+'/buster-opt','-O2','-w']}
bad=[]
if AVX: del CC['b']
for c,cmd in CC.items():
    for f in('caller','callee'):
        r=sp.run(cmd+(fl)+['-std=gnu17','-c',f'{w}/{f}.c','-o',f'{w}/{f}.{c}.o'],capture_output=True,text=True)
        if r.returncode: bad.append((c,f,r.stderr[:160]))
if bad: print('refused',seed,bad[0]); sys.exit()
def run(a,b):
    r=sp.run(['clang','-lm',f'{w}/caller.{a}.o',f'{w}/callee.{b}.o',f'{w}/mask.o','-o',f'{w}/x'],capture_output=True,text=True)
    if r.returncode: return ['link']
    r=sp.run([f'{w}/x'],capture_output=True,text=True); return r.stdout.split('\n')+[str(r.returncode)]
def per(o):
    d={}
    for l in o:
        s=l.split(' ',2)
        if len(s)==3:d.setdefault(int(s[0]),[]).append(l)
    return d
ref=per(run('c','c')); X={p:per(run(*p)) for p in('cg','gc','gg','cb','bc','co','oc','bb','bo','ob','oo') if not(AVX and 'b' in p)}
def eq(x,y,k): # padding bytes ('.') are free only where the reference has them too
    return x.get(k)==y.get(k)
tot=sum(1 for k,*_ in F if all(eq(ref,X[p],k) for p in('cg','gc','gg')))
wr={p:[k for k,*_ in F if all(eq(ref,X[q],k) for q in('cg','gc','gg')) and not eq(ref,X[p],k)] for p in('cb','bc','co','oc','bb','bo','ob','oo') if p in X}
print('ok',seed,'agreed',tot,'of',len(F),{p:v for p,v in wr.items() if v} or '', 'avx' if AVX else '')
