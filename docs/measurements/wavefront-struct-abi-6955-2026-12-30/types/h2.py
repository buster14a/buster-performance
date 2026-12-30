import subprocess as sp,random,sys
T=[]
def add(d,t): T.append((d,t))
i=0
def n():
    global i; i+=1; return f'Q{i}'
base=[('struct %s{char a[%d];};',k) for k in(1,2,3,4,8,16)]
for f,k in base:
    b=n(); d=f%(b,k)
    for off in(0,1,2,3,4,8):
        for q in('__attribute__((packed)) ',''):
            w=n(); pre=f'char p[{off}];' if off else ''
            add(d+f'struct {q}{w}{{{pre}_Atomic struct {b} m;}};' ,f'struct {w}'); d=''
for e in('float _Complex','double _Complex','V8','V8f','V16','V16f','int','double','long double','struct F2'):
    for off in(0,1,4,8):
        w=n(); pre=f'char p[{off}];' if off else ''
        for q in('__attribute__((packed)) ',):
            add(f'struct {q}{w}{{{pre}_Atomic({e}) m;}};',f'struct {w}')
W=[]
import re
def ren(s,t):
    m={}
    f=lambda x:m.setdefault(x[0],n())
    s0=s.split('struct __attribute__')[0]
    return re.sub(r'Q\d+',f,s0),re.sub(r'Q\d+',f,t)
def wrap(t,k,arr=False):
    s=''
    for _ in range(k):
        w=n(); s+=f'struct {w}{{{t} a{"[1]" if arr else ""};}};'; t=f'struct {w}'
    return s,t
for v in('V32','V32f','V64','V64f'):
    z=v[1:3]
    for k in(1,31,32,33,70):
        for arr in(0,1):
            s,t=wrap(v,k,arr); W.append((s,t))
        s,t=wrap('float',k); w=n(); W.append((s+f'union {w}{{{t} f;{v} m;}};',f'union {w}'))
        s,t=wrap('int',k); w=n(); W.append((s+f'union {w}{{{t} f;{v} m;}};',f'union {w}'))
        s,t=wrap('float',k); w=n(); W.append((s+f'union {w}{{struct{{char c[4];{t} f;}} g;{v} m;}};',f'union {w}'))
        s,t=wrap('float',k); w=n(); W.append((s+f'union {w}{{struct{{float c;{t} f;}} g;{v} m;}};',f'union {w}'))
        s,t=wrap('float',k); w=n(); W.append((s+f'union {w}{{struct{{float c[3];{t} f;}} g;{v} m;}};',f'union {w}'))
    a=n(); W.append((f'struct {a}{{_Atomic({v}) m;}};',f'struct {a}'))
# repeated types across the threshold
def dag(leaf,lv,un):
    s=f'struct R0_{lv}_{un}_{abs(hash(leaf))%999}'
    return
for leaf in('float x;','int x;','char x;','float _Complex x;'):
  for lv in(3,7):
    p=n(); s=f'struct {p}{{{leaf}}};'; t=f'struct {p}'
    for _ in range(lv):
        w=n(); s+=f'union {w}{{{t} a;{t} b;{t} c;}};'; t=f'union {w}'
    w=n(); add(s+f'struct {w}{{{t} a;{t} b;}};',f'struct {w}')
    w=n(); add(f'struct __attribute__((packed)) {w}{{char c;{t} b;}};',f'struct {w}')
    for v in('V32f','V64f'):
        s2,t2=ren(s,t); w=n(); W.append((s2+f'union {w}{{{t2} a;struct{{{t2} q,r;}}b;{v} v;}};',f'union {w}'))
        s2,t2=ren(s,t); w=n(); W.append((s2+f'union {w}{{{t2} a;struct{{{t2} q,r,z;}}b;{v} v;}};',f'union {w}'))
H='typedef int V4 __attribute__((vector_size(4)));'+''.join(f'typedef {e} V{s}{c} __attribute__((vector_size({s})));' for s in(8,16,32,64) for e,c in(('int',''),('float','f')))+'struct F2{float a,b;};\n'
def run(L,cc,tag):
    calle=H+'int obs(int,unsigned,int,double);\n'; caller=calle+'int printf(const char*,...);int obs(int k,unsigned z,int t,double d){return printf("%d %u %d %g\\n",k,z,t,d);}\nvoid*memset(void*,int,unsigned long);\n'; m='int main(void){\n'
    for k,(d,t) in enumerate(L):
        calle+=d+f'\nvoid f{k}({t} s,int a,double b){{unsigned h=0;const unsigned char*q=(void*)&s;for(unsigned i=0;i<sizeof s;i++)h+=q[i]==9;obs({k},h>0||sizeof s==0,a,b);}}\n'
        caller+=d+f'\nvoid f{k}({t},int,double);\n'; m+=f'{{static {t} x;memset((void*)&x,9,sizeof x);f{k}(x,77,8.25);}}\n'
    open(f'{tag}e.c','w').write(calle); open(f'{tag}r.c','w').write(caller+m+'return 0;}\n')
    for c,cmd in cc.items():
        for f in'er':
            r=sp.run(cmd+['-std=gnu17','-c',f'{tag}{f}.c','-o',f'{tag}{f}.{c}.o'],capture_output=True,text=True)
            if r.returncode: print(tag,c,f,'REFUSED',r.stderr[:200]); 
    O={}
    for a in cc:
        for b in cc:
            sp.run(['clang',f'{tag}r.{a}.o',f'{tag}e.{b}.o','-lm','-o',f'{tag}x'],capture_output=True)
            O[a+b]=dict((l.split()[0],l) for l in sp.run([f'./{tag}x'],capture_output=True,text=True).stdout.split('\n') if l)
    ref=O['cc']; ag=[str(k) for k in range(len(L)) if ref.get(str(k))==O['cg'].get(str(k))==O['gc'].get(str(k))==O['gg'].get(str(k)) and str(k) in ref]
    print(tag,'types',len(L),'clang=gcc',len(ag))
    for p in O:
        if p in('cc','cg','gc','gg'): continue
        bad=[k for k in ag if O[p].get(k)!=ref[k]]; nb=[k for k in ref if k not in ag and O[p].get(k)!=ref[k]] if p in('cb','bc','co','oc') else []
        if bad or nb: print(' ',p,'wrong',len(bad),[L[int(k)][0][-170:]+' :: '+L[int(k)][1] for k in bad[:3]],'other than clang where gcc differs',len(nb),[L[int(k)][0][-120:] for k in nb[:2]])
D=sys.argv[1]
if 0: run(T,{'c':['clang','-O1','-w'],'g':['gcc','-O1','-w','-Wno-psabi'],'b':[D+'/buster-cc','-w'],'o':[D+'/buster-opt','-O2','-w']},'n')
F=['-mavx512f']
for j in range(6): run(W[j::6],{'c':['clang','-O1','-w']+F,'g':['gcc','-O1','-w','-Wno-psabi']+F,'o':[D+'/buster-opt','-O2','-w']+F},f'w{j}')
