#!/usr/bin/env python3
# roset.py BIN MAP OUT N: for N processes each of c-testsuite, musl and Lua, the pieces of .rodata and .data (input sections of the link map) that they touch
import sys,os,subprocess,importlib.util,pickle,bisect,re,collections
W=os.environ['WF_SCRATCH']; sp=importlib.util.spec_from_file_location('spmu',W+'/tools/spmu.py'); m=importlib.util.module_from_spec(sp); sp.loader.exec_module(m)
b=os.path.abspath(sys.argv[1]); N=int(sys.argv[4]); S=[]; out=None
for l in open(sys.argv[2]):
    q=re.match(r'\s*([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)\s+(\d+)(\s+)(.*)$',l)
    if not q: continue
    a,n,al,sp_,t=int(q.group(1),16),int(q.group(2),16),int(q.group(3)),len(q.group(4)),q.group(5)
    if sp_<4 and not t.startswith('/') : out=t.strip()
    if ':(' in t and n and a<0x6a8000 and out!='.text': S.append((a,n,al,t[t.index(':(')+2:-1],os.path.basename(t[:t.index(':(')])))
S.sort(); A=[s[0] for s in S]; D={}
for row in ('ctest220','musl1336','lua33'):
    fl,un,cwd=m.args(row); D[row]=[]
    for u in un[::max(1,len(un)//N)][:N]:
        o='/dev/shm/uq/rl.out'; os.path.exists(o) and os.remove(o); subprocess.run([W+'/sde/kit/pinkit/pin','-t',W+'/pmu/obj-intel64/rolines.so','-o',o,'--',b]+fl+[u]+['-o','/dev/shm/uq/t.o'],cwd=cwd or '/dev/shm/uq',capture_output=True)
        F=collections.Counter()
        for l in open(o):
            x=int(l,16); i=bisect.bisect_right(A,x+63)-1
            while i>=0 and S[i][0]+S[i][1]>x: F[i]+=1; i-=1
        D[row].append(F)
pickle.dump((S,D),open(sys.argv[3],'wb'))
tot=collections.Counter(); 
for r,L in D.items():
    print(r,'a process: %.0f sections, %.0f KB in them, %.0f KB of lines'%(sum(len(f) for f in L)/len(L),sum(sum(S[i][1] for i in f) for f in L)/len(L)/1024,sum(sum(f.values()) for f in L)/len(L)/16))
print('largest sections touched by any (bytes, share of processes, lines on average in each row):')
C={i for L in D.values() for f in L for i in f}
for i in sorted(C,key=lambda i:-S[i][1])[:46]: print('  %x %6d %-44s %-14s'%(S[i][0],S[i][1],S[i][3][:44],S[i][4][:14]),' '.join('%s %3.0f%% %5.1f'%(r[:4],100*sum(i in f for f in L)/len(L),sum(f[i] for f in L)/len(L)) for r,L in D.items()))
