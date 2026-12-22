# fuzzb.py OLD NEW SEED BATCHES: random files, six to a process; both compilers must agree on every object, the exit status and the messages.
import sys,os,subprocess,shutil
code=open(os.path.dirname(os.path.abspath(__file__))+'/fuzz.py').read().split('ok=bad=fail=0')[0]; batches=int(sys.argv[4]); sys.argv[4]='0'; exec(code)
D0=D+'b'; bad=0; objs=0; opts=[[],['-O0'],['-w','-std=c11'],['-fvisibility=hidden']]
for n in range(batches):
    r=[]
    fs=['f%d.c'%k for k in range(6)]
    texts=[src(R.random()<.12) for _ in fs]; o=R.choice(opts)
    if R.random()<.5: texts[3]=texts[0]; texts[5]=texts[1]+'\n'+texts[1].replace('T','U').replace(' f',' g').replace(' d',' e').replace(' o',' q')
    for w,b in (('a',old),('b',new)):
        d=D0+'/'+w; shutil.rmtree(d,ignore_errors=True); os.makedirs(d)
        for f,t in zip(fs,texts): open(d+'/'+f,'w').write(t)
        p=subprocess.run([b]+o+['-c']+fs,cwd=d,capture_output=True,timeout=30)
        r.append((p.returncode,p.stderr.replace(b.encode(),b'CC').replace(d.encode(),b'D'),{f:open(d+'/'+f,'rb').read() for f in sorted(os.listdir(d)) if f.endswith('.o')}))
    objs+=len(r[0][2])
    if r[0]!=r[1]:
        bad+=1; k=D0+'/diff%d'%n; shutil.rmtree(k,ignore_errors=True); shutil.copytree(D0+'/b',k)
        if bad<=3: print(k,o,r[0][0],r[1][0],r[0][1][-150:],r[1][1][-150:],[f for f in fs if r[0][2].get(f[:-1]+'o')!=r[1][2].get(f[:-1]+'o')])
print('seed %d: %d batches, %d objects, %d differ'%(seed,batches,objs,bad))
