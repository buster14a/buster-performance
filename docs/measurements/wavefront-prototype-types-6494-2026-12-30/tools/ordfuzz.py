# ordfuzz.py DIR SEED N: prototypes and typedefs in any order, in the file, its headers and behind padding, alone and in one process, against clang
import random,subprocess,sys,os
S=os.environ['S']+'/'; D=sys.argv[1]; R=random.Random(int(sys.argv[2])); N=int(sys.argv[3])
W=S+'t/ord'; os.makedirs(W,exist_ok=True); os.chdir(W)
def ty(n): return R.choice([f'typedef int {n};',f'typedef struct s{n} {n};',f'typedef struct {{ int a; }} {n};',f'__extension__ typedef long {n};',f'typedef int (*{n})(int);',f'typedef int u{R.randrange(10**6)}, {n};',f'int typedef {n};',f'typedef const char *{n};'])
def par(n): return R.choice(['T','const T','T*','volatile T *','T* const','register T','const volatile T*','T (x)','int (*g)(T)','int (*g)(int, const T)','T x']).replace('T',n)
def proto(i,n):
    a=[R.choice(['int','char *','const char *','_Float16','long b']) for _ in range(R.randrange(3))]; a.insert(R.randrange(len(a)+1),par(n))
    return f'{R.choice(["int","void","extern char *","static int"])} f{i}({", ".join(a)});'
bad=0; tot=0; ref=0; B=40
for b in range(N//B):
    units=[]
    for u in range(B):
        i=b*B+u; n=R.choice(['T','size_x','V']); ds=[ty(n),proto(i,n)]; R.shuffle(ds)
        if R.random()<.3: ds.insert(R.randrange(3),proto(f'{i}q','int'))
        pad=''.join(f'int p{i}_{j}(int a, char *b);\n' for j in range(R.choice([0,0,1,5,40,R.randrange(700,1100)])))
        ds.insert(R.randrange(len(ds)+1),pad); where=R.randrange(4); hs=[]
        text=''
        for k,d in enumerate(ds):
            if where==0 or (where==3 and R.random()<.5): text+=d+'\n'
            else:
                h=f'h{i}_{k}.h' if R.random()<.5 else f'c{k}_{R.randrange(3)}.h'
                if not h.startswith('c') : open(h,'w').write(d+'\n'); text+=f'#include "{h}"\n'
                else: open(f'h{i}_{k}.h','w').write(d+'\n'); text+=f'#include "h{i}_{k}.h"\n'
        open(f'u{u}.c','w').write(text+f'int m{i};\n'); units.append(f'u{u}.c')
    c=[subprocess.run(['clang','-w','-fsyntax-only',x],capture_output=True,text=True) for x in units]
    # clang refuses _Float16 nowhere here; what isn't supported and is right may be refused by nobody
    for d in (['buster-cc'],['buster-opt','-O2']):
        for x,r in zip(units,c):
            o=subprocess.run([S+D+'/'+d[0],*d[1:],'-w','-c',x,'-o','o.o'],capture_output=True,text=True); tot+=1; ref+=r.returncode!=0
            if (o.returncode!=0)!=(r.returncode!=0) or o.returncode not in (0,1):
                bad+=1
                if bad<=6: print('ALONE',d[0],'ours',o.returncode,'clang',r.returncode,repr(open(x).read()[:160]),(o.stderr or r.stderr)[:160])
        good=[x for x,r in zip(units,c) if r.returncode==0]
        for order in (good,good[::-1]):
            o=subprocess.run([S+D+'/'+d[0],*d[1:],'-w','-c',*order],capture_output=True,text=True)
            if o.returncode: bad+=1; print('BATCH of right ones refused',o.stderr[:200])
        for x,r in list(zip(units,c)):
            if r.returncode and R.random()<.3:
                o=subprocess.run([S+D+'/'+d[0],*d[1:],'-w','-c',*good[:6],x],capture_output=True,text=True)
                if o.returncode!=1: bad+=1; print('BATCH with a wrong one last accepted',x,repr(open(x).read()[:200]))
print(tot,'compiles,',ref,'wrong ones,',bad,'differ')
