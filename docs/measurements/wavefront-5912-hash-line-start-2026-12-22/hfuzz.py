# random programs with '#' and '%:' after blanks, comments, splices, CR LF and tokens, against clang and gcc
import random, subprocess, sys, os, time, collections, struct
from concurrent.futures import ThreadPoolExecutor
S=os.path.dirname(os.path.abspath(__file__)); src=open(S+'/matrix.py').read().split('def sym')[1].split('def run')[0]; ns={'struct':struct}; exec('def sym'+src,ns); sym=ns['sym']
HEAD,BASE,seed,N=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]); W=f'{S}/hf{seed}'; os.makedirs(W,exist_ok=True); R=random.Random(seed)
def gap(n=3):
    return ''.join(R.choice([' ','\t','  ','/**/','/* c */','/* a\n b */','/* # */','/*"*/',"/*'*/",'\\\n','\\\n','\\\n ','\f','\v','/* \\\n */','/*\n#define Z 9\n*/']) for _ in range(R.choice([0,0,1,1,2,n])))
def hsh(): return R.choice(['#','#','#','%:'])
def pad(): return ''.join(R.choice(['x','y ',' ','/**/']) for _ in range(R.randrange(0,70))) if R.random()<.3 else ''
def direct(i):
    k=R.randrange(5); h=gap()+hsh()+gap(1)
    if k==0: return f'{h}define M{i} {R.randrange(9)}\nint m{i} = M{i};\n'
    if k==1: return f'{h}if {R.randrange(2)}\nint c{i} = 1;\n{gap()}{hsh()}else\nint c{i} = 2;\n{gap()}{hsh()}endif\n'
    if k==2: return f'{h}undef Q\n'
    if k==3: return f'{h}\nint n{i};\n'
    return f'{h}ifdef NOPE\nint "\' u{i}\n{gap()}{hsh()}endif\n'
ARG=['#','##','%:','%:%:','a','(b)','# c','a # b','a ## b','#1','+','"#"',"'#'",'# define','%:define','##define X']
def arg(): return gap(1).join(R.choice(ARG) for _ in range(R.randrange(1,4)))
def item(i):
    k=R.randrange(12)
    if k<5: return direct(i)
    if k<8: return f'const char s{i}[] = {R.choice(["T","X","V"])}({gap(1).replace(chr(10)+"#define Z 9"+chr(10)," ")}{arg()}{gap(1).replace(chr(10)+"#define Z 9"+chr(10)," ")});\n'
    if k<10: return f'int d{i} = {R.choice(["D(%s)","I(D)(%s)","D(I(%s))","D((%s))"])%arg()};\n'
    if k==10: return f'int e{i} = {i};{gap()}{hsh()}{R.choice(["define E 1","if 0","endif",""," 5"])}\n'
    return f'#define B{i} {R.choice(["#","# ## #","a # b","%:"])}\n' + R.choice([f'const char b{i}[] = X(B{i});\n',f'int b{i} = D(B{i});\n',f'int b{i} = B{i};\n','','' ])
PRE='#define T(x) #x\n#define X(x) T(x)\n#define V(...) #__VA_ARGS__\n#define D(x) 1\n#define I(x) x\n'
def prog():
    t=PRE+''.join(item(i) for i in range(R.randrange(1,5)))+'int end = 7;\n'
    if R.random()<.15: t=t.replace('\n','\r\n')
    if R.random()<.05: t=t.rstrip('\r\n')
    return t
def syms(o):
    d=open(o,'rb').read(); off=struct.unpack_from('<Q',d,40)[0]; n=struct.unpack_from('<H',d,60)[0]; sh=[struct.unpack_from('<IIQQQQIIQQ',d,off+64*i) for i in range(n)]; r={}
    for h in sh:
        if h[1]==2:
            st=sh[h[6]]
            for q in range(h[4],h[4]+h[5],24):
                nm,info,oth,shn,val,sz=struct.unpack_from('<IBBHQQ',d,q); e=d.index(b'\0',st[4]+nm); name=d[st[4]+nm:e].decode()
                if name and (info&15) in (0,1) and 0<shn<0xff00 and not name.startswith('.'): t=sh[shn]; r[name]=bytes(sz) if t[1]==8 else d[t[4]+val:t[4]+val+sz]
                elif name and shn==0xfff2: r[name]=bytes(sz)
    return r
CC={'clang':['clang','-w','-std=c17','-fno-common','-c'],'gcc':['gcc','-w','-std=c17','-fno-common','-c'],'head':[HEAD,'-w','-std=c17','-c'],'base':[BASE,'-w','-std=c17','-c']}
def one(i):
    f=f'{W}/{i}.c'; open(f,'w',newline='').write(P[i]); r={}
    for w,c in CC.items():
        o=f'{W}/{i}.{w}.o'
        q=subprocess.run(c+[f,'-o',o],capture_output=True,timeout=20); r[w]=('ok',syms(o)) if q.returncode==0 else ('no' if q.returncode==1 else 'crash',q.stderr.decode('utf8','replace')[-150:])
    return r
P=[prog() for _ in range(N)]; t0=time.time()
with ThreadPoolExecutor(4) as ex: res=list(ex.map(one,range(N)))
c=collections.Counter(); shown=0; key=lambda v:(v[0],v[1] if v[0]=='ok' else ''); sp=lambda v:(v[0],{a:b.replace(b' ',b'') for a,b in v[1].items()} if v[0]=='ok' else '')
for i,r in enumerate(res):
    a,b,h,m=(r[x] for x in ('clang','gcc','head','base')); c['clang ok']+=a[0]=='ok'; c['head ok']+=h[0]=='ok'; c['base ok']+=m[0]=='ok'
    if key(a)!=key(b): c['oracles differ']+=1; continue
    c['base wrong']+=key(m)!=key(a)
    if key(h)!=key(a):
        only=sp(h)==sp(a); c['head wrong, spaces only' if only else 'head wrong']+=1
        if key(m)==key(a): c['REGRESSION']+=1
        if (key(m)==key(a) if len(sys.argv)>5 else not only) and shown<8: shown+=1; print(repr(P[i]),'\n  head',h,'\n  clang',a,'\n')
print(dict(c),f'{time.time()-t0:.0f}s')
