#!/usr/bin/env python3
# win.py BIN ROW N: the 64 KiB windows and 4 KiB pages of the image that single processes of ROW touch (every Nth file), by section, and which constants
import sys,os,subprocess,collections,importlib.util,re
W=os.environ['WF_SCRATCH']; sp=importlib.util.spec_from_file_location('spmu',W+'/tools/spmu.py'); m=importlib.util.module_from_spec(sp); sp.loader.exec_module(m)
b=os.path.abspath(sys.argv[1]); row=sys.argv[2]; n=int(sys.argv[3]); fl,un,cwd=m.args(row); U=un[::max(1,len(un)//n)][:n]
sec=[]
for l in subprocess.run(['readelf','-SW',b],capture_output=True,text=True).stdout.split('\n'):
    q=re.match(r'\s*\[ *\d+\] (\S+)\s+\S+\s+([0-9a-f]+) ([0-9a-f]+) ([0-9a-f]+)',l)
    if q and int(q.group(2),16): sec.append((int(q.group(2),16),int(q.group(4),16),q.group(1)))
def name(a): return next((s for x,z,s in sec if x<=a<x+z),'?')
WN=collections.Counter(); PG=collections.Counter(); tot=[0,0]; bysec=collections.Counter()
for u in U:
    o='/dev/shm/uq/touch.out'; os.path.exists(o) and os.remove(o)
    subprocess.run([W+'/sde/kit/pinkit/pin','-t',W+'/pmu/obj-intel64/touch.so','-o',o,'--',b]+fl+[u]+['-o','/dev/shm/uq/t.o'],cwd=cwd or '/dev/shm/uq',capture_output=True)
    P=[int(l.split()[0],16) for l in open(o)]; P=[p for p in P if p<0x69f000]; w=set(p>>16 for p in P); tot[0]+=len(w); tot[1]+=len(P)
    for x in w: WN[x]+=1
    for p in P: PG[p]+=1; bysec[name(p+0x800)]+=1
print('%s: %.1f windows, %.1f pages of the image a process (%d files); pages by section: %s'%(row,tot[0]/len(U),tot[1]/len(U),len(U),', '.join('%s %.1f'%(s,c/len(U)) for s,c in bysec.most_common(8))))
print('  window, share of the processes, pages touched on average, sections:'); 
for x,c in sorted(WN.items()): print('   %x0000 %5.0f%% %5.1f  %s'%(x,100*c/len(U),sum(v for p,v in PG.items() if p>>16==x)/len(U),'/'.join(sorted(set(name((x<<16)+q*4096) for q in range(16))))))
