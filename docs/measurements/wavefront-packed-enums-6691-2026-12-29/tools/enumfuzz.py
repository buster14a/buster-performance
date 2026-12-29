# enumfuzz.py DRV SEED N: random enums, `packed` in front of the tag, behind the body or not at all: sizes, signs, layouts and values against clang
import random,subprocess,os,sys,glob,concurrent.futures as F
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=f'{S}/t/ef{seed}'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
E=[0,1,2,127,128,255,256,32767,32768,65535,65536,2**31-1,2**31,2**32-1,2**32,-1,-2,-127,-128,-129,-32768,-32769,-2**31,-2**31-1]
A=['__attribute__((packed))','__attribute__((__packed__))','__attribute__((unused, packed))','__attribute__((unused)) __attribute__((packed))']
AL=['__attribute__((aligned(16)))','__attribute__((packed, aligned(8)))','__attribute__((aligned(2), packed))','__attribute__((aligned(1)))','__attribute__((aligned(64)))','__attribute__((aligned(2)))','__attribute__((aligned(4))) __attribute__((packed))']
def lit(v): return f'({v}ll)' if abs(v)>=2**31 else str(v)
def one(n):
    r=random.Random(seed*99991+n); g=[]; b=[]; k=0
    for i in range(14):
        vs=[r.choice(E) for _ in range(r.choice([1,1,2,3]))]; w=r.choice(['f','b','b','n','fb']); al=r.random()<.35
        fr=r.choice(AL if al else A)+' ' if 'f' in w else ''; be=' '+r.choice(AL if al else A) if 'b' in w else r.choice(['',' __attribute__((unused))'])
        cs=[]; 
        for j,v in enumerate(vs): cs.append(f'C{i}_{j}'+('' if j and v==vs[j-1]+1 and r.random()<.5 else f' = {lit(v)}'))
        d=f'enum {fr}E{i} {{ {", ".join(cs)} }}{be}'; form=r.randrange(6); loc=r.random()<.25
        t=f'enum E{i}'
        if form==0: decl=f'{d};\n'
        elif form==1: decl=f'typedef {d} T{i};\n'; t=f'T{i}'
        elif form==2: decl=f'{d} v{i} = C{i}_0;\n'; loc=False
        elif form==3: decl=f'struct S{i} {{ char c; {d} m; char e; }};\n'
        elif form==4: decl=f'enum E{i}; enum E{i}* q{i}; {d};\n'; loc=False
        elif al: decl=f'{d};\n'
        else: decl=f'static {d} w{i}[3] = {{ C{i}_0 }};\n'; loc=False
        (b if loc else g).append(decl)
        p=b.append
        p(f'P(sizeof({t})); P(_Alignof({t})); P(({t})-1 < 0); P(sizeof(C{i}_0)); P(C{i}_{len(vs)-1}); {{ struct {{ char c; {t} m; char e; {t} f : 7; }} s = {{ 1, C{i}_0, 2, 1 }}; P(sizeof(s)); P(s.m); P(s.c + s.e + s.f); s.m += 1; P(s.m); s.f -= 2; P(s.f); '+(f'{t} o = C{i}_0; P((unsigned long)&o % _Alignof({t})); P(_Alignof(o)); }}\n' if al else f'{t} a[2] = {{ C{i}_0, ({t})(C{i}_0 + 1) }}; P(a[0]); P(a[1]); P(sizeof(a)); P(sizeof(+a[0])); P(a[0] < -1); }}\n'))
        if form==3: p(f'{{ struct S{i} s = {{ 1, C{i}_0, 3 }}; P(sizeof(s)); P(__builtin_offsetof(struct S{i}, m)); P(s.m); }}\n')
        if form==4: p(f'P(sizeof(*q{i}));\n')
        if form==5 and not al: p(f'P(sizeof(w{i})); P(w{i}[0]); P(w{i}[1]);\n')
    u=f'{W}/e{n}.c'; open(u,'w').write('#include <stdio.h>\n#define P(x) printf("%lld ", (long long)(x))\n'+''.join(g)+'int main(void) {\n'+''.join(b)+'return 0; }\n')
    out=[]
    for d,o in ((CL,['-O0','-std=gnu17']),(D+'/buster-cc',[]),(D+'/buster-opt',['-O2'])):
        x=subprocess.run([d,*o,'-w','-c',u,'-o',u+'.o'],capture_output=True,text=True)
        if x.returncode: out.append('refused '+x.stderr[:160]); continue
        subprocess.run([CL,u+'.o','-o',u+'.x','-no-pie']); out.append(subprocess.run([u+'.x'],capture_output=True,text=True).stdout)
    return (n,out) if len(set(out))>1 else None
with F.ThreadPoolExecutor(4) as X: R=[x for x in X.map(one,range(N)) if x]
print(N,'units',len(R),'differ')
for n,o in R[:5]: print(n,[x[:150] for x in o])
