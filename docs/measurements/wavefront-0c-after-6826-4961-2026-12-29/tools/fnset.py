#!/usr/bin/env python3
# fnset.py BIN OUT N: for N processes each of c-testsuite, musl and Lua, the functions they run, with the bytes they run of each (OUT, pickled), and what orders of the functions give
import sys,os,subprocess,importlib.util,pickle,bisect,struct
W=os.environ['WF_SCRATCH']; sp=importlib.util.spec_from_file_location('spmu',W+'/tools/spmu.py'); m=importlib.util.module_from_spec(sp); sp.loader.exec_module(m)
b=os.path.abspath(sys.argv[1]); out=sys.argv[2]; N=int(sys.argv[3])
S=[]
for l in subprocess.run(['nm','-n','-S',b],capture_output=True,text=True).stdout.split('\n'):
    p=l.split()
    if len(p)==4 and p[2] in 'tT': S.append((int(p[0],16),int(p[1],16),p[3]))
A=[s[0] for s in S]; D={}
for row in ('ctest220','musl1336','lua33'):
    fl,un,cwd=m.args(row); U=un[::max(1,len(un)//N)][:N]; D[row]=[]
    for u in U:
        o='/dev/shm/uq/fs.tr'; subprocess.run([W+'/sde/kit/pinkit/pin','-t',W+'/pmu/obj-intel64/itrace.so','-o',o,'--',b]+fl+[u]+['-o','/dev/shm/uq/t.o'],cwd=cwd or '/dev/shm/uq',capture_output=True)
        raw=open(o,'rb').read(); seen=set(struct.unpack('<%dI'%(len(raw)//4),raw)[::2]) if False else set(); F={}
        import numpy as np
        a=np.frombuffer(raw,dtype=np.uint32).reshape(-1,2); a=np.unique(a,axis=0)
        for x,n in a.tolist():
            x+=0x400000; i=bisect.bisect_right(A,x)-1
            if i<0 or x>=S[i][0]+S[i][1]+15: continue
            F.setdefault(S[i][2],set()).update(range((x-S[i][0])>>6,((x-S[i][0]+n-1)>>6)+1))
        D[row].append((os.path.basename(u),F))
pickle.dump((S,D),open(out,'wb'))
for r,L in D.items(): print(r,'a process: %.0f functions, %.0f KB in them, %.0f KB of lines run'%(sum(len(f) for _,f in L)/len(L),sum(sum(dict((n,s) for _,s,n in S)[q] for q in f) for _,f in L)/len(L)/1024,sum(sum(len(v) for v in f.values())*64 for _,f in L)/len(L)/1024))
