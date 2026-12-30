import subprocess,sys,os,re,collections
W=os.environ['WF_SCRATCH']; b='jdbg'
def sim(texts,n,ways=1,maxlen=64):
    T=[[] for _ in range(n)]; hit=0; long_=0
    for t in texts:
        if len(t)>maxlen: long_+=1; continue
        r=T[hash(t)%n]
        if t in r: hit+=1; r.remove(t); r.insert(0,t)
        else: r.insert(0,t); del r[ways:]
    return hit/len(texts),long_/len(texts)
for c in sys.argv[1:]:
    if c.startswith('/'): r=subprocess.run([f'{W}/bin/{b}/buster-cc','-w','-c',c,'-o','/dev/shm/zz.o'],capture_output=True).stderr.decode('latin-1')
    else:
        fl=[x.decode() for x in open(f'{W}/args/{c}.flags','rb').read().split(b'\0')[:-1]]
        r=subprocess.run([f'{W}/bin/{b}/buster-cc']+fl+[f'/dev/shm/hh/only_{c}.c','-o','/dev/shm/zz.o'],capture_output=True).stderr.decode('latin-1')
    D=re.findall('HXH(.)\x01(.*?)\x01(.*?)\x01(.*?)\x01(.*?)\x02',r,flags=re.S)
    for K in 'PF':
        X=[d for d in D if d[0]==K]
        if not X: continue
        print(c,K,len(X))
        for i,n in ((1,'head'),(3,'params'),(4,'tail')):
            t=[d[i] for d in X]; print('   %-7s distinct %5d, empty %.2f, avg len %.0f;'%(n,len(set(t)),sum(not x.strip() for x in t)/len(t),sum(map(len,t))/len(t)),' '.join('%dx%d: %.3f'%(s,w,sim(t,s,w)[0]) for s,w in((32,1),(64,1),(128,1),(256,1),(32,2),(1024,2))),'longer than 64: %.3f'%sim(t,64)[1])
