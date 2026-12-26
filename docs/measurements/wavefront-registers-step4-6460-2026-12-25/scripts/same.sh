#!/bin/bash
# same.sh A B: whether two drivers write the same objects for all corpora's units at -O2
S=/tmp/claude-0/s/038137940478/scratchpad/step4; cd $S; python3 -B - "$@" <<'P'
import sys,subprocess,hashlib,os,tempfile,collections,concurrent.futures as cf
from units import units
def one(u):
    c,cwd,fl,f=u; h=[]
    for d in sys.argv[1:3]:
        o=tempfile.mktemp(suffix='.o',dir='/dev/shm'); r=subprocess.run([d,'-O2']+fl+['-c',f,'-o',o],cwd=cwd,capture_output=True)
        h.append(hashlib.sha256(open(o,'rb').read()).hexdigest() if r.returncode==0 else 'exit %d'%r.returncode)
        if os.path.exists(o): os.unlink(o)
    return c,f,h
T=collections.Counter(); bad=[]
with cf.ThreadPoolExecutor(4) as ex:
    for c,f,h in ex.map(one,units()):
        T[c]+=1; T['no object']+=h[0].startswith('exit')
        if h[0]!=h[1]: bad.append((c,f.split('/')[-1]))
print(dict(T),'different objects:',len(bad),bad[:12])
P
