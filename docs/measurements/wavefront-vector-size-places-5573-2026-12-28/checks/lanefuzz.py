# random statements with vectors beside scalars, in every shape an expression has: who refuses what, against clang
import random,subprocess,os,sys,concurrent.futures as cf,collections
S=os.path.dirname(os.path.abspath(__file__)); W=S+'/lf'; os.makedirs(W,exist_ok=True); B=os.environ.get('BDIR',S+'/dev0')
R=random.Random()
FC=['2.0','0.5','0.1','1.5','0.25f','0.1f','3','16777217','1e40','-2.0','(1.0 / 4)','(1.0 / 3)','(double)3','__builtin_inf()','4096L','-(2.0 * 0.25)']
IC=['3','5L','5000000000','-1L',"'a'",'0xffffffffL','sizeof(int)','0x80000000','(1L << 31)','(1L << 32)','7ull']
def cond(d): return R.choice(['g','d < 1.0','g != 0','!g','(%s)[0] > 0'%vec(d-1,'F'),'(%s)[g & 3] != 0'%vec(d-1,'N')])
def sca(d,t):
    r=R.random()
    if r<.7: return R.choice(FC if t=='F' else IC)
    if r<.78: return R.choice(['d','e','(float)d','(d + 1.0)'] if t=='F' else ['l','g','(short)l','(l + 1)'])
    if r<.9: return '(%s ? %s : %s)'%(cond(d),R.choice(['1.0f','2.0f','0.5f'] if t=='F' else ['1','2']),R.choice(['1.0f','4.0f'] if t=='F' else ['3','4']))
    return '(%s %s %s)'%(R.choice(FC if t=='F' else IC),R.choice('+-*'),R.choice(FC if t=='F' else IC))
def vec(d,t):
    v='v' if t=='F' else 'n'
    if d<=0: return R.choice([v,v,v+'2'])
    op=R.choice(['+','-','*'] + (['/'] if t=='F' else ['&','|','^'])); r=R.random()
    if r<.34: return '%s %s %s'%(par(d-1,t),op,sca(d-1,t))
    if r<.62: return '%s %s %s'%(sca(d-1,t),op,par(d-1,t))
    if r<.78: return '%s %s %s'%(par(d-1,t),op,par(d-1,t))
    if r<.84: return '(%s ? %s : %s)'%(cond(d-1),par(d-1,t),par(d-1,t))
    if r<.89: return '(g, %s)'%vec(d-1,t)
    if r<.93: return '({ %s k = %s; k %s %s; })'%(t,vec(d-1,t),op,sca(0,t))
    if r<.97: return '-(%s)'%vec(d-1,t)
    return '(%s)(%s)'%(t,vec(d-1,t))
def par(d,t): return vec(0,t) if d<=0 else '(%s)'%vec(d,t)
def stm(d):
    t=R.choice('FN'); v='v' if t=='F' else 'n'; op=R.choice(['+=','-=','*=']+(['/='] if t=='F' else ['&=','|=','^='])); r=R.random()
    if r<.3: return '%s = %s;'%(v,vec(d,t))
    if r<.45: return '%s %s %s;'%(v,op,sca(d,t))
    if r<.6: return '%s %s %s;'%(v,op,vec(d,t))
    if r<.68: return '%s = %s2 %s %s;'%(v,v,op,sca(d,t))
    if r<.75: return '%s %s %s ? %s : %s;'%(v,op,cond(d),sca(0,t),sca(0,t))
    if r<.82: return 'g ? (void)(%s %s %s) : (void)(%s);'%(v,op,sca(d,t),vec(d-1,t))
    if r<.89: return 'if (%s) { %s = %s; }'%(cond(d),v,vec(d-1,t))
    if r<.95: return 'for (int i = 0; i < 2; i += 1, %s %s %s) { %s }'%(v,op,sca(d,t),stm(d-1) if d>1 else ';')
    return '{ %s x = %s, y[2] = { %s, %s2 }; use(&x); use(y); }'%(t,vec(d,t),vec(d-1,t),v)
def one(seed):
    global R
    import threading
    r=random.Random(seed); n=f'{W}/{seed}'
    return n,r
def gen(seed):
    global R; R=random.Random(seed)
    return 'typedef float F __attribute__((vector_size(16))); typedef int N __attribute__((vector_size(16))); void use(void*);\nint f(F v, F v2, N n, N n2, double d, float e, long l, int g)\n{\n    '+'\n    '.join(stm(R.randint(1,3)) for _ in range(R.randint(1,3)))+'\n    use(&v); use(&n); return g;\n}\n'
def run(a):
    seed,src=a; n=f'{W}/{seed}'; open(n+'.c','w').write(src); o=[]
    for c in (['clang','-w','-ferror-limit=1'],[B+'/buster-cc'],[B+'/buster-opt','--wf-opt','-O2']):
        q=subprocess.run(c+['-c',n+'.c','-o',n+'.o'],capture_output=True,text=True); o.append((q.returncode,q.stderr.strip()[-160:]))
    ok=(o[0][0]!=0)==(o[1][0]!=0) and (o[1][0]!=0)==(o[2][0]!=0)
    if not ok and o[0][0] and not o[1][0] and not o[2][0]: ok=subprocess.run(['gcc','-w','-c',n+'.c','-o',n+'.o'],capture_output=True).returncode==0 # an unsigned scalar beside int lanes
    if ok: os.remove(n+'.c')
    if os.path.exists(n+'.o'): os.remove(n+'.o')
    return seed,o,ok
a,b=int(sys.argv[1]),int(sys.argv[2]); G=[(s,gen(s)) for s in range(a,b)]; c=collections.Counter(); bad=[]
with cf.ThreadPoolExecutor(6) as ex:
    for s,o,ok in ex.map(run,G):
        c['refused' if o[0][0] else 'accepted','same' if ok else 'DIFFERENT']+=1
        if not ok: bad.append((s,[x[0] for x in o],o[1][1] or o[0][1]))
print(dict(c)); [print(*x) for x in bad[:12]]
