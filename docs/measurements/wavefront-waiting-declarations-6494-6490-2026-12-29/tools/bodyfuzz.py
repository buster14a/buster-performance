# bodyfuzz.py DRIVERDIR SEED N: N random bodies of structs and unions, used by nothing or by a sizeof, accepted or refused as by clang, by both drivers
import sys,os,random,re,subprocess,concurrent.futures as cf
S=os.environ['S']; D=S+'/'+sys.argv[1]; R=random.Random(int(sys.argv[2])); N=int(sys.argv[3]); W=S+'/t/bf%s'%sys.argv[2]; os.makedirs(W,exist_ok=True)
P='typedef int T; typedef struct Q Q; struct Full { int a; }; typedef struct Full TF; typedef int AR[3]; typedef int FN(int); union UU { int u; long v; }; enum { K0, K4 = 4, KN = -2 };\n'
NM=['a','b','c','d','e','T','n']
def size():
    r=R.random()
    if r<.35: return str(R.choice([1,2,3,8,64]))
    if r<.42: return R.choice(['0','-1','1 - 2','KN','K0'])
    return R.choice(['sizeof(long) == 8 ? 14 : 9','128 / sizeof(long)','40 - 2 * sizeof(int) - sizeof(long)','(128 / 8) / sizeof(long)','K4','K4 * 2','sizeof(struct Full)','sizeof(TF) + 1','32 - 2 * sizeof(void*)','K4 > 2 ? 3 : -1','K4 < 2 ? 3 : -1',
     '(2)','((3))','1 + 1','2 * (1 + 1)','sizeof(T)','sizeof(int[2])','1.5','(int)2.5','nope','sizeof(Q)','4 % 3','8 >> 1','1 << 3','!0','~0','sizeof(int) - 5 + 4','__builtin_offsetof(struct Full, a) + 1','3, 4','-(-2)','1 / 0','sizeof(char)','sizeof(unsigned char) * 7'])
def width(big):
    r=R.random()
    if r<.5: return str(R.choice([1,2,3,7,8]))
    if r<.65: return str(R.choice([9,16,17,31,32,33,40,64,65]))
    return R.choice(['0','-1','K4','KN','K0','sizeof(int)','8 * (sizeof(long) - sizeof(long))','8 * sizeof(int)','8 * sizeof(long)','(3)','2 + 1','K4 > 2 ? 3 : -1','__builtin_choose_expr(1, 4, 9)','1.5','nope','sizeof(char)'])
def spec():
    return R.choice(['int','unsigned','char','short','long','unsigned long','unsigned char','signed char','float','double','_Bool','T','T','TF','struct Full','union UU','const int','volatile T','long long','unsigned short','void','Q','struct Q','AR','FN','enum { X%d }'%R.randrange(10**6)] if R.random()<.35 else ['int','unsigned','char','long','T','TF','struct Full','const int','unsigned char','short'])
def decl(n):
    r=R.random()
    if r<.45: return n
    if r<.55: return '*'+n
    if r<.75: return f'{n}[{size()}]'
    if r<.79: return f'{n}[{size()}][{size()}]'
    if r<.82: return f'{n}[]'
    if r<.86: return f'(*{n})(int {R.choice(NM)})'
    if r<.88: return f'(*{n})[{size()}]'
    if r<.90: return f'*{n}[{size()}]'
    if r<.91: return f'({n})'
    if r<.92: return f'{n}(int)'
    if r<.93: return f'(*{n}[{size()}])(void)'
    if r<.94: return f'* const {n}'
    if r<.96: return f'{n} __attribute__((aligned({R.choice([8,16])})))'
    return f'**{n}'
def member(depth,names):
    r=R.random()
    if r<.12 and depth<3:
        k=R.choice(['struct','union']); b=body(depth+1); return f'{k} {{ {b} }}'+(R.choice(['',' '+pick(names),' '+pick(names)+f'[{size()}]',' *'+pick(names)]))+';'
    if r<.27:
        t=R.choice(['int','unsigned','char','short','long','_Bool','T','unsigned char','unsigned short','unsigned long','const unsigned'] if R.random()<.93 else ['float','int*','TF','Q'])
        return f'{t} '+', '.join((pick(names) if R.random()<.8 else '')+f' : {width(t)}' for _ in range(R.randint(1,3)))+';'
    return spec()+' '+', '.join(decl(pick(names)) for _ in range(R.choice([1,1,1,2,3])))+';'
def pick(names):
    # mostly new ones
    c=[n for n in ['m%d'%i for i in range(40)]+NM if n not in names]
    n=R.choice(c) if R.random()<.985 else (R.choice(sorted(names)) if names else 'a')
    names.add(n); return n
def body(depth=0):
    names=set(); return ' '.join(member(depth,names) for _ in range(R.choice([1,2,3,4,5,8,14]) if depth==0 else R.randint(1,3)))
L=[]
while len(L)<N:
    i=len(L); k=R.choice(['struct','struct','union']); use=R.choice(['','','',f' unsigned long z{i} = sizeof({k} S{i});'])
    L.append(f'{k} S{i} {{ {body()} }};{use}')
bad=set(); B=250
for k in range(0,N,B):
    fn=f'{W}/c.c'; open(fn,'w').write(P+'\n'.join(L[k:k+B])+'\n')
    e=subprocess.run(['clang','-std=gnu17','-w','-ferror-limit=0','-fsyntax-only',fn],capture_output=True,text=True).stderr
    bad|={k+int(m)-2 for m in re.findall(r'\.c:(\d+):\d+: (?:fatal )?error',e)}
def one(i):
    fn=f'{W}/{i}.c'; open(fn,'w').write(P+L[i]+'\n'); o=[]; er=''
    for x in (['buster-cc'],['buster-opt','-O2']):
        r=subprocess.run([D+'/'+x[0],*x[1:],'-w','-c',fn,'-o','/dev/null'],capture_output=True,text=True); o.append(r.returncode); er=er or r.stderr
    os.unlink(fn); return i,o,er
miss=[];false=[];cr=[];split=[]
with cf.ThreadPoolExecutor(8) as ex:
    for i,o,e in ex.map(one,range(N)):
        if any(x not in (0,1) for x in o): cr.append((i,o))
        elif o[0]!=o[1]: split.append(i)
        elif o[0]==0 and i in bad: miss.append(i)
        elif o[0]==1 and i not in bad: false.append((i,e))
print(N,'bodies, clang refuses',len(bad),'| accepted wrongly',len(miss),'refused wrongly',len(false),'drivers disagree',len(split),'crashes',len(cr))
def why(i):
    fn=f'{W}/w.c'; open(fn,'w').write(P+L[i]+'\n'); e=subprocess.run(['clang','-std=gnu17','-w','-fsyntax-only',fn],capture_output=True,text=True).stderr; return re.search(r'error: (.*)',e).group(1)[:90]
import collections
for m,n in collections.Counter(why(i) if len(miss)<400 else '' for i in miss).most_common(12): print('  missed',n,m)
for i in miss[:int(os.environ.get('SHOW','6'))]: print('  miss:',L[i][:230])
for i,e in false[:8]: print('  false:',L[i][:230],'->',e.strip()[-90:])
for i in split[:4]: print('  split:',L[i][:230])
