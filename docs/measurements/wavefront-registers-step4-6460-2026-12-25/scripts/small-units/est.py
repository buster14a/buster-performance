# est.py DRIVER: per corpus, each function's memory against what the two estimates give
import subprocess,sys,collections
sys.path.insert(0,'/tmp/claude-0/s/038137940478/scratchpad/step4'); from units import units
S='/tmp/claude-0/s/038137940478/scratchpad/step4/'; M=2**20
G=collections.defaultdict(list)
for c,cwd,fl,f in units(): G[c].append((cwd,fl,f))
hp=lambda e: ((e+M)//(2*M))*2 if e>=M else 0
for c in G:
    R=[]; U=[]
    for cwd,fl,f in G[c]:
        r=subprocess.run([S+sys.argv[1],'-O2']+fl+['-c',f,'-o','/dev/shm/x.o'],cwd=cwd,capture_output=True,text=True,errors='replace').stderr.split('\n')
        for l in r:
            p=l.split()
            if not p: continue
            if p[0]=='UN': U.append([f.split('/')[-1]]+[int(x) for x in p[1:]])
            elif p[0]=='FN': R.append([f.split('/')[-1]]+[int(x) for x in p[1:]]+[0,0])
            elif p[0]=='EM': R[-1][5]=int(p[1])
            elif p[0]=='EN': R[-1][6]=int(p[1])
    R.sort(key=lambda x:-max(x[3],x[5],x[6]))
    print('== %s: %d units, %d functions; the longest list of tokens %d, x320 = %.2f MiB -> huge to %d MiB'%(c,len(U),len(R),max(u[1] for u in U),max(u[1] for u in U)*320/M,hp(max(u[1] for u in U)*320)))
    for x in R[:5]: print('   %-14s %6d rows, %6d ops: B2 %5.2f, emission %5.2f, encoder %5.2f MiB; rows x640 = %5.2f -> huge to %d'%(x[0],x[1],x[2],x[3]/M,x[5]/M,x[6]/M,x[1]*640/M,hp(x[1]*640)))
    big=[x for x in R if max(x[3],x[5],x[6])>=M//4]
    if big: q=sorted(max(x[3],x[5],x[6])/x[1] for x in big); print('   bytes a row at most, functions over 256 KiB: %d of them, %.0f to %.0f, middle %.0f'%(len(q),q[0],q[-1],q[len(q)//2]))
