# protofuzz.py DRIVERDIR SEED N: random prototypes and definitions with arrays among the parameters, unused, against clang
import sys,os,random,re,subprocess,concurrent.futures as cf,collections
S=os.environ['S']; D=S+'/'+sys.argv[1]; seed=int(sys.argv[2]); R=random.Random(seed); N=int(sys.argv[3]); W=S+f'/t/pf{seed}'; os.makedirs(W,exist_ok=True)
P='typedef int T; typedef struct Q Q; struct Full { int a; }; typedef int AR[3]; typedef int OA[]; typedef int FN(int); enum { K0, K4 = 4, KN = -2 }; int gv; extern int ga[]; int g0(int);\n'
def bound(names,depth=0):
    r=R.random()
    if r<.3: return str(R.choice([1,2,3,8]))
    if r<.45 and names: return R.choice(names)+R.choice(['',' + 1',' * 2',' - 1'])
    if r<.5: return R.choice(['0','-1','1 - 2','KN','1.5','nope','gv','gv + 1','(void)0','&gv','"a"'])
    if r<.6 and names: return R.choice(['sizeof(%s)','sizeof %s','sizeof(*%s)','sizeof(int[%s])','_Alignof(__typeof__(%s))','(%s)','%s ? 2 : 3','%s++','(int)%s','sizeof(%s) + nope','__builtin_choose_expr(1, %s, 2)','_Generic(%s, int: 2, default: 3)'])%R.choice(names)
    return R.choice(['K4','K4 + 1','sizeof(int)','sizeof(Q)','sizeof(struct Full)','sizeof(T)','2 * 3','(3)','1 ? 2 : -1','0 ? 2 : -1','sizeof(ga)','sizeof(OA)','g0(2)','sizeof(struct In { int k; })','sizeof(enum { EE = 5 }) + EE','sizeof(int[-1])','sizeof(struct Z*)','1 / 0','-(-3)','4 % 0','!0'])
def dims(names,first=True):
    n=R.choice([1,1,1,2,3]); o=''
    for k in range(n):
        r=R.random()
        q=R.choice(['','','','','','static ','const ','static const ','const static ','restrict ','volatile '])
        if r<.12: o+='[]'
        elif r<.2: o+='[*]'
        elif r<.23: o+='[const]'
        else: o+=f'[{q if k==0 or R.random()<.05 else ""}{bound(names)}]'
    return o
def param(names,abstract):
    t=R.choice(['int','char','T','long','unsigned','double','struct Full','const int','int','int','void','Q','struct Q','AR','OA','FN','nope','struct New'] if R.random()<.25 else ['int','int','char','T','long','struct Full','const char'])
    n='' if abstract else R.choice([x for x in 'abcdefghkmn' if x not in names]+(['a'] if R.random()<.02 else []))
    r=R.random()
    if r<.3: d=n
    elif r<.38: d='*'+n
    elif r<.75: d=n+dims(names)
    elif r<.82: d=f'(*{n}){dims(names)}'
    elif r<.86: d=f'*{n}{dims(names)}'
    elif r<.9: d=f'(*{n})(int x{dims(names)})'
    elif r<.92: d=f'(*{n}{dims(names)})(void)'
    elif r<.94: d=f'({n}){dims(names)}'
    elif r<.96: d=f'{n}(int)'
    else: d=f'(*const {n}){dims(names)}'
    if n: names.append(n)
    return f'{t} {d}'.rstrip()
def one_decl(i):
    names=[]; k=R.choice([1,2,2,3,4]); ab=R.random()<.12; ps=', '.join(param(names,ab or R.random()<.05) for _ in range(k))
    if R.random()<.05: ps+=', ...'
    kind=R.random(); pre=R.choice(['','','','extern ','static '])
    if kind<.72: return f'{pre}{R.choice(["int","void","T*","struct Full"])} f{i}({ps});'
    if kind<.86: return f'{pre}int f{i}({ps}) {{ return 0; }}'
    if kind<.93: return f'int f{i}({ps}); int f{i}({ps});'
    return f'typedef int t{i}({ps});'
L=[one_decl(i) for i in range(N)]
bad=set()
def one(i):
    fn=f'{W}/{i}.c'; open(fn,'w').write(P+L[i]+'\n'); o=[]; er=''
    for x in (['buster-cc'],['buster-opt','-O2']):
        r=subprocess.run([D+'/'+x[0],*x[1:],'-w','-c',fn,'-o','/dev/null'],capture_output=True,text=True); o.append(r.returncode); er=er or r.stderr
    c=subprocess.run(['clang','-std=gnu17','-w','-fsyntax-only',fn],capture_output=True,text=True).returncode
    if c: bad.add(i)
    os.unlink(fn); return i,o,er
miss=[];false=[];cr=[];split=[]
with cf.ThreadPoolExecutor(6) as ex:
    for i,o,e in ex.map(one,range(N)):
        if any(x not in (0,1) for x in o): cr.append((i,o))
        elif o[0]!=o[1]: split.append(i)
        elif o[0]==0 and i in bad: miss.append(i)
        elif o[0]==1 and i not in bad: false.append((i,e))
print(N,'declarations, clang refuses',len(bad),'| accepted wrongly',len(miss),'refused wrongly',len(false),'drivers disagree',len(split),'crashes',len(cr))
def why(i):
    fn=f'{W}/w.c'; open(fn,'w').write(P+L[i]+'\n'); e=subprocess.run(['clang','-std=gnu17','-w','-fsyntax-only',fn],capture_output=True,text=True).stderr; return re.sub(r"'[^']*'","'..'",re.search(r'error: (.*)',e).group(1))[:90]
g=collections.defaultdict(list)
for i in miss: g[why(i)].append(i)
for m,l in sorted(g.items(),key=lambda x:-len(x[1])): print('  missed',len(l),m,'|',min((L[i] for i in l),key=len)[:170])
g=collections.defaultdict(list)
for i,e in false: g[e.strip().split('error: ')[-1][:70]].append(i)
for m,l in sorted(g.items(),key=lambda x:-len(x[1])): print('  false',len(l),m,'|',min((L[i] for i in l),key=len)[:170])
for i in split[:5]: print('  split:',L[i][:200])
for i,o in cr[:5]: print('  crash:',o,L[i][:200])
