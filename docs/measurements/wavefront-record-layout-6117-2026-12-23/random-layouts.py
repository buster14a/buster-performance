import random,sys,subprocess,os
from concurrent.futures import ThreadPoolExecutor
SCAL=['char','signed char','short','int','unsigned','long','unsigned long','_Bool','float','double','void *','long double']
BITS=[('char',8),('unsigned char',8),('short',16),('unsigned short',16),('int',32),('unsigned',32),('long',64),('unsigned long',64),('_Bool',1)]
class G:
    def __init__(s,r): s.r=r; s.n=0
    def name(s): s.n+=1; return f'm{s.n}'
    def al(s): return s.r.choice([1,2,4,8,16,32])
    def attr(s,p=.25,pk=.5):
        r=s.r
        if r.random()>p: return ''
        x=r.random()
        if x<pk: return r.choice(['__attribute__((packed)) ','__attribute__((__packed__)) '])
        if x<pk+.35: return f'__attribute__((aligned({s.al()}))) '
        return f'__attribute__((packed, aligned({s.al()}))) '
    # returns text, list of (path, kind, type)
    def body(s,d,anonok=True):
        r=s.r; out=[];fs=[]
        for _ in range(r.randint(1,4)):
            x=r.random()
            if d>0 and x<.38:
                kw=r.choice(['struct','struct','union'])
                lead=''
                y=r.random()
                if y<.08: lead=s.attr(1)
                elif y<.12: lead='const '
                elif y<.15: lead='__extension__ '
                elif y<.17: lead='const '+s.attr(1)
                pre=s.attr(.35); post=s.attr(.25)
                b,f=s.body(d-1)
                if r.random()<.5:
                    out.append(f'{lead}{kw} {pre}{{ {b} }} {post};'); fs+=f
                else:
                    ds=[]
                    for _ in range(1 if r.random()<.85 else 2):
                        nm=s.name(); arr=r.choice(['','','','[2]']); tr=s.attr(.15)
                        # an attribute directly after } is the type's
                        ds.append(f'{nm}{arr} {tr}')
                        fs.append((nm+('[1]' if arr else ''),'agg',None))
                        fs+=[(nm+('[1]' if arr else '')+'.'+a,k,t) for a,k,t in f]
                    out.append(f'{lead}{kw} {pre}{{ {b} }} {post}{", ".join(ds)};')
            elif x<.70:
                t,w=r.choice(BITS); z=r.random()
                if z<.12: out.append(f'{t} : 0;')
                elif z<.27: out.append(f'{t} : {r.randint(1,w)};')
                else:
                    nm=s.name(); ww=r.randint(1,w)
                    ld=s.attr(.05); mid=s.attr(.05)
                    out.append(f'{ld}{t} {mid}{nm} : {ww} {s.attr(.12)};'); fs.append((nm,'bit',t))
            else:
                t=r.choice(SCAL+['TA','TS','TP','TI']); nm=s.name(); arr=r.choice(['','','','[3]'])
                ld=s.attr(.08); mid=s.attr(.05) if '*' not in t else ''
                if r.random()<.04 : ld=f'_Alignas({r.choice([16,32])}) '
                out.append(f'{ld}{t} {mid}{nm}{arr} {s.attr(.15)};'); fs.append((nm+('[1]' if arr else ''),'agg' if t in('TS','TP') else 'val',t))
        return ' '.join(out),fs
