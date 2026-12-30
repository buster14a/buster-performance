#!/usr/bin/env python3
# block.py DIR ROW [N]: cycles that loads from beyond L2, and from L2, may have held up retirement: of the sampled loads that retired within two cycles
# of their completion, the time from the miss to the data. By function, and by instruction with its source line if LINES names a build with line numbers.
import sys,os,numpy as np,collections,importlib.util,subprocess
W=os.environ['WF_SCRATCH']; sp=importlib.util.spec_from_file_location('spmu',W+'/tools/spmu.py'); m=importlib.util.module_from_spec(sp); sp.loader.exec_module(m)
B=os.environ.get('BIN',W+'/bin/vI1x/buster-cc'); d,r=sys.argv[1:3]; N=int(sys.argv[3]) if len(sys.argv)>3 else 24; per=int(os.environ.get('PERIOD','60013')); f=r.replace(':','_')
SA,SN=m.syms(B); SA=np.array(SA,dtype=np.uint64); T=np.dtype([('ip','<u4'),('tag','<u2'),('comp','<u2'),('la','<u8'),('d3','<u4'),('ml','<u2'),('tl','<u2'),('d2','<u4'),('pid','<u4')])
a=np.fromfile(f'{d}/{f}.bin',T); runs=sum(1 for _ in open(f'{d}/{f}.runs')); n=int(r.split(':')[1]) if ':' in r else 0; u=len(open(f'{W}/args/{r.split(":")[0]}.units','rb').read().split(b"\0"))-1; k=per/(runs*((u+n-1)//n if n else 1))
ld=((a['d3']&1)==1)&(((a['d3']>>21)&1)==0); # no prefetches
miss=((a['d3']>>7)&1)==1; l2=((a['d3']>>20)&1)==1
for what,sel in (('beyond L2',ld&miss&l2),('from L2',ld&miss&~l2)):
    x=a[sel]; lat=np.minimum(x['ml'].astype(int)&4095,np.maximum(0,x['tag'].astype(int)-x['comp'])); b=x['comp']<=2; i=np.searchsorted(SA,x['ip'].astype(np.uint64),side='right')-1; G=collections.Counter(); P=collections.Counter(); Q=collections.Counter()
    for q,j,l in zip(x[b],i[b],lat[b]): G[SN[j]]+=int(l); P[(SN[j],int(q['ip']))]+=int(l)
    for q,j in zip(x,i): Q[SN[j]]+=1
    print('%s %s: %.0fK loads, blocking %.0fK cycles'%(r,what,len(x)*k/1e3,sum(G.values())*k/1e3)); print('   ',', '.join('%s %.1fK (%.1fK)'%(q[3:] if q.startswith('wf_') else q,v*k/1e3,Q[q]*k/1e3) for q,v in G.most_common(N)))
    if os.environ.get('LINES'):
        top=P.most_common(N); o=subprocess.run(['llvm-symbolizer','--obj='+os.environ['LINES'],'--no-inlines','--output-style=GNU']+[hex(ip) for (_,ip),_ in top],capture_output=True,text=True).stdout.split('\n')
        for ((fn,ip),v),z in zip(top,[o[2*q+1] for q in range(len(top))]): print('     %6.1fK %s %x %s'%(v*k/1e3,fn,ip,z.split('/')[-1]))
