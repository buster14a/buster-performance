#!/bin/bash
# stay.sh BUILD ROW [UNIT]: what a stay of a code line in L1I runs
. /root/w.env; python3 - $1 $2 ${3:-0} <<'E'
import sys,os,subprocess
W=os.environ['WF_SCRATCH']; b,c,u=sys.argv[1:4]; rd=lambda e:open(f'{W}/args/{c}.{e}','rb').read()
fl=[x.decode() for x in rd('flags').split(b'\0')[:-1]]; un=[x.decode() for x in rd('units').split(b'\0')[:-1]]; cwd=rd('cwd').decode() or '/'
o=f'/dev/shm/stay.{b}.{c}'; r=subprocess.run([W+'/sde/kit/pinkit/pin','-t',W+'/pmu/obj-intel64/stay.so','-o',o,'--',f'{W}/bin/{b}/buster-cc']+fl+[un[int(u)],'-o',f'/dev/shm/stay.{b}.{c}.o'],capture_output=True,cwd=cwd)
print(b,c,r.returncode,open(o).read().strip())
E
