# rss2.py DRIVER...: peak memory in KiB and page faults of the units, each corpus in one process
import subprocess,os,sys
sys.path.insert(0,'/tmp/claude-0/s/038137940478/scratchpad/step4')
from units import units
S='/tmp/claude-0/s/038137940478/scratchpad/step4/'; D=sys.argv[1:]; G={}
for c,cwd,fl,f in units():
    k=(c if c!='rad' and c!='sqlite' else f.split('/')[-1],cwd,tuple(fl)); G.setdefault(k,[]).append(f)
print('%-16s'%'',' '.join('%18s'%d for d in D))
for (c,cwd,fl),F in G.items():
    row=[]
    for d in D:
        os.makedirs('/dev/shm/r2',exist_ok=True); one=len(F)==1
        a=[S+d,'-O2']+list(fl)+['-c']+F+(['-o','/dev/shm/r2/x.o'] if one else [])
        p=subprocess.Popen(a,cwd=cwd if one else '/dev/shm/r2',stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL); _,st,ru=os.wait4(p.pid,0); p.returncode=0; row.append('%d %d%s'%(ru.ru_maxrss,ru.ru_minflt,'' if st==0 else '!'))
    if len(F)>1 or c.endswith('.c'): print('%-16s'%('%s (%d)'%(c[:10],len(F))),' '.join('%18s'%x for x in row))
subprocess.run(['rm','-rf','/dev/shm/r2'])
