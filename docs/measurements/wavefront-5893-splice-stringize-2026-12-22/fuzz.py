# Random stringized operands with splices (#5893): the spliced program, its joined twin and clang.
# usage: fuzz.py SEED SECONDS CC [BASE_CC]      (S=directory for its files)
# A program holds independent `const char sN[]` objects. An object is `bad` when CC's bytes differ from clang's, `twin`
# when they are the joined program's bytes (wrong without a splice too), and `regressed` when BASE_CC had it right.
import os, random, re, subprocess, sys, time
seed, secs, cc = int(sys.argv[1]), float(sys.argv[2]), sys.argv[3]
base = sys.argv[4] if len(sys.argv) > 4 else None
R = random.Random(seed)
d = f'{os.environ["S"]}/sz{seed}'; os.makedirs(d, exist_ok=True); os.chdir(d)
PUNCT = ['+','-','*','/','%','&','|','^','~','!','<','>','=','?',':',';','.','[',']','{','}','->','++','--','<<','>>','<=','>=','==','!=','&&','||','+=','-=','*=','/=','%=','&=','|=','^=','<<=','>>=','...'] + ([] if os.environ.get('NOHASH') else ['#','##'])  # NOHASH=1: without the operands #5912 breaks
def string(n=6):
    a = ['\\\\','\\"',"\\'",'\\n','\\101','\\x41 ','a','b','0',' ','/*','//','#',"'",'%d','xyzw'*R.randint(1,20)]
    return R.choice(['','','','L','u','U','u8'])+'"'+''.join(R.choice(a) for _ in range(R.randint(0,n)))+'"'
def char():
    return R.choice(['','','','L','u','U'])+"'"+R.choice(['\\\\','\\n',"\\'",'a','"','\\101','\\x41','0','\\377'])+"'"
def number():
    return R.choice(['0','7','12','4095','0x1F','017','1u','3UL','99999999999','1.5','.5','1e+5','0x1p-3','2.5f','0b101','1.e3L'])
def ident():
    return R.choice(['a','b','x1','foo','int','return','sizeof','L','u8','e','some_longer_identifier','if'])
def tok(depth):
    k = R.randrange(13)
    if k < 3: return string()
    if k < 5: return char()
    if k < 6: return number()
    if k < 8: return ident()
    if k < 9 and depth: return '(' + seq(depth-1, 4) + ')'
    if k < 10 and depth: return R.choice(['I','T','F2','OBJ','V','E'])+'('+seq(depth-1, 3)+')'
    return R.choice(PUNCT)
def gap():
    return R.choice(['','','',' ','  ','\t','/**/',' /* " */ ','/* \' */'])
def seq(depth, n):
    return gap() + ''.join(tok(depth) + gap() for _ in range(R.randint(1, n)))
def splice(t, nl, p):
    r = []
    for i, c in enumerate(t):
        if i and R.random() < p:
            r.append(('\\'+nl) * R.choice([1,1,1,2,3]))
        r.append(c)
    return ''.join(r)
def spaced(t, nl):
    # splices beside tokens only: at a blank or a punctuator
    r = []
    for i, c in enumerate(t):
        if i and (c in ' \t+-*%&|^~!?:;[]{}()"\'' or t[i-1] in ' \t+-*%&|^~!?:;[]{}()"\'') and R.random() < .3:
            r.append(('\\'+R.choice(['','','',' ','\t '] if '#' not in t and (c in ' \t()[]{},;' or t[i-1] in ' \t()[]{},;"') else [''])+nl) * R.choice([1,1,2]))
        r.append(c)
    return ''.join(r)
def allowed(t, nl):
    # Not the stringizer's: a splice inside a comment's */, one from #define to just after the macro's name and one
    # inside a comment's opener in a #define are bugs of their own, so all three are joined here.
    cut = r'(?:\\[ \t]*\r?\n)+'
    t = re.sub(r'\*'+cut+'/', '*/', t)
    if t.startswith('#'): t = re.sub(r'/'+cut+r'(?=[*/])', '/', t)
    m = re.match(r'#(?:[^MG]*?)[MG](?:\d|'+cut+r')*', t)
    if t.startswith('#') and m:
        head = re.sub(r'\\[ \t]*\r?\n', '', m[0]); t = head + re.sub(r'^'+cut, '', t[m.end():])
    return t
def objects(path):
    b = open(path,'rb').read(); s = {}; r = {}
    for l in subprocess.run(['readelf','-SW',path],capture_output=True,text=True).stdout.splitlines():
        m = re.match(r'\s*\[\s*(\d+)\] (\S+)\s+(\S+)\s+\S+ (\S+)', l)
        if m: s[m[1]] = (m[3], int(m[4],16))
    for l in subprocess.run(['readelf','-sW',path],capture_output=True,text=True).stdout.splitlines():
        f = l.split()
        if len(f) == 8 and f[4] == 'GLOBAL' and f[3] == 'OBJECT' and f[6] in s:
            t, off = s[f[6]]; z = int(f[2],0); r[f[7]] = b'\0'*z if t == 'NOBITS' else b[off+int(f[1],16):off+int(f[1],16)+z]
    return r
