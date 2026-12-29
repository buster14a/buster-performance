import random,subprocess,sys,os
base,new,clang=sys.argv[1:4]; D='/dev/shm/commas'; os.makedirs(D,exist_ok=True)
def e(r,d):
    if d<=0 or r.random()<0.25: return r.choice(['a','b','c','v[1]','3','w[a & 3]','g','s.x'])
    k=r.randrange(13); x=lambda: e(r,d-1)
    return [lambda:f'({x()}, {x()})',lambda:f'({x()} ? {x()}, {x()} : {x()})',lambda:f'{x()} ? {x()}, {x()} : {x()}',lambda:f'v[{x()}, {x()} & 3]',lambda:f'f2({x()}, {x()})',lambda:f'fv({x()}, {x()}, {x()})',
      lambda:f'v[({x()}) & 3]',lambda:f'({x()} + {x()})',lambda:f'(int)sizeof((int[]){{ {x()}, {x()} }})',lambda:f'({{ int q = {x()}, z = {x()}; q + z; }})',lambda:f'((struct s){{ {x()}, {x()} }}).x',lambda:f'(a ? {x()} : {x()})',lambda:f'({x()} ? : {x()})'][k]()
def stmt(r,i):
    x=lambda: e(r,3); n=r.randrange(1,20)
    return r.choice([lambda:f'r += fv({", ".join(x() for _ in range(n))});',lambda:f'r += f2({x()}, {x()});',lambda:f'{{ int l[] = {{ {", ".join(x() for _ in range(n))} }}; r += sizeof(l) + l[0]; }}',lambda:f'{{ int l1 = {x()}, l2 = {x()}, l3[2] = {{ {x()} }}; r += l1 + l2 + l3[1]; }}',
      lambda:f'{{ struct s t = {{ {x()}, {x()} }}; r += t.x; }}',lambda:f'r += inl({x()}, {x()});',lambda:f'for (int i = {x()}, k = {x()}; i < 1; i++, k++) r += k;',lambda:f'{{ __auto_type u = {x()}; r += u; }}'])()
H='struct s { int x, y; }; extern int v[4], w[4], g; extern struct s s; int fv(int, ...); int f2(int, int); static inline __attribute__((always_inline)) int inl(int p, int q) { return p * 3 + q; }\n'
seed=int(sys.argv[4]); N=int(sys.argv[5]); r=random.Random(seed); tot=bad=0
for u in range(N):
    fs=[f'int t{i}(int a, int b, int c) {{ int r = 0; {stmt(r,i)} return r; }}' for i in range(100)]
    p=f'{D}/c{seed}_{u}.c'
    open(p,'w').write(H+'\n'.join(fs)+'\n')
    q=subprocess.run([clang,'-w','-ferror-limit=0','-fsyntax-only',p],capture_output=True,text=True)
    wrong={int(l.split(':')[1])-2 for l in q.stderr.split('\n') if ': error:' in l}
    fs=[f for i,f in enumerate(fs) if i not in wrong]; open(p,'w').write(H+'\n'.join(fs)+'\n'); tot+=len(fs)
    for fl in ([],):
        x=subprocess.run([base,'-w',*fl,'-c',p,'-o',p+'.b'],capture_output=True); y=subprocess.run([new,'-w',*fl,'-c',p,'-o',p+'.n'],capture_output=True)
        same=x.returncode==y.returncode and x.stderr==y.stderr and (x.returncode or open(p+'.b','rb').read()==open(p+'.n','rb').read())
        if not same or x.returncode: bad+=not same; print(p,x.returncode,y.returncode,x.stderr[:200],y.stderr[:200]) if (not same or u<2) else None
print(seed,tot,'functions',bad,'files differ')
