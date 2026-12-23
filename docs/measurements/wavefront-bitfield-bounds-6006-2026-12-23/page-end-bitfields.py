# bfgen.py DIR FROM TO MODE CC...: random packed records at a page's end; MODE main: only shapes that main lays out right; all: unions, pack(2..8), nesting too
import random,sys,subprocess,os,collections
from concurrent.futures import ThreadPoolExecutor
BITS=[('signed char',8),('unsigned char',8),('short',16),('unsigned short',16),('int',32),('unsigned',32),('long',64),('unsigned long',64),('_Bool',1)]
D=sys.argv[1];A,B=int(sys.argv[2]),int(sys.argv[3]);MODE=sys.argv[4];CC=sys.argv[5:];os.makedirs(D,exist_ok=True);N=50
def body(r,d,ns):
    o=[];f=[]
    for _ in range(r.randint(1,4)):
        if d and r.random()<.2:
            b,g=body(r,d-1,ns); nm=f'm{next(ns)}'; o.append(f"{r.choice(['struct','union'])} __attribute__((packed)) {{ {b} }} {nm};"); f+=[(nm+'.'+p,t,w) for p,t,w in g]
        elif r.random()<.25:
            nm=f'm{next(ns)}'; t=r.choice(['char','short','int']); o.append(f'{t} {nm};'); f.append((nm,t,0))
        else:
            t,w=r.choice(BITS); nm=f'm{next(ns)}'; k=r.randint(1,w); o.append(f'{t} {nm} : {k};'); f.append((nm,t,k))
    return ' '.join(o),f
def case(s):
    import itertools
    r=random.Random(s); allm=MODE=='all'; b,f=body(r,1 if allm else 0,itertools.count(1)); pk=r.choice([0,1]+([2,4,8] if allm else []))
    kw=r.choice(['struct','union']) if allm else 'struct'; T=f'{kw} T{s}'
    o=['#pragma pack(push,%d)'%pk if pk else '', f"{kw} {'' if pk else '__attribute__((packed)) '}T{s} {{ {b} }};", '#pragma pack(pop)' if pk else '']
    for i,(p,t,w) in enumerate(f):
        c=r.getrandbits(63)-(1<<62)
        o.append(f'''__attribute__((noinline)) long g{s}_{i}({T}*q){{return (long)q->{p};}}
__attribute__((noinline)) long s{s}_{i}({T}*q,long v){{return (long)(q->{p}=({t})v);}}
__attribute__((noinline)) void k{s}_{i}({T}*q){{q->{p}=({t}){c}L;}}
__attribute__((noinline)) long a{s}_{i}({T}*q,long v){{q->{p}+=({t})(v&63);long x=(long)q->{p}++;q->{p}^=({t})(v&5);return x+(q->{p}>1);}}
__attribute__((noinline)) {T} l{s}_{i}(long v){{{T} x;memset(&x,0x5a,sizeof x);x.{p}=({t})v;return x;}}''')
    o.append(f'void f{s}(void){{ {T}*q=({T}*)(E-sizeof({T})); long v=0;')
    for i,(p,t,w) in enumerate(f):
        v=r.getrandbits(63)-(1<<62)
        for z in ('0x00','0xff','0x5a'):
            o.append(f' memset(q,{z},sizeof *q); v=g{s}_{i}(q); P({s},v,q,sizeof *q); v=s{s}_{i}(q,{v}L); P({s},v,q,sizeof *q); k{s}_{i}(q); P({s},0,q,sizeof *q); v=a{s}_{i}(q,{v}L); P({s},v,q,sizeof *q);')
        o.append(f' {{ {T} x=l{s}_{i}({v}L); P({s},(long)x.{p},&x,0); }}')
    o.append('}'); return '\n'.join(o)
PRE='''extern void*memset(void*,int,unsigned long);
extern int printf(const char*,...); extern int fflush(void*); extern void*mmap(void*,unsigned long,int,int,int,long); extern int mprotect(void*,unsigned long,int);
static unsigned char*E; static void P(int s,long v,const void*p,unsigned long n){const unsigned char*c=p;printf("%d %ld ",s,v);for(unsigned long i=0;i<n;i++)printf("%02x",c[i]);printf("\\n");fflush(0);}
'''
def run(c): return subprocess.run(c,capture_output=True,text=True,errors='replace')
def go(cc,cs,tag):
    fn=f'{D}/{tag}'; open(fn+'.c','w').write(PRE+'\n'.join(case(s) for s in cs)+'\nint main(void){E=(unsigned char*)mmap(0,8192,3,34,-1,0)+4096;mprotect(E,4096,0);'+''.join(f'f{s}();' for s in cs)+'return 0;}\n')
    if run(cc+['-w','-c',fn+'.c','-o',fn+'.o']).returncode: return {s:['REFUSED'] for s in cs}
    run(['gcc','-no-pie',fn+'.o','-o',fn+'.x']); q=run([fn+'.x']); d={}
    for l in q.stdout.splitlines(): d.setdefault(int(l.split()[0]),[]).append(l)
    if q.returncode: d['rc']=q.returncode
    return d
def unit(u):
    cs=list(range(u,min(u+N,B))); ref=go(['clang','-O0'],cs,f'{u}c'); out=[]
    for k,cc in enumerate(CC):
        w=go(cc.split(),cs,f'{u}w{k}')
        for s in cs:
            x=w
            if w.get(s)!=ref[s]: x=go(cc.split(),[s],f'{u}s{k}')
            out.append((k,s,'ok' if x.get(s)==ref[s] else 'crash' if 'rc' in x else 'REFUSED' if x.get(s)==['REFUSED'] else 'wrong',ref[s],x.get(s)))
    return out
cnt=collections.Counter();bad=[]
with ThreadPoolExecutor(4) as ex:
    for o in ex.map(unit,range(A,B,N)):
        for t in o:
            cnt[(t[0],t[2])]+=1
            if t[2]!='ok': bad.append(t)
print(dict(cnt))
for k,s,st,a,b in sorted(bad,key=lambda t:len(case(t[1])))[:int(os.environ.get('SHOW','2'))]:
    print(k,s,st,case(s).split('__attribute__((noinline))')[0]); print([x for x in zip(a,b or [])if x[0]!=x[1]][:1])
