#!/usr/bin/env python3
# ldbench.py INPUT LANES ROUNDS RAW: whole buster-ld processes, base, head and base again (same), 4 fresh copies an arm, each
# round in a shuffled order, the output removed before each link. LANES 0 is buster-ld's own choice. Prints every arm's mean
# of its copies' median wall and CPU times, the ratio to base and the copies' spread. All arms' outputs must be equal.
import sys,os,time,shlex,random,shutil,statistics as st,hashlib,collections
inp,lanes,rounds,raw=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),os.path.abspath(sys.argv[4])
R=os.path.expanduser('~/buster-fast-bench/5827-claude'); D='/dev/shm/5827-claude/ld'; shutil.rmtree(D,True); os.makedirs(D)
os.chdir(R+'/ldin'); cmd=shlex.split(open(inp+'.cmd').read())[1:]
arms={'base':'bin-base','head':'bin-head','same':'bin-base'}; bins=[]
for a,b in arms.items():
    for c in range(4):
        p='%s/%s%d'%(D,a,c); shutil.copyfile('%s/%s/buster-ld'%(R,b),p); os.chmod(p,0o755); bins.append((a,c,p))
if lanes==1: os.sched_setaffinity(0,{2})
null=os.open('/dev/null',os.O_RDWR); random.seed(5827); T=collections.defaultdict(list); H=set(); out=D+'/out'
args=[out if x=='OUT' else x for x in cmd]+(['--lanes=%d'%lanes] if lanes else [])
f=open(raw,'w'); f.write('round\tarm\tcopy\twall_ns\tuser_us\tsys_us\n'); start=time.time()
for r in range(-2,rounds):
    order=bins[:]; random.shuffle(order)
    for a,c,p in order:
        if os.path.exists(out): os.unlink(out)
        t=time.perf_counter_ns(); pid=os.posix_spawn(p,[p]+args,{'PATH':'/usr/bin'},file_actions=[(os.POSIX_SPAWN_DUP2,null,1)]); _,s,u=os.wait4(pid,0); w=time.perf_counter_ns()-t
        if s: sys.exit('%s%d failed: %d'%(a,c,s))
        if r==-2: H.add(hashlib.sha256(open(out,'rb').read()).hexdigest()[:16])
        if r>=0: f.write('%d\t%s\t%d\t%d\t%d\t%d\n'%(r,a,c,w,u.ru_utime*1e6,u.ru_stime*1e6)); T[a,c].append((w/1e6,(u.ru_utime+u.ru_stime)*1e3))
if len(H)!=1: sys.exit('outputs differ: %s'%H)
m={a:[[st.median(x[i] for x in T[a,c]) for c in range(4)] for i in (0,1)] for a in arms}
b=[st.mean(m['base'][i]) for i in (0,1)]
print('%-7s lanes %d  %s'%(inp,lanes,'  '.join('%s %.3f ms x%.4f spread %.1f%% cpu %.2f ms x%.3f'%(a,st.mean(m[a][0]),st.mean(m[a][0])/b[0],100*(max(m[a][0])/min(m[a][0])-1),st.mean(m[a][1]),st.mean(m[a][1])/b[1]) for a in arms)),' output %s  %.0fs'%(H.pop(),time.time()-start))
shutil.rmtree(D,True)
