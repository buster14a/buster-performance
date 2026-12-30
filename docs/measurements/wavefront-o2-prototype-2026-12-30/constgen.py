#!/usr/bin/env python3
# constgen.py SEED SECONDS DIR [DIR2]: constants that functions ask for, over locals, parameters, static locals and globals. Both drivers of each DIR against clang
import random,subprocess,sys,time,re,os,collections,tempfile
S='/tmp/claude-0/s/848741719886/scratchpad/'
seed,secs=int(sys.argv[1]),float(sys.argv[2]); DIRS=sys.argv[3:]
src=open(S+'c4/tyfuzz.py').read(); a=src.index("INT=["); b=src.index("base=['char'"); H=src[src.index("HEAD='''"):a]
R=random.Random(seed); T=tempfile.mkdtemp(prefix='cg-',dir='/dev/shm'); exec(H); exec(src[a:b])
drv=[]
for d in DIRS: drv+=[(os.path.basename(d.rstrip('/'))+' cc',[d+'/buster-cc','-w']),(os.path.basename(d.rstrip('/'))+' O1',[d+'/buster-opt','-w','--wf-opt','-O1','--opt-report']),(os.path.basename(d.rstrip('/'))+' O2',[d+'/buster-opt','-w','--wf-opt','-O2','--opt-report'])]
# the names of HEAD that a function can have for itself, by their declaration
LOC={'c':'char c','sc':'signed char sc','uc':'unsigned char uc','sh':'short sh','us':'unsigned short us','i':'int i','j':'int j','u':'unsigned u','l':'long l','ul':'unsigned long ul','ll':'long long ll','ull':'unsigned long long ull','o':'_Bool o','f':'float f','d':'double d','ld':'long double ld','x':'__int128 x','ux':'unsigned __int128 ux','p':'int *p','cp':'const int *cp','pc':'int *const pc = 0','s':'char *s','vp':'void *vp','cvp':'const void *cvp','pp':'int **pp','arr':'int arr[5]','mat':'int mat[3][4]','str':'const char str[6] = "hello"','ca':'const int ca[3] = { 1, 2, 3 }','st':'struct S st','sp':'struct S *sp','csp':'const struct S *csp','un':'union U un','v4':'V4 v4','fp':'int (*fp)(int)','e':'enum E e','vi':'volatile int vi','ai':'_Atomic int ai','pa':'int (*pa)[4]','ci':'const int ci = 7','t':'T t','sa':'struct S sa[3]','dp':'double *dp','fa':'int (*fa[2])(int)'}
NOPAR={'pc','str','ca','ci'}
MEM=['i','c','m','m[1]','m[2]','next','d','k','fp','s','s.in','v','h','str']
TY=[t for t in TYPES if t!='void']
def paths():
    k=R.random()
    if k<.5: return '__builtin_offsetof(struct S, %s)'%ch(MEM)
    if k<.7: return '__builtin_offsetof(struct S, m[%s])'%ch(['1 + 1','sizeof(int) - 2','A','B - 4','w & 1','w','(int)1.5','ci - 5'])
    if k<.85: return '__builtin_offsetof(union U, %s)'%ch(['i','f','c','c[3]','c[w & 3]'])
    return '__builtin_offsetof(struct { int a; struct { char x; short y[3]; } b[2]; }, b[%s].y[%s])'%(ch(['0','1','w & 1']),ch(['0','2','w & 1']))
def asks(n):
    # an expression whose value clang knows, too
    k=R.random(); E=any_(R.randint(0,n))
    if k<.22: return 'sizeof(%s)'%E if P(.7) else 'sizeof %s'%pr(E)
    if k<.30: return '_Alignof(%s)'%E if P(.5) else '__alignof__(%s)'%E
    if k<.36: return 'sizeof(%s)'%ch(TY) if P(.6) else '_Alignof(%s)'%ch(TY)
    if k<.42: return 'sizeof(__typeof__(%s))'%E
    if k<.55: return paths()
    if k<.72: return '_Generic(%s, G)'%E if P(.6) else '_Generic(%s, int: %s, char *: %s, default: %s)'%(E,ch(['1','2','A']),ch(['3','4']),ch(['5','6','B']))
    if k<.78: return '__builtin_types_compatible_p(__typeof__(%s), %s)'%(E,ch(TY))
    if k<.86: return '__builtin_constant_p(%s)'%ch(['1','B','sizeof(int)','"abc"','w','2 + 3','1.5','(1, 2)','ci','&i','i','A + 1','(int)2.5','ca[1]','str[0]','ci + 1','str','arr','-ci','ci ? 1 : w','w ? 1 : ci'])
    if k<.94: return '__builtin_choose_expr(%s, %s, %s)'%(ch(['0','1','sizeof(int) == 4','B == 5','__builtin_constant_p(1)','sizeof(%s) > 4'%E]),asks(0) if n>0 else '3',asks(0) if n>0 else '4')
    return ch(['({ enum { Q = sizeof(%s) }; Q; })','({ struct L { char a[sizeof(%s)]; }; sizeof(struct L); })','({ typedef __typeof__(%s) Q; sizeof(Q); })','sizeof(({ %s; }))','({ static int k = sizeof(%s); k; })'])%E
