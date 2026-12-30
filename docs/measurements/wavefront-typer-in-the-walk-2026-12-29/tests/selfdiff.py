# selfdiff.py UNIT A B: own instructions by function, largest differences
import subprocess,sys,re,bisect
S='/tmp/claude-0/s/848741719886/scratchpad/'; u=sys.argv[1]
def run(d):
    sy=sorted((int(l.split()[0],16),l.split()[2]) for l in subprocess.run(['nm',S+d+'/buster-cc'],capture_output=True,text=True).stdout.split('\n') if len(l.split())==3 and l.split()[1] in 'tTwW'); ad=[x[0] for x in sy]
    o='/dev/shm/sd.%s.%s'%(d.replace('/','_'),u)
    subprocess.run(['valgrind','--tool=callgrind','--callgrind-out-file='+o,S+d+'/buster-cc','-w','-c',S+'pf9/%s.i'%u,'-o',o+'.o'],stderr=subprocess.PIPE)
    names={}; self={}; cur=None; pend=False
    for l in open(o):
        l=l.rstrip('\n')
        if l.startswith('fn=') or l.startswith('cfn='):
            m=re.match(r'c?fn=\((\d+)\)(?: (.*))?$',l)
            if m[2]:
                n=m[2].split("'")[0]
                if n.startswith('0x'): i=bisect.bisect_right(ad,int(n,16))-1; n=sy[i][1] if i>=0 else n
                names[m[1]]=n
            if l[0]=='f': cur=names[m[1]]
        elif l.startswith('calls='): pend=True
        elif l and (l[0].isdigit() or l[0] in '+-*'):
            if pend: pend=False
            else: self[cur]=self.get(cur,0)+int(l.split()[-1])
    subprocess.run('rm -f %s*'%o,shell=True); return self
from concurrent.futures import ThreadPoolExecutor
with ThreadPoolExecutor(2) as ex: a,b=ex.map(run,sys.argv[2:4])
d=sorted(((b.get(k,0)-a.get(k,0),k) for k in set(a)|set(b)),key=lambda x:-abs(x[0]))
print(u,sum(a.values()),sum(b.values())); 
for x,k in d[:22]: print('%10d %s (%d -> %d)'%(x,k,a.get(k,0),b.get(k,0)))
