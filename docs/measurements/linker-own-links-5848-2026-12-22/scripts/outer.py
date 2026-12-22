# outer.py INPUT SECONDS COPIES BUILD...: each link's wall time from outside and its own --time total, shuffled.
import os,sys,time,random,re,shutil,resource
os.chdir(os.path.expanduser('~/buster-fast-bench/5848-claude')); W=os.getcwd()
i,sec,k,*B=sys.argv[1:]; sec=float(sec); k=int(k); o=f'/dev/shm/5848-claude/{i}'; D=f'{W}/bin/outer'; os.makedirs(o,exist_ok=True); os.makedirs(D,exist_ok=True); os.makedirs('ot',exist_ok=True)
l=re.sub(rf'/dev/shm/5848-claude/{i}/[^\t]*\.out',o+'/one.out',open(f'lists/{i}.mt.list').readline().rstrip('\n')).split('\t')
F=[]
for b in B:
    for c in range(k): p=f'{D}/{b}-{c}'; shutil.copyfile(f'real/{b}',p); os.chmod(p,0o755); F.append((b,p))
os.sync(); random.seed(1); end=time.monotonic()+sec; n=0
with open(f'ot/{i}.tsv','w') as out:
    while time.monotonic()<end:
        random.shuffle(F)
        for b,p in F:
            r,w=os.pipe(); t=time.perf_counter_ns()
            pid=os.posix_spawn(p,[p,'--time']+l[4:],os.environ,file_actions=[(os.POSIX_SPAWN_DUP2,w,2),(os.POSIX_SPAWN_OPEN,1,'/dev/null',os.O_WRONLY,0)])
            os.close(w); _,st,u=os.wait4(pid,0); t=time.perf_counter_ns()-t; e=os.read(r,65536).decode(); os.close(r)
            m=re.search(r'link-foreign: ([\d.]+) ms',e); out.write(f'{n}\t{b}\t{p[-1]}\t{t/1e6:.4f}\t{m[1]}\t{st}\t{u.ru_utime*1e3:.2f}\t{u.ru_stime*1e3:.2f}\t{u.ru_minflt}\n'); time.sleep(.001)
        n+=1
shutil.rmtree(D); shutil.rmtree(o)
