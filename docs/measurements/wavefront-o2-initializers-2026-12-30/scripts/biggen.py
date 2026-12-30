# biggen.py SEED COUNT DIR...: structs of 30,000 to 44,000 members around the member index's old limit of 32,768, with anonymous structs and unions,
# volatile members, bit-fields, overrides and positional continuation; designators in order, backwards or shuffled; static and automatic. clang says what is right.
import random,subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
seed,count=int(sys.argv[1]),int(sys.argv[2]); dirs=sys.argv[3:]; W='/dev/shm/big'
def make(k):
    r=random.Random(seed*1000+k); n=r.choice([30000,32760,32768,32772,33000,36000,40000,44000]); L=[]; names=[]; i=0
    while i<n:
        c=r.random()
        if c<.03 and i+3<n: L.append('struct { %sint f%d; short f%d; int f%d; };'%(r.choice(['','volatile ']),i,i+1,i+2)); names+=[(i,1),(i+1,1),(i+2,1)]; i+=3
        elif c<.05 and i+2<n: L.append('union { int f%d; unsigned char f%d; };'%(i,i+1)); names+=[(i,2),(i+1,0)]; i+=2
        elif c<.08: L.append('unsigned f%d : %d; unsigned : %d;'%(i,r.randint(3,20),r.randint(1,9))); names.append((i,3)); i+=1
        elif c<.11: L.append('volatile int f%d;'%i); names.append((i,1)); i+=1
        else: L.append('%s f%d;'%(r.choice(['int','int','char','short','long long']),i)); names.append((i,1)); i+=1
    use=[a for a in names if a[1] and r.random()<.75]; o=r.choice(['fwd','rev','mix'])
    if o=='rev': use.reverse()
    if o=='mix': r.shuffle(use)
    use=use[:36000]
    def val(run): return str(r.randint(-100,100)) if not run or r.random()<.8 else 'x + %d'%r.randint(0,9)
    def lst(run):
        T=[]
        for j,(a,kind) in enumerate(use):
            T.append('.f%d = %s,'%(a,val(run)))
            if r.random()<.02 and kind==1 and a+1<n and dict1.get(a+1)==1 and dict1.get(a)==1: T.append('%s,'%val(run))   # goes on behind it
        for _ in range(20): T.append('.f%d = %s,'%(r.choice(use)[0],val(run)))                                         # overrides
        return '\n'.join(T)
    dict1=dict(names); st=k%2==0
    rd='\n'.join('h = h * 31 + (unsigned)s->f%d;'%a for a,_ in r.sample(names,3000))
    body='''int printf(const char*, ...); void* memset(void*, int, unsigned long);
struct R {\n%s\n};\n'''%'\n'.join(L)
    if st: body+='static struct R g = {\n%s\n};\n'%lst(False); get='const struct R* s = &g;'; pre=''
    else: body+='__attribute__((noinline)) void fill(struct R* out, int x) { struct R r = {\n%s\n}; *out = r; }\nstatic struct R g;\n'%lst(True); get='const struct R* s = &g;'; pre='fill(&g, 5); '
    body+='static unsigned sum(const struct R* s) { unsigned h = 7;\n%s\nreturn h; }\nint main(void) { %s%s unsigned h = sum(s); printf("%%u %%lu\\n", h, (unsigned long)sizeof g); return 0; }\n'%(rd,pre,get)
    return body,(n,o,'static' if st else 'automatic',len(use))
def one(k):
    t,d=make(k); p='%s/b%d_%d'%(W,seed,k); open(p+'.c','w').write(t); R={}
    def run(cmd,o):
        a=subprocess.run(cmd,capture_output=True,text=True,timeout=100)
        if a.returncode: return 'refused '+a.stderr[:120]
        b=subprocess.run([o],capture_output=True,text=True,timeout=20); return b.stdout+str(b.returncode)
    want=run(['clang','-w','-O0',p+'.c','-o',p+'.c0'],p+'.c0')
    for D in dirs:
        for name,cmd in (('cc',[D+'/buster-cc']),('O1',[D+'/buster-opt','-O1']),('O2',[D+'/buster-opt','-O2'])):
            o='%s.%s'%(p,name); a=subprocess.run([*cmd,'-w','-c',p+'.c','-o',o+'.o'],capture_output=True,text=True,timeout=100)
            if a.returncode: R[name]='refused '+a.stderr[:140]; continue
            R[name]=run(['clang','-no-pie',o+'.o','-o',o],o)
    for f in os.listdir(W):
        if f.startswith('b%d_%d.'%(seed,k)) and all(v==want for v in R.values()): os.remove(W+'/'+f)
    return k,d,want,R
bad=0; tot=0
with ThreadPoolExecutor(int(os.environ.get('JOBS','4'))) as ex:
    for k,d,want,R in ex.map(one,range(count)):
        tot+=1
        if 'refused' in want: print(k,d,'clang',want[:200]); continue
        for n,v in R.items():
            if v!=want: bad+=1; print(k,d,n,v[:200],'want',want)
print(tot,'programs,',bad,'wrong')
