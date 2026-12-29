# allparts.py TREE BITCODE DUMP-PREFIX ROUNDS NUMBER...: every part of the four units: its functions' estimated cost, optimized and optnone apart, the
# bodies that it reads from other parts, and the CPU time of its command.
import collections,os,re,subprocess,sys
sys.argv,args=[sys.argv[0],sys.argv[1],'-','-','1'],sys.argv; src=open(os.path.dirname(os.path.abspath(__file__))+'/parttime.py').read()
exec(src[:src.index('for n in map(int,sys.argv[5:])')])
tree,clean,dump,rounds=args[1:4]+[int(args[4])]; T=os.environ['DUMP_TOOL']
for n in map(int,args[5:]):
    jobs=[]; dirs=[]
    for u in U:
        d='/dev/shm/a-%d-%d-%s'%(os.getpid(),n,u); os.makedirs(d); dirs.append(d); r=subprocess.run([T,'%s/%s.bc'%(clean,u),'8',d]+O+[str(n)],capture_output=True,text=True); F={}
        for l in r.stderr.splitlines():
            w=l.split()
            if w and w[0]=='F': F[int(w[1])]=(int(w[6]),w[7]=='1',w[8]=='1',int(w[10]),[int(x) for x in w[12:]])
        for p in range(8):
            own=[i for i,e in F.items() if e[3]==p]; seen=set(own); todo=[i for i in own if not F[i][1]]; imp=0
            while todo:
                for c in F[todo.pop()][4]:
                    if c in F and c not in seen and F[c][2]: seen.add(c); todo.append(c); imp+=F[c][0]
            jobs.append((u,'%s/part%d.bc'%(d,p),n,p,sum(F[i][0] for i in own if not F[i][1]),sum(F[i][0] for i in own if F[i][1]),imp))
    with f.ThreadPoolExecutor(4) as p: t=list(p.map(cpu,[j[:2] for j in jobs]))
    for j,x in zip(jobs,t): print(j[2],j[0],j[3],j[4],j[5],j[6],'%.3f'%x,flush=True)
    subprocess.run(['rm','-rf']+dirs)
