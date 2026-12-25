# rnd.py SEED COUNT: random declarators in random places; sizes, alignments, steps and _Generic against clang -O0
import random,subprocess,sys,os,re,collections
from multiprocessing import Pool
S='/tmp/claude-0/s/828884553907/scratchpad/'
HEAD='''enum E1 { A1 }; enum E2 { A2 = -1 }; enum E8 { A8 = 1L << 40 };
struct S0 {}; struct S1 { char c; int i; }; union U1 { long l; char c; };
typedef int I1 __attribute__((aligned(1))); typedef int I16 __attribute__((aligned(16))); typedef const int CI; typedef int Z0[0]; typedef int A3[3]; typedef int AO[];
typedef int F1(int); typedef int F0(); typedef void V; typedef int* P1; typedef int VI __attribute__((vector_size(16)));
'''
BASE=['int','unsigned','long','long long','char','signed char','unsigned char','short','_Bool','float','double','long double','void','enum E1','enum E2','enum E8','struct S0','struct S1','union U1','I1','I16','CI','Z0','A3','AO','F1','F0','P1','VI','_Atomic int','const int','volatile long','const enum E1','const struct S1','float _Complex']
def declarator(r,name,depth):
    d=name; last=''
    for _ in range(r.choice([0,1,1,2,2,3,4][:depth+3])):
        k=r.random()
        if k<0.5:
            q=r.choice(['','','','','const ','volatile ','_Atomic ' if r.random()<0.3 else ''])
            d='*'+q+d; last='*'
            if r.random()<0.6:
                for _ in range(r.randint(2,8)): d='*'+r.choice(['','','','','','const ','volatile ','const volatile ','_Atomic ' if r.random()<0.2 else ''])+d
        elif k<0.85:
            if last=='*': d='('+d+')'
            d=d+r.choice(['[0]','[2]','[3]','[]','[1]','[0]']); last='['
        else:
            if last=='*': d='('+d+')'
            d=d+'('+r.choice(['','void','int','char','int, ...','enum E1','int (*)[0]','int [3]','const int*'])+')'; last='('
    return d
def tname(r): return r.choice(BASE)+' '+declarator(r,'',1)
def mutate(r,t):
    at=[i for i,c in enumerate(t) if c=='*']
    if not at: return t
    i=r.choice(at); k=r.randrange(5)
    if k==0: return t[:i]+'*'+t[i:]
    if k==1: return t[:i]+t[i+1:]
    if k<=3: return t[:i+1]+r.choice(['const ','volatile '])+t[i+1:]
    return t.replace('const ','',1)
def unit(r):
    b=r.choice(BASE); place=r.choice(['extern','param','param','local','member','typedef','static','block-extern','return','cast','typeof','for','kr','list'])
    d=declarator(r,'x',2); x='x'; pre=''; body=''; post=''
    if place=='extern': pre=f'extern {b} {d};\n'; head='void* f(void) {'
    elif place=='list': pre=f'extern {b} y0, {d}, *y1;\n'; head='void* f(void) {'
    elif place=='param': head=f'void* f(int a0, {b} {d}, int a1) {{'
    elif place=='kr': head=f'void* f(x, a1) {b} {d}; int a1; {{'
    elif place=='local': head=f'void* f(void) {{ {b} {d};'
    elif place=='static': head=f'void* f(void) {{ static {b} {d};'
    elif place=='block-extern': head=f'void* f(void) {{ extern {b} {d};'
    elif place=='for': head=f'void* f(void) {{ for ({b} {d};;) {{'; post='}'
    elif place=='member': pre=f'struct M {{ int first; {b} {d}; int last; }};\nextern struct M m;\n'; x='m.x'; head='void* f(void) {'
    elif place=='typedef': pre=f'typedef {b} {d.replace("x","X")};\nextern X* px;\n'; x='(*px)'; head='void* f(void) {'
    elif place=='return': pre=f'{b} {declarator(r,"g()",1)};\n'; x='g()'; head='void* f(void) {'
    elif place=='cast': pre=''; x=f'(({b} {declarator(r,"*",1)})p)'; head='void* f(void* p) {'
    else: pre=f'extern {b} {d};\nextern __typeof__(x) y;\n'; x='y'; head='void* f(void) {'
    exprs=[x,f'*{x}',f'{x}[0]',f'&{x}',f'**{x}',f'&*{x}',f'({x} + 1)',f'(0 ? {x} : {x})',f'(0 ? {x} : (void*)0)',f'{x}[1][0]']
    lines=[]
    n=0
    for _ in range(1):
        e=r.choice(exprs); k=r.random()
        if k<0.4: v=f'sizeof({e})'
        elif k<0.5: v=f'_Alignof(__typeof__({e}))'
        else: own=b+' '+d.replace('x','',1); own2=own.replace('*','',1); v=f'_Generic({e}, {mutate(r,r.choice([own,own2]))}: 1, {r.choice([own,own2,mutate(r,own2)])}: 2, __typeof__({r.choice(exprs)})*: 3, default: 4)'
        lines.append(f'static long r{n} = {v} + 1; return &r{n};'); n+=1
    return HEAD+pre+head+' '+' '.join(lines)+' }'+post+'\n'
def data(o):
    q=subprocess.run(['objdump','-s','-j','.data',o],capture_output=True,text=True).stdout
    return (''.join(l[6:41].strip() for l in q.split('\n') if re.match(r' [0-9a-f]{4,} ',l)) or 'none')[:17]
def one(seed):
    r=random.Random(seed); t=unit(r); w=S+f'rnd/dw{os.getpid()}'; open(w+'.c','w').write(t); res={}
    for n,c in (('clang',['clang','-std=gnu17','-O0']),('base',[S+'base/buster-wf-cc']),('new',[S+'new/buster-wf-cc']),('opt',[S+'new/buster-wf-opt','-O2'])):
        o=w+'.'+n+'.o'
        if os.path.exists(o): os.unlink(o)
        p=subprocess.run(c+['-w','-c',w+'.c','-o',o],capture_output=True,text=True)
        res[n]=(data(o) if p.returncode==0 else 'REF' if p.returncode==1 else f'CRASH{p.returncode}', (p.stderr.strip().split('\n') or [''])[0][-140:] if p.returncode else '')
    return seed,t[len(HEAD):],res
if __name__=='__main__':
    s0,n=int(sys.argv[1]),int(sys.argv[2]); cnt=collections.Counter(); out=open(S+f'rnd/outd-{s0}.txt','w')
    with Pool(4) as p:
        for seed,t,res in p.imap_unordered(one,range(s0,s0+n),chunksize=50):
            c,b,w,o=(res[k][0] for k in ('clang','base','new','opt'))
            kind='accepted' if c!='REF' else 'refused'
            cnt[kind]+=1
            for k,v in (('base',b),('new',w),('opt',o)):
                if v!=c: cnt[f'{k} {"false refusal" if v=="REF" else "crash" if v.startswith("CRASH") else "accepts" if c=="REF" else "wrong value"}']+=1
            if w!=c or o!=c:
                tag=('REGRESSION' if b==c else 'both') if w!=c else 'optonly'
                cnt[tag]+=1
                out.write(f'== {tag} {seed} clang={c} base={b} new={w} opt={o} | {res["new"][1]} | {res["clang"][1]}\n{t}')
    print(dict(cnt))
