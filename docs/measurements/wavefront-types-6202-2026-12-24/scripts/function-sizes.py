import subprocess,re,sys,collections,glob
def sz(b):
    d={}
    for l in subprocess.run(['llvm-nm','-S','--defined-only',b],capture_output=True,text=True).stdout.splitlines():
        p=l.split()
        if len(p)==4 and p[2] in 'tT': d[re.sub(r'\.\d+$','',p[3])]=(int(p[1],16),int(p[0],16))
    return d
def cyc(R,u,a):
    c=collections.Counter()
    for f in glob.glob(f'{R}/{u}.cycles.{a}.p*.txt'):
        for l in open(f):
            m=re.match(r'\s*[\d.]+%\s+(\d+)\s+(\S+)\s+\[(.)\] (\S+)',l)
            if m and m.group(2).startswith(a+'-p'): c[re.sub(r'\.\d+$','',m.group(4))]+=int(m.group(1))
    return c
a,b=sz(sys.argv[1]),sz(sys.argv[2]); c=cyc(sys.argv[3],sys.argv[4],sys.argv[5]); T=sum(c.values())
print('functions',len(a),len(b),'bytes',sum(x[0] for x in a.values()),sum(x[0] for x in b.values()))
g=[(b.get(k,(0,0))[0]-a.get(k,(0,0))[0],k) for k in set(a)|set(b)]
hot=[x for x in g if c[x[1]]>T*0.001]
print('functions with over 0.1%% of cycles: bytes %+d'%sum(x[0] for x in hot), len(hot))
for d,k in sorted(hot,key=lambda x:-abs(x[0]))[:26]: print(f'  {d:+6d} of {a.get(k,(0,0))[0]:6d} {100*c[k]/T:5.2f}% {k}')
