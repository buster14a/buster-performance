import subprocess,os,itertools,concurrent.futures as cf
S=os.path.dirname(os.path.abspath(__file__)); W=S+'/places'; os.makedirs(W,exist_ok=True)
A=['__attribute__((aligned(16)))','__attribute__((aligned(64), unused))','__attribute__((unused))']
# where the declaration stands: text with %s for the declarator list, how to take the addresses, and what x is
D=['int *@ x;','int a, @ x;','int a, *@ x;','int *@ *x;','int a, @ *x;','int (*@ x)[2];','int (@ x);','int a, @ x[2];','int *@ x[2];','int *@ const x;','int *a, *@ x, @ y;','int (*@ x)(int);','int a, @ (*x)(int);']
P={'file':'char c0; {d} char c1; int f(void){{ return (int)((unsigned long)&x % 64 % {m}); }}',
'static':'static char c0; static {d} int f(void){{ return (int)((unsigned long)&x % {m}) + (int)sizeof x * 100; }}',
'extern':'extern {d} int f(void){{ return (int)sizeof x; }}',
'local':'int f(void){{ char c; {d} return (int)((unsigned long)&x % {m}) + (int)sizeof x * 100 + 0 * (c = 1); }}',
'localstatic':'int f(void){{ static {d} return (int)((unsigned long)&x % {m}) + (int)sizeof x * 100; }}',
'member':'struct S {{ char c; {d} char e; }}; int f(void){{ return (int)sizeof(struct S) * 1000 + (int)__builtin_offsetof(struct S, x) * 10 + (int)sizeof(((struct S*)0)->x); }}',
'localmember':'int f(void){{ struct S {{ char c; {d} char e; }}; return (int)sizeof(struct S) * 1000 + (int)__builtin_offsetof(struct S, x); }}',
'for':'int f(void){{ for ({d}) {{ return (int)((unsigned long)&x % {m}) + (int)sizeof x * 100; }} return 1; }}',
'typedef':'typedef {d} struct S {{ char c; x *p; }}; int f(void){{ return (int)sizeof(x) * 100 + (int)_Alignof(x); }}',
'localtypedef':'int f(void){{ typedef {d} return (int)sizeof(x) * 100 + (int)_Alignof(x); }}'}
rows=[]
for a in A:
    m='16' if '16' in a else '64' if '64' in a else '4'
    for d in D:
        for p,t in P.items():
            dd=d.replace('@',a)
            if p=='for': dd=dd[:-1]+'; ;'
            if p=='for': dd=dd.replace('; ;',';;')
            rows.append((p,d,a[15:-2],t.format(d=dd,m=m)))
def one(i):
    n=f'{W}/{i}'; open(n+'.c','w').write(rows[i][3]+'\nint printf(const char*,...); int main(void){ printf("%d", f()); return 0; }\n'); out=[]
    for w,c in (('clang',['clang','-w']),('gcc',['gcc','-w']),('base',[S+'/final/base-cc']),('cc',[S+'/dev0/buster-cc']),('opt',[S+'/dev0/buster-opt','--wf-opt','-O2'])):
        r=subprocess.run(c+['-c',n+'.c','-o',n+'.o'],capture_output=True,text=True)
        if r.returncode: out.append('REF'+(r.stderr.strip()[-60:] if w=='cc' else '')); continue
        l=subprocess.run(['clang','-no-pie',n+'.o','-o',n+'.x'],capture_output=True)
        out.append(subprocess.run([n+'.x'],capture_output=True,text=True).stdout if l.returncode==0 else 'LINK')
    return out
import collections; c=collections.Counter()
with cf.ThreadPoolExecutor(6) as ex: res=list(ex.map(one,range(len(rows))))
for r,(k,g,b,cc,op) in zip(rows,res):
    q=lambda v:'ok' if v[:3]=='REF' and k=='REF' or v==k else 'refused' if v[:3]=='REF' else 'WRONG'
    for n,v in(('base',b),('cc',cc),('opt',op)): c[n,q(v)]+=1
    if q(cc)!='ok' or q(op)!='ok': print(r[:3],'clang',k,'gcc',g,'base',b,'cc',cc,'opt',op[:8])
print(len(rows),sorted(c.items()))
