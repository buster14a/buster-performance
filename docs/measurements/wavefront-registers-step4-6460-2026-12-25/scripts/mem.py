import subprocess,sys
sys.path.insert(0,'/tmp/claude-0/s/038137940478/scratchpad/step4'); from units import units
S='/tmp/claude-0/s/038137940478/scratchpad/step4/'
for c,cwd,fl,f in units():
    n=f.split('/')[-1]
    if n not in ('raddbg_main.c','lnk.c','sqlite3.c','radbin_main.c'): continue
    print('==',n)
    for d in sys.argv[1:]:
        r=subprocess.run([S+d,'-O2']+fl+['-c',f,'-o','/dev/shm/x.o'],cwd=cwd,capture_output=True,text=True).stderr.split('\n'); R=[]; 
        for l in r:
            p=l.split()
            if p and p[0]=='FN': R.append([int(x) for x in p[1:]])
            elif p and p[0]=='EM': R[-1]+=[int(p[1])]
        R=[x+[0] if len(x)<5 else x for x in R]; R.sort(key=lambda x:-max(x[2],x[4]))
        print(d,' '.join('| %d ops: B2 peak %.2f MiB, left %.2f, emission %.2f'%(x[1],x[2]/2**20,x[3]/2**20,x[4]/2**20) for x in R[:3]))
