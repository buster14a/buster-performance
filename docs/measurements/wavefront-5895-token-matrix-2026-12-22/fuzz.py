# random character constants (escapes, prefixes, splices) in dead and live places; clang and gcc must agree
import random, subprocess, sys, os, time, collections
from concurrent.futures import ThreadPoolExecutor
S=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,S); W=S+'/cf'; os.makedirs(W,exist_ok=True)
import importlib.util
src=open(S+'/matrix.py').read().split('def sym')[1].split('def run')[0]; ns={'struct':__import__('struct')}; exec('def sym'+src,ns); sym=ns['sym']
rng=random.Random(int(sys.argv[2])); N=int(sys.argv[3]); BIN=sys.argv[1]
ATOM=['a','b','8','n','x','0','7','\\n','\\x','\\x4','\\xff','\\xfff','\\0','\\377','\\400','\\u','\\u00e9','\\ud800','\\U0001F600','\\8','\\q',"\\'",'\\\\','\\"','"','é','😀',' ','/*','//']
SPL=['\\\n','\\\r\n']
def const():
    p=rng.choice(['']*5+['L','u','U','u8']); body=''.join(rng.choice(ATOM) for _ in range(rng.choice([0,0,1,1,1,2,2,3,5])))
    t=p+"'"+body+"'"
    if rng.random()<.35:
        for _ in range(rng.choice([1,1,2])):
            k=rng.randrange(1,len(t)); t=t[:k]+rng.choice(SPL)+t[k:]
    return t
PL=["#define T(x) #x\nconst char s[] = T(%s);\n","#define T(x) #x\n#define X(x) T(x)\nconst char s[] = X(%s);\n","#define T(x) #x\n#define X(x) T(x)\n#define B %s\nconst char s[] = X(B);\n",
 "#define D(x) 1\nint s = D(%s);\n","#define T(x) #x\nconst char s[] = T((%s,%s));\n","long s = %s;\n","#define I(x) x\nlong s = I(%s);\n","#define B %s\nlong s = B;\n","#if %s\nint s = 1;\n#else\nint s = 2;\n#endif\n",
 "#define I(x) x\n#if I(%s) > 5\nint s = 1;\n#else\nint s = 2;\n#endif\n","#define P(x) L##x\nlong s = P(%s);\n","long s[] = {%s, 1, %s};\n","#define C(x) x\n#define D(x) 1\nint s = C(D)(%s);\n","int s = sizeof(%s);\n","#define T(x) #x\n#define D(x) T(x) T(#x)\nconst char s[] = T(a%s);\n"]
CC={'main':[S+'/main/buster-wf-cc','-std=c17','-c'],'wf':[BIN,'-std=c17','-c'],'clang':['clang','-w','-std=c17','-c'],'gcc':['gcc','-w','-std=c17','-c']}
def one(i):
    tpl=progs[i]; f=f'{W}/{i}.c'; open(f,'w',newline='').write(tpl); r={}
    for w,c in CC.items():
        q=subprocess.run(c+[f,'-o',f'{W}/{i}.{w}.o'],capture_output=True,timeout=20)
        r[w]=('no' if q.returncode==1 else 'crash',q.stderr.decode('utf8','replace')[:160]) if q.returncode else ('ok',sym(f'{W}/{i}.{w}.o'))
        if w=='clang' and 0: pass
    return r
progs=[]
for i in range(N):
    t=rng.choice(PL)
    while '%s' in t: t=t.replace('%s',const(),1)
    progs.append(t)
t0=time.time()
with ThreadPoolExecutor(4) as ex: res=list(ex.map(one,range(N)))
cnt=collections.Counter(); bad=0
q=lambda v:(v[0],v[1].replace(b' ',b'') if v[0]=='ok' else '')
for i,r in enumerate(res):
    for w in r: cnt[w,r[w][0]]+=1
    a,b,c=r['clang'],r['gcc'],r['wf']
    if a[0]!=b[0] or (a[0]=='ok' and a[1]!=b[1]): cnt['split']+=1
    m=r['main']
    if m[0]!=a[0] or (m[0]=='ok' and m[1]!=a[1]): cnt['main differs']+=1
    if c[0]=='crash' or c[0]!=a[0] or (c[0]=='ok' and c[1]!=a[1]):
        agree = a[0]==b[0] and (a[0]!='ok' or a[1]==b[1])
        only_space = q(c)==q(a)
        cnt[('space ' if only_space else '')+('bad_agree' if agree else 'bad_split')]+=1
        if r['main'][0]=='ok' and r['main'][1]==a[1] and a[0]=='ok': print('REGRESSION',repr(progs[i]),c); cnt['regress']+=1
        if only_space and r['main'][0]=='ok' and r['main'][1]==c[1]: cnt['space, same on main']+=1
        if agree and not only_space and bad<14: bad+=1; print(repr(progs[i]),'\n   wf',c,'\n   clang',a)
print(dict(cnt),f'{time.time()-t0:.0f}s')
