# the same insertions into programs that run: what they print must stay
exec(open(__import__('os').environ['S']+'/tools/pragfuzz.py').read().split('def one(a):')[0])
def one(a):
    f,i,k=a; r=random.Random(seed*7919+k*131+int(hashlib.md5(f.encode()).hexdigest()[:6],16)); T=tok.findall(open(i,encoding='latin1').read()); n=len(T)
    mut=W+f'/r{k}_{os.path.basename(i)}.c'; cuts=sorted(set(r.randrange(n) for _ in range(r.choice([3,10,40,200,n])))); out=[]; q=0
    for x in cuts:
        out.append(' '.join(T[q:x])); q=x; out+=['#pragma GCC diagnostic '+r.choice(P) for _ in range(r.choice([1,1,2]))]
    out.append(' '.join(T[q:])); open(mut,'w',encoding='latin1').write('\n'.join(out)+'\n'); res=[]
    want=open(f+'.expected').read() if os.path.exists(f+'.expected') else ''
    for d in DR:
        e=W+f'/o/r{k}_{os.path.basename(i)}_{d[0]}'; os.makedirs(W+'/o',exist_ok=True)
        c=subprocess.run([D+'/'+d[0],*d[1:],'-w','-c',mut,'-o',e+'.o'],capture_output=True,text=True)
        if c.returncode: res.append((d[0],c.stderr.strip()[-150:])); continue
        if subprocess.run([CL,e+'.o','-lm','-o',e],capture_output=True).returncode: res.append((d[0],'link')); continue
        x=subprocess.run([e],capture_output=True,text=True,timeout=20,cwd=W)
        if x.returncode or x.stdout!=want: res.append((d[0],x.returncode,x.stdout[-80:]))
        os.remove(e); os.remove(e+'.o')
    if not res: os.remove(mut)
    return f,mut,res
prep=[(f,pre(f)) for f in files]; J=[(f,i,k) for f,i in prep if i for k in range(per)]
with F.ThreadPoolExecutor(4) as ex: R=list(ex.map(one,J))
b=[x for x in R if x[2]]; print(len(J),'variants of',len(files),'programs,',len(b),'differ')
for x in b[:12]: print(x[0].split('/')[-1],x[1],x[2])
