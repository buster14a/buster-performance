# facb.py OUT TREE PAD...: buster-cc of TREE for each line of OUT/design at each pad, as OUT/ARM.PAD, compiled and linked in one step, four at a time
import sys,subprocess,shlex,os
from concurrent.futures import ThreadPoolExecutor
out,tree=sys.argv[1:3]; pads=sys.argv[3:]; cl='/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang'
host=shlex.split(open(out+'/host').read()); fl=open(tree+'/src/buster/app/drivers.flags').read().split('\n')
get=lambda k:shlex.split(next(l[len(k)+1:] for l in fl if l.startswith(k+' ')))
F,L=get('buster-cc compile'),get('buster-cc link')
for p in pads: subprocess.run([cl,'-DWF_PAD_BYTES='+p,'-c','/home/user/buster/src/buster/tools/dev/pad.c','-o',f'{out}/pad{p}.o'],check=True)
def one(j):
    a,d,p=j
    r=subprocess.run([cl,*host,*F,*d,'-w','-DBUSTER_WF_HOT_PAD_BYTES='+p,'-Isrc',f'{out}/pad{p}.o','src/buster/app/cc.c','-o',f'{out}/{a}.{p}',*L],cwd=tree,capture_output=True,text=True)
    return f'{a} {p} '+('ok' if r.returncode==0 else 'FAILED '+next((l for l in r.stderr.split('\n') if 'error' in l),''))
J=[(l.split()[0],l.split()[1:],p) for p in pads for l in open(out+'/design') if l.strip()]
with ThreadPoolExecutor(4) as e:
    R=list(e.map(one,J))
print('\n'.join(r for r in R if not r.endswith('ok')),sum(r.endswith('ok') for r in R),'built')