def place(E):
    k=R.random()
    if k<.62: return 'return (long)(%s);'%E
    if k<.70: return 'char b[(%s) + 1]; return sizeof b;'%E
    if k<.77: return 'switch (w + 3) { case (%s) %% 7 + 3: return 1; default: return 2; }'%E
    if k<.83: return 'enum { Q = (int)(%s) }; return Q;'%E
    if k<.89: return 'static long k = (long)(%s); return k;'%E
    if k<.93: return 'static char b[(%s) + 1]; return sizeof b;'%E
    if k<.97: return 'struct L { int x : (%s) %% 9 + 1; } q; q.x = -1; return sizeof q + (q.x == -1);'%E
    return 'int b[3] = { [(%s) %% 3] = 5 }; return b[0] + b[1] * 2 + b[2] * 3;'%E
def fn(k):
    names=R.sample(sorted(LOC),R.randint(0,16)); par=[];loc=[]
    for n in names:
        q=R.random()
        if q<.35 and n not in NOPAR: par.append(LOC[n])
        else: loc.append(('static ' if q>.85 else '')+LOC[n]+';')
    R.shuffle(par); E=asks(R.randint(0,3))
    return 'long f%d(%s) { %s %s }'%(k,', '.join(['int w']+par),' '.join(loc),place(E)),len(par),E
base=re.search(r"^base=.*?^GEN=.*?$",src,re.S|re.M)[0]; exec(base)
def compile_(c,s,o): return subprocess.run([*c,'-c',s,'-o',o],capture_output=True,text=True,timeout=60)
C=collections.Counter(); shown=collections.Counter(); why=collections.Counter(); t0=time.time(); files=0
while time.time()-t0<secs:
    files+=1; F=[fn(k) for k in range(220)]; hd=HEAD+'#define G '+GEN+'\n'; hl=hd.count('\n'); p=T+'/a.c'
    open(p,'w').write(hd+''.join(f[0]+'\n' for f in F)); r=subprocess.run(['clang','-std=gnu17','-fsyntax-only','-w','-ferror-limit=0','-fno-caret-diagnostics',p],capture_output=True,text=True)
    bad={int(m[1])-hl-1 for m in re.finditer(r'a\.c:(\d+):\d+: (?:fatal )?error',r.stderr)}; keep0=[k for k in range(len(F)) if k not in bad]; C['valid']+=len(keep0); C['invalid']+=len(bad)
    def values(c):
        keep=list(keep0); ref={}; left=set()
        for _ in range(len(keep0)+1):
            ks=set(keep); open(p,'w').write(hd+''.join((F[k][0] if k in ks else '')+'\n' for k in range(len(F)))); x=compile_(c,p,T+'/a.o')
            if x.returncode==0:
                left={int(m) for m in re.findall(r"'f(\d+)' takes -O0's code",x.stderr)}; break
            m=re.search(r'a\.c:(\d+)',x.stderr)
            if not m or int(m[1])-hl-1 not in ks: return {},{-1:x.stderr[:300]+' rc %d'%x.returncode},left
            k=int(m[1])-hl-1; ref[k]=re.search(r'error: (.*)',x.stderr)[1]; keep.remove(k)
        # called through a type without the other parameters: nothing reads them
        open(T+'/m.c','w').write('#include <stdio.h>\n#include <unistd.h>\n#include <sys/wait.h>\n#define R(k) if (fork() == 0) { printf("%d %ld\\n", k, f##k(0)); fflush(stdout); _exit(0); } wait(0);\n'+''.join('long f%d(int, ...);'%k for k in keep)+'\nint main(void) {'+''.join('R(%d)\n'%k for k in keep)+'}')
        l=subprocess.run(['clang','-w','-Wl,--unresolved-symbols=ignore-all','-no-pie',T+'/m.c',T+'/a.o','-o',T+'/a.out'],capture_output=True,text=True)
        if l.returncode: return {},{-1:l.stderr[:300]},left
        o=subprocess.run([T+'/a.out'],capture_output=True,text=True,timeout=20); v={int(q.split()[0]):q.split()[1] for q in o.stdout.split('\n') if q}
        return v,ref,left
    want=values(['clang','-std=gnu17','-w','-O0'])
    if -1 in want[1]: C['clang file lost']+=1; print(want[1]); continue
    for n,c in drv:
        v,ref,left=values(c)
        if -1 in ref: C[n+' file lost']+=1; print(n,ref[-1][:300]); continue
        for k in keep0:
            if k not in want[0]: C['no reference']+=n==drv[0][0]; continue
            g='right' if v.get(k)==want[0].get(k) else 'refused' if k in ref else 'wrong'
            C['%s %s%s'%(n,g,' (left to -O0)' if k in left else ' (B1)' if ' O' in n and g!='refused' else '')]+=1
            if g=='refused': why[n,re.sub(r"'[^']*'","'..'",ref[k])]+=1
            if g!='right' and not ('changes an object' in ref.get(k,'')) and shown[n,g]<(8 if g=='wrong' else 4): shown[n,g]+=1; print(n,g,'clang',want[0].get(k),'got',v.get(k),ref.get(k,'')); print('    ',F[k][0][:700])
print('seed',seed,files,'files'); [print('%8d %s'%(v,k)) for k,v in sorted(C.items())]
for k,v in why.most_common(25): print('  ',v,k)
