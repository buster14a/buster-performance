# again_batch.py BINDIR [N]: units of again_matrix in one process, twice and in two orders, against the object that each gives alone
import sys,subprocess,random,os
src=open('/root/t4/again_matrix.py').read().split("keys=[k for k in")[0]; B=sys.argv[1]; N=int(sys.argv[2]) if len(sys.argv)>2 else 400; sys.argv=['x',B]; exec(src)
K=[k for k in itertools.product(list(T)+list(TO),F,C)]; random.seed(5); random.shuffle(K)
W='/dev/shm/ab'; subprocess.run(['rm','-rf',W]); [os.makedirs(W+'/'+d) for d in('s','a','b')]
for drv in (['buster-cc'],['buster-opt','--wf-opt','-O2'],['buster-opt','--wf-opt','-O0']):
    names=[]
    for i,k in enumerate(K[:N*2]):
        n='u%04d'%i; open(W+'/s/'+n+'.c','w').write(unit(*k))
        if subprocess.run([B+'/'+drv[0]]+drv[1:]+['-w','-c',W+'/s/'+n+'.c','-o',W+'/a/'+n+'.o'],capture_output=True).returncode==0: names.append(n)
    names=names[:N]; bad=0
    for order in (names, names[::-1]):
        subprocess.run('rm -f '+W+'/b/*.o',shell=True)
        r=subprocess.run([B+'/'+drv[0]]+drv[1:]+['-w','-c']+[W+'/s/'+n+'.c' for n in order],cwd=W+'/b',capture_output=True,text=True)
        d=[n for n in names if not os.path.exists(W+'/b/'+n+'.o') or open(W+'/b/'+n+'.o','rb').read()!=open(W+'/a/'+n+'.o','rb').read()]
        bad+=len(d); print(drv,len(names),'units, exit',r.returncode,len(d),'differ',d[:4],r.stderr[:200])
