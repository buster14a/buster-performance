import subprocess,re,sys,collections
S='/tmp/claude-0/s/828884553907/scratchpad/pgo/'
def load(b,u):
    t=subprocess.run(['/usr/lib/llvm-23/bin/llvm-profdata','show','--all-functions','--counts',f'{S}{b}.{u}.profdata'],capture_output=True,text=True).stdout
    c=collections.Counter(); e=collections.Counter(); f=None
    for l in t.splitlines():
        m=re.match(r'  (\S.*):$',l)
        if m and m.group(1) not in('Counters',): f=re.sub(r'^.*[;:]','',m.group(1)); continue
        m=re.match(r'\s+Block counts: \[(.*)\]',l)
        if m and f: v=[int(x) for x in m.group(1).split(',') if x.strip()]; c[f]+=sum(v); e[f]+=v[0] if v else 0
    return c,e
a,b=sys.argv[1:3]
for u in sys.argv[4:]:
    (A,_),(B,_)=load(a,u),load(b,u); ta,tb=sum(A.values()),sum(B.values())
    print(f'{u}: blocks {ta} -> {tb} ({100*(tb/ta-1):+.2f}%)'); k=sorted(set(A)|set(B),key=lambda f:-(B[f]-A[f])); n=int(sys.argv[3])
    print('  +',' '.join(f'{f}:{B[f]-A[f]:+d}' for f in k[:n])); print('  -',' '.join(f'{f}:{B[f]-A[f]:+d}' for f in k[::-1][:n]))
