# parttime.py TREE EDITS EDIT ROUNDS NUMBER...: for each --deal number the parts that EDIT makes the optimizer do again (their bitcode differs from the
# clean split's), each with its estimated cost, its bitcode's size and the CPU time of its own command from the build, the least of ROUNDS.
import concurrent.futures as f,hashlib,os,re,resource,shlex,subprocess,sys,time
tree,edits,edit,rounds=sys.argv[1:4]+[int(sys.argv[4])]; tree=os.path.abspath(tree); U=['main','main_unit_link','main_unit_executable','main_unit_dynamic']; B=tree+'/build/cmake/znver5'
O='--import 100 --anchor 24 --cohere 150000 --spread 2 --tests-optnone --report --deal'.split()
def command(u):
    w=shlex.split(subprocess.run(['ninja','-f','build-Develop.ninja','-t','commands','Develop/parts/%s/part1.o'%u],cwd=B,capture_output=True,text=True,check=True).stdout.splitlines()[-1])
    assert w[0]=='cd' and w[2]=='&&' and '&&' not in w[3:]; return w[3:] # its directory is B
C={u:command(u) for u in U}
def split(n,e,u):
    d='/dev/shm/t-%d-%d-%s-%s'%(os.getpid(),n,e,u); os.makedirs(d); r=subprocess.run([B+'/codegen-tools/presplit','%s/%s/%s.bc'%(edits,e,u),'8',d]+O+[str(n)],capture_output=True,text=True); assert r.returncode==0,r.stderr[-300:]
    return d,[int(x) for x in re.findall(r'part \d+: \d+ definitions, cost (\d+)',r.stderr)]+[0]
def cpu(j):
    u,part=j; line=[x.replace('part1.','out.') if x.endswith('part1.o') else x for x in C[u]]; at=[i for i,x in enumerate(line) if x.endswith('part1.bc')]; assert len(at)==1,line; line[at[0]]=part
    line=[part+'.o' if x.endswith('out.o') else x for x in line]; best=9e9
    for _ in range(rounds):
        p=subprocess.Popen(line,cwd=B,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE); _,s,r=os.wait4(p.pid,0); assert s==0,p.stderr.read()[-300:]; best=min(best,r.ru_utime+r.ru_stime)
    return best
for n in map(int,sys.argv[5:]):
    jobs=[]; dirs=[]
    for u in U:
        if not os.path.exists('%s/%s/%s.bc'%(edits,edit,u)): continue
        a,_=split(n,'clean',u); b,c=split(n,edit,u); dirs+=[a,b]; h=lambda d,i:hashlib.sha256(open('%s/part%d.bc'%(d,i),'rb').read()).digest()
        jobs+=[(u,'%s/part%d.bc'%(b,i),c[i],i) for i in range(9) if h(a,i)!=h(b,i)]
    with f.ThreadPoolExecutor(4) as p: t=list(p.map(cpu,[j[:2] for j in jobs]))
    for (u,q,c,i),x in zip(jobs,t): print('part',n,u,i,'cost',c,'bytes',os.path.getsize(q),'cpu %.3f'%x)
    print(n,edit,'parts',len(jobs),'cost',sum(j[2] for j in jobs),'bytes',sum(os.path.getsize(j[1]) for j in jobs),'cpu %.2f largest %.2f'%(sum(t),max(t or [0])),flush=True); subprocess.run(['rm','-rf']+dirs)
