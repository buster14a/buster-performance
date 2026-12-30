# genscope.py DRV SEED N: _Generic whose associations' types and expressions declare names that later ones and the text behind use; values against clang and gcc
import sys,os,random,subprocess,glob
from concurrent.futures import ThreadPoolExecutor
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); N=int(sys.argv[3]); W=f'{S}/t/gs{seed}'; os.makedirs(W,exist_ok=True)
CL=glob.glob('/root/.cache/buster/toolchain/*/llvm-*/bin/clang')[0]
def unit(k):
    R=random.Random(seed*1000003+k); f=[]
    for j in range(12):
        nm=[f'K{j}',f'M{j}']; c=[0]
        def decl(ty):
            c[0]+=1; n=R.choice(nm); v=R.randrange(1,40); q=R.random()
            if q<.4: return f'enum {{ {n} = {v} }}'
            if q<.5: return f'enum {{ {n} }}'
            if q<.7: return f'struct T{j}_{c[0]} {{ int a[{R.choice(nm+["2","3"])}+1]; }}'
            return f'enum E{j}_{c[0]} {{ {n} = {R.choice(nm+["4"])} + 1 }}'
        base=['int','long','double','char*','float','short','int*','unsigned']; R.shuffle(base); items=[]
        for i in range(R.randint(2,6)):
            t=base[i] if R.random()<.6 else decl(1)+R.choice([' *',' *',' (*)[2]',''])
            e=R.choice([lambda: R.choice(nm),lambda: R.choice(nm)+' + 1',lambda: f'(int)sizeof({decl(0)}) + {R.choice(nm)}',lambda: '5',lambda: f'({{ int z = {R.choice(nm)}; z; }})',lambda: f'({{ enum {{ {R.choice(nm)} = 9 }}; {R.choice(nm)}; }})'])()
            items.append(f'{t}: {e}')
        items.insert(R.randrange(len(items)+1),f'default: {R.choice(nm)} * 2')
        key=R.choice(['0','0L','1.5','gc','1.5f','(short)1','gp','1u','&gs'])
        g=f'_Generic({key}, {", ".join(items)})'
        b=R.choice([f'int r = {g}; return r * 100 + {nm[0]} * 10 + {nm[1]};',f'return {g} + {nm[0]} * 100 + {nm[1]} * 1000;',f'int r = sizeof(char[({g}) + 1]); return r * 100 + {nm[0]} + {nm[1]};' if '({' not in g else f'return {nm[1]} + {g};',f'if ({g}) return {nm[0]}; return {nm[1]};'])
        f.append(f'enum {{ {nm[0]} = {R.randrange(1,9)}, {nm[1]} = {R.randrange(1,9)} }}; int f{j}(void) {{ {b} }}')
    # a unit of one function each that clang refuses is dropped
    H='#include <stdio.h>\nextern char* gc; extern int* gp; extern int gs;\n'
    good=[]
    for x in f:
        u=f'{W}/p{k}.c'; open(u,'w').write(H+x+'\n')
        if subprocess.run([CL,'-std=gnu17','-w','-fsyntax-only',u],capture_output=True).returncode==0: good.append(x)
    u=f'{W}/u{k}.c'; import re
    open(u,'w').write(H+'\n'.join(good)+'\nchar* gc; int* gp; int gs; int main(void) { '+''.join(f'printf("%d %d\\n", {re.search(r"f(\d+)\(void",x)[1]}, f{re.search(r"f(\d+)\(void",x)[1]}());' for x in good)+' }\n')
    o=[]
    for d,a in ((CL,['-std=gnu17']),('gcc',['-std=gnu17']),(D+'/buster-cc',[]),(D+'/buster-opt',['-O2'])):
        r=subprocess.run([d,*a,'-w','-c',u,'-o',u+'.o'],capture_output=True,text=True)
        if r.returncode: o.append('REF '+r.stderr[-150:]); continue
        subprocess.run([CL,u+'.o','-o',u+'.x']); o.append(subprocess.run(['timeout','2',u+'.x'],capture_output=True,text=True).stdout)
    for z in ('.o','.x'): os.path.exists(u+z) and os.unlink(u+z)
    return (k,len(good),o)
with ThreadPoolExecutor(4) as X: A=list(X.map(unit,range(N)))
bad=[(k,o) for k,n,o in A if o[2]!=o[0] or o[3]!=o[0]]; gcc=sum(o[0]!=o[1] for k,n,o in A)
print(sum(n for k,n,o in A),'functions; clang and gcc differ in',gcc,'units; a driver differs in',len(bad))
for k,o in bad[:6]: print(k,[x[:140] if x.startswith('REF') else [i for i,(a,b) in enumerate(zip(o[0].split('\n'),x.split('\n'))) if a!=b][:4] for x in o[1:]])