def build(compiler, text, name):
    open(name+'.c','w',newline='').write(text)
    q = subprocess.run([compiler,'-w','-c',name+'.c','-o',name+'.o'],capture_output=True,text=True,timeout=20)
    return objects(name+'.o') if q.returncode == 0 else None, q.stderr
HEAD = ['#define I(x) x','#define T(x) #x','#define XT(x) T(x)','#define F2(x) #x x','#define V(...) #__VA_ARGS__','#define XV(...) V(__VA_ARGS__)','#define P(a,b) #a "|" #b','#define VP(a,...) #a "|" #__VA_ARGS__','#define OBJ q "s" +','#define E(x)']
def line(k, nl):
    p = R.choice([0.01,0.04,0.15]); f = splice if R.random() < .5 else (lambda t, nl, p: spaced(t, nl))
    c = R.randrange(9); body = seq(2, 6)
    m = R.choice(['T','XT','V','XV'])
    if c < 4: t = f'const char s{k}[]={m}({body});'
    elif c == 4: t = f'const char s{k}[]=P({body},{seq(1,4)});'
    elif c == 5: t = f'const char s{k}[]=VP({body},{seq(1,3)},{seq(1,3)});'
    elif c == 6: return [f(f'#define M{k} {body}',nl,p), f'const char s{k}[]=XT(M{k});']
    elif c == 7: return [f(f'#define G{k}(x) #x T({body}) XT(x {seq(1,3)})',nl,p), f(f'const char s{k}[]=G{k}({seq(1,3)});',nl,p)]
    else: t = f'const char s{k}[]=I({m}({body}) I({m}({seq(1,3)})));'
    return [f(t,nl,p)]
opts = {'clang': 'clang'}
end = time.time()+secs; prog = objs = bad = twin = reg = basebad = refused = 0; shown = 0
while time.time() < end:
    nl = R.choice(['\n','\n','\r\n'])
    # keep the objects clang accepts: test each line alone in one clang -fsyntax-only batch
    cand = [[allowed(x, nl) for x in line(k, nl)] for k in range(40)]
    src = nl.join(HEAD)+nl
    good = []
    for g in range(2):
        text = src + ''.join(nl.join(c)+nl for c in cand)
        if g == 0:
            q = subprocess.run(['clang','-w','-fsyntax-only','-ferror-limit=0','-x','c','-'],input=text.encode(),capture_output=True)
            errs = {int(m) for m in re.findall(r'^<stdin>:(\d+):', q.stderr.decode('latin1'), re.M)}
            ln = len(HEAD)+1; keep = []
            for c in cand:
                n = sum(x.count('\n')+1 for x in c)
                if not any(ln <= e < ln+n for e in errs): keep.append(c)
                ln += n
            refused += len(cand)-len(keep); cand = keep
    A, _ = build('clang', text, 'a')
    if A is None: continue
    prog += 1
    os.replace('a.o','c.o'); W, err = build(cc, text, 'a')
    J, _ = build(cc, re.sub(r'\\[ \t]*\r?\n','',text), 'j')
    if W is None or J is None or base:
        B = build(base, text, 'a')[0] if base else None
    # a refused program: bisect to single objects
    if W is None or J is None:
        W = {}; J = {}; B = {} if base else None
        for c in cand:
            t1 = src+nl.join(c)+nl
            W.update(build(cc,t1,'o')[0] or {}); J.update(build(cc,re.sub(r'\\[ \t]*\r?\n','',t1),'o')[0] or {})
            if base: B.update(build(base,t1,'o')[0] or {})
    byname = {re.search(r's\d+(?=\[)', re.sub(r'\\[ \t]*\r?\n','',nl.join(c)))[0]: c for c in cand}
    for k in A:
        objs += 1
        if base and (B or {}).get(k) != A[k]: basebad += 1
        if W.get(k) != A[k]:
            if J.get(k) != A[k] and W.get(k) == J.get(k): twin += 1; kind='twin'
            else: bad += 1; kind='bad'
            if base and (B or {}).get(k) == A[k]: reg += 1; kind += ' regressed'
            with open('found.txt','a') as f: f.write(f'{kind} {byname[k]!r}\n clang {A[k]!r}\n wf    {W.get(k)!r}\n join  {J.get(k)!r}\n')
print(f'seed {seed}: programs {prog}, objects {objs}, line refused by clang {refused}, bad {bad}, twin {twin}, regressed {reg}, base differs {basebad}')
