import subprocess,collections,bisect,sys,os,glob,json
O='/dev/shm/claude-5573-prof/'; D=os.path.expanduser('~/buster-fast-bench/claude-5573-sweep-788cc3b9bb48d449/')
P=['p0','p528','p1056','p1584','p2112','p2640','p3168','p3696']; out={}
for a in('base','head'):
    for p in P:
        syms=[]
        for l in subprocess.run(['nm','-n',f'{D}{a}/{p}/buster-cc'],capture_output=True,text=True).stdout.splitlines():
            t=l.split()
            if len(t)==3 and t[1] in 'tTwW': syms.append((int(t[0],16),t[2]))
        ad=[x[0] for x in syms]; c=collections.Counter(); n=0
        for f in sorted(glob.glob(f'{O}{a}.{p}.*.data')):
            r=subprocess.run(['perf','script','-i',f,'-F','comm,ip'],capture_output=True,text=True).stdout; n+=1
            for l in r.splitlines():
                t=l.split()
                if len(t)>=2 and t[-2].startswith('buster-cc'):
                    ip=int(t[-1],16); i=bisect.bisect_right(ad,ip)-1
                    c[syms[i][1] if 0<=i and ip<ad[-1]+65536 else 'other']+=1
        out[a+'.'+p]=[n,dict(c)]
print(json.dumps(out))
