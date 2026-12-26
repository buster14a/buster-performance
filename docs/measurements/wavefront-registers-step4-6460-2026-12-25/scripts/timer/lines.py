# lines.py BINARY SAMPLES [FUNCTION...]: milliseconds a round by function, or by source line within functions
import sys,subprocess,collections,bisect
B,F=sys.argv[1:3]; W=sys.argv[3:]
L=open(F).read().split('\n'); ms=float(L[0].split()[1]); A=collections.Counter(int(x,16) for x in L[1:] if x); N=sum(A.values()); u=ms*2600/N  # K cycles a sample at 2.6 GHz
syms=sorted((int(a,16),n) for a,t,n in (x.split() for x in subprocess.run(['nm',B],capture_output=True,text=True).stdout.splitlines() if len(x.split())==3) if t in 'tT'); K=[s[0] for s in syms]
f=lambda a: syms[bisect.bisect_right(K,a)-1][1]
C=collections.Counter()
for a,c in A.items(): C[f(a)]+=c
print('%.1f K cycles a round in %d samples'%(ms*2600,N))
if not W:
    for n,c in C.most_common(45): print('%-44s %8.0f K'%(n,c*u))
else:
    want=[a for a in A if f(a) in W]; r=subprocess.run(['addr2line','-e',B],input='\n'.join(hex(a) for a in want),capture_output=True,text=True).stdout.splitlines(); D=collections.Counter()
    for a,l in zip(want,r): D[(l.split('/')[-1].split(' ')[0])]+=A[a]
    src={}
    for l,c in sorted(D.items(),key=lambda x:(x[0].split(':')[0],int(x[0].split(':')[1]) if x[0].split(':')[1].isdigit() else 0)):
        if c*u<18: continue
        fn,no=l.split(':'); p=subprocess.run('find %s/../src -name %s'%(B.rsplit('/',1)[0],fn),shell=True,capture_output=True,text=True).stdout.split()
        if p and fn not in src: src[fn]=open(p[0]).read().split('\n')
        print('%7.0f K  %5s  %s'%(c*u,no,src[fn][int(no)-1].strip()[:170] if fn in src and no.isdigit() else l))