PRE='''typedef int TA __attribute__((aligned(16)));
typedef struct { char a; long b; } TS;
typedef struct __attribute__((packed)) { char a; long b; } TP;
typedef struct { short a; char b; } __attribute__((aligned(8))) TI;
extern int printf(const char*, ...);
extern void *memset(void*,int,unsigned long);
'''
def case(seed,i,local):
    r=random.Random(seed); g=G(r)
    kw=r.choice(['struct','struct','union'])
    b,f=g.body(r.choice([0,1,2,2,3]))
    pre=g.attr(.35); post=g.attr(.2)
    pk=r.choice([0]*6+[1,2,4,8,16])
    o=[]
    if pk: o.append(f'#pragma pack(push,{pk})')
    decl=f'{kw} {pre}T{i} {{ {b} }} {post};'
    if not local: o.append(decl)
    if pk and not local: o.append('#pragma pack(pop)')
    o.append(f'void f{i}(void) {{')
    if local:
        o.append(decl)
    o.append(f' static {kw} T{i} v; struct {{ char c; {kw} T{i} x; }} w; {kw} T{i} l; unsigned char*p=(unsigned char*)&v;')
    o.append(f' printf("{i} S %d %d %d", (int)sizeof(v), (int)_Alignof({kw} T{i}), (int)sizeof(w));')
    for path,k,t in f:
        if k!='bit': o.append(f' printf(" %d/%d", (int)((char*)&v.{path}-(char*)&v), (int)sizeof(v.{path}));')
    o.append(f' printf("\\n");')
    for path,k,t in f:
        if k=='bit' :
            o.append(f' memset(&v,0,sizeof v); v.{path} = ({t})-1; printf("{i} {path} %ld ", (long)v.{path}); for(int q=0;q<(int)sizeof v;q++) printf("%02x",p[q]); printf("\\n");')
            o.append(f' memset(&v,255,sizeof v); v.{path} = 0; printf("{i} {path} %ld ", (long)v.{path}); for(int q=0;q<(int)sizeof v;q++) printf("%02x",p[q]); printf("\\n");')
            o.append(f' memset(&l,0,sizeof l); l.{path} = 1; v=l; printf("{i} {path} %ld ", (long)v.{path}); for(int q=0;q<(int)sizeof v;q++) printf("%02x",p[q]); printf("\\n");')
    o.append('}')
    if pk and local: o.append('#pragma pack(pop)')
    return '\n'.join(o)
D=sys.argv[1]; A,B=int(sys.argv[2]),int(sys.argv[3]); CC=sys.argv[4:]
os.makedirs(D,exist_ok=True); N=60
def run(c): return subprocess.run(c,capture_output=True,text=True,errors='replace')
def unit(u):
    cs=[]
    for seed in range(u,min(u+N,B)): cs.append((seed,case(seed,seed,seed%4==3)))
    def go(cc,src,tag,mainobj=None):
        fn=f'{D}/{u}{tag}'
        open(fn+'.c','w').write(src)
        if run(cc+['-w','-c',fn+'.c','-o',fn+'.o'] if 'buster' not in cc[0] else cc+['-c',fn+'.c','-o',fn+'.o']).returncode: return None
        if run(['gcc','-no-pie',fn+'.o','-o',fn+'.x']).returncode: return None
        q=run([fn+'.x']); 
        d={}
        for l in q.stdout.splitlines(): d.setdefault(int(l.split()[0]),[]).append(l)
        return d
    def src(c): return PRE+'\n'.join(x for _,x in c)+'\nint main(void){'+''.join(f'f{s}();' for s,_ in c)+'return 0;}\n'
    def each(cc,tag):
        d=go(cc,src(cs),tag)
        if d is None:
            d={}
            for c in cs:
                e=go(cc,src([c]),tag+'s'); d[c[0]]=(e or {}).get(c[0],['FAIL'])
        return d
    ref=each(['clang','-O0'],'c'); g=each(['gcc','-O0'],'g'); res=[]
    outs=[each(cc.split(),f'w{k}') for k,cc in enumerate(CC)]
    for s,x in cs:
        r=ref.get(s); 
        if r is None or r==['FAIL']: res.append((s,'invalid',x,'','')); continue
        gd='' if g.get(s)==r else 'gccdiff'
        for k,o in enumerate(outs):
            if o.get(s)==r: st='ok'
            elif o.get(s)==['FAIL']: st='refused'
            elif o.get(s) and o[s][0]!=r[0]: st='ZEROSZ' if '/0' in r[0] else 'LAYOUT'
            else: st='VALUE'
            res.append((s,st+str(k)+gd,x,r,o.get(s)))
    return res
import collections
cnt=collections.Counter(); bad=[]
with ThreadPoolExecutor(4) as ex:
    for res in ex.map(unit,range(A,B,N)):
        for t in res:
            cnt[t[1]]+=1
            if not t[1].startswith(('ok','invalid')): bad.append(t)
print(dict(cnt))
bad.sort(key=lambda t:len(t[2]))
seen=collections.Counter()
for s,st,x,r,o in bad:
    seen[st]+=1
    if seen[st]>int(os.environ.get('SHOW','3')): continue
    print('----',s,st); print(x[:1500] if os.environ.get('FULL') else x.split('void f')[0] if s%4!=3 else x[:600])
    for a,b in zip(r,o or []):
        if a!=b: print(' clang',a,'\n ours ',b); break
