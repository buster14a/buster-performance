import subprocess,os,sys,concurrent.futures as cf
S='/tmp/claude-0/s/044765836380/scratchpad'; W=S+'/cv2'
pre='''typedef int N __attribute__((vector_size(16))); typedef int H __attribute__((vector_size(8))); typedef float F __attribute__((vector_size(16))); typedef __int128 Q; typedef double D1 __attribute__((vector_size(8)));
struct S { int a; }; union U { int a; H h; }; int ti(int); int tl(long); int tc(char); int ts(short); int tb(_Bool); int tp(void*); int td(double); int tq(Q); int ti2(int, int); int tid(int, double); int tdi(double, int); int tcd(char, double); int t7(int,int,int,int,int,int,int); int t7l(int,int,int,int,int,int,long); int va(int, ...); int kr(); int tH(H); int tN(N); int none(void);
static inline __attribute__((always_inline)) int ai(int x) { return x; } static inline __attribute__((always_inline)) int al(long x) { return x; }
H gh; N gn; struct P { N n; H h; long l; int i; }; long gl;
'''
vals=['v','h','(v)','v + v','h + h','p->n','p->h','gn','gh','s','u','c','ld','p->i','l','q','(long)h','(H)l','(Q)v','(N)q','x','v[1]','h[0]','d1','(D1)l']
T=['__int128', 'long double', 'float', 'double', 'char', '_Bool', 'int*', 'int', 'long']
ctx=[]
for t in T:
    ctx+=[f'{t} z = @; return !!z;',f'{t} z = {{ @ }}; return !!z;',f'{t} z; z = @; return !!z;',f'{t} z[2] = {{ 0, @ }}; return !!z[1];',f'struct {{ int k; {t} m; }} z = {{ 1, @ }}; return !!z.m;',f'struct {{ int k; {t} m; }} z = {{ .m = @ }}; return !!z.m;',f'struct {{ int k; {t} m; }} z; z.m = @; return !!z.m;',f'return ((struct {{ {t} m; }}){{ @ }}).m != 0;',f'return !!({t}){{ @ }};',f'for ({t} z = @; g; ) return !!z; return 0;',f'return aa{T.index(t)}(@);',f'{t} (*fq)({t}) = 0; return !!fq(@);']
ctx+=['return p + @ != 0;','return -@ != 0;','if (@) return 1; return 0;','while (@) g++; return g;','return g ? 1 : @;','return g + @;','return @ < 1;','switch (@) { default: return 1; }','int k[@]; return sizeof k;','return g << @;','g += @; return g;','return g ? @ : @;','return __builtin_expect(@, 1);','return __builtin_popcount(@);','return __builtin_abs(@);','return @ == @;','return !@;','return ~@;','g = @, 1; return g;','return __atomic_fetch_add(&gl, @, 5);','__atomic_store_n(&gl, @, 5); return 1;']
pre+=''.join(f'static inline __attribute__((always_inline)) int aa{i}({t} x) {{ return !!x; }}\n' for i,t in enumerate(T))
rows=[(c,v) for c in ctx for v in vals]
def one(i):
    c,v=rows[i]; n=f'{W}/c{i}.c'
    open(n,'w').write(pre+f'int f(N v, H h, int g, struct S s, union U u, struct P* p, long l, Q q, F x, D1 d1, _Complex double c, long double ld) {{ {c.replace("@",v)} }}\nlong f2(H h) {{ return 1; }}\n')
    r=[]
    for cmd in (['clang','-w','-std=gnu17','-Wno-everything','-Wno-error'],['gcc','-w','-std=gnu17','-fpermissive'],[S+'/st/cc.main'],[S+'/dev0/buster-cc'],[S+'/dev0/buster-opt','--wf-opt','-O2']):
        x=subprocess.run(cmd+['-c',n,'-o',n[:-2]+'.o'],capture_output=True,text=True); r.append((x.returncode!=0, next((l for l in x.stderr.split('\n') if 'error' in l),'')))
    return i,r
import collections
C=collections.Counter(); out=[]
with cf.ThreadPoolExecutor(5) as e:
    for i,r in e.map(one,range(len(rows))):
        a=[x[0] for x in r]; k=lambda w:('same' if a[0]==w else 'accepts, clang refuses' if a[0] else 'refuses, clang accepts')
        C['main',k(a[2])]+=1; C['cc',k(a[3])]+=1; C['opt',k(a[4])]+=1
        if a[0]!=a[3] or a[3]!=a[4]: out.append((rows[i],['ref' if q else 'ok' for q in a],r[3][1].split('error:')[-1][:70]))
print(len(rows),dict(C))
g=collections.defaultdict(list)
for (c,v),a,m in out: g[c,tuple(a),m].append(v)
for (c,a,m),vs in g.items(): print(' '.join(a),'|',c,'|',', '.join(vs),'|',m)
