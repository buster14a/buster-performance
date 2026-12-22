#!/usr/bin/env python3
# stage_table.py DRIVER MAP CC CCMAP RESULTS: section 4's table, from the address samples of the whole driver
import sys,collections
drv,mp,cc,ccmp,R=sys.argv[1:6]; src=open(__file__.rsplit('/',1)[0]+'/stages.py').read(); src=src[:src.index("if __name__")]
def load(d,m,files):
    sys.argv=['x',d,m]; g={}; exec(src,g); C=collections.defaultdict(collections.Counter); M={}
    for fn in files:
        for l in open(R+'/'+fn):
            f=l.split()
            if l.startswith('# event'): M[f[2]]=(int(f[5]),int(f[7]))
            if l[0]=='#' or len(f)!=3: continue
            ip=int(f[1],16); C[f[0]][g['stage'](*g['where'](ip)) if ip<1<<47 else 'kernel']+=int(f[2])
    return {e:{s:n*M[e][0]/M[e][1] for s,n in c.items()} for e,c in C.items()}
E=load(drv,mp,['samples.2.txt','samples.1.txt']); O=load(cc,ccmp,['samples.cc.txt'])
T=542731; real=227.6e6; k=real/sum(E['cycles_u'].values()); ko=46.6e6/sum(O['cycles_u'].values())
rows=['front end and ELF','-O0 lowering, for its checks','capture and side tables','B1 lowering','names across blocks','B2: K-LiveDCE','B2: K-Match','B2: K-RA','K-Emit','encoder','rows to columns, relocations, symbols, data','memset and memmove']
old={'front end and ELF':'21.3','-O0 lowering, for its checks':'22.5','capture and side tables':'4.2','B1 lowering':'42.2','names across blocks':'32.0','B2: K-LiveDCE':'14.5','B2: K-Match':'11.0','B2: K-RA':'22.6','K-Emit':'18.5 (`rdtsc`)','encoder':'7.0 (`rdtsc`)','rows to columns, relocations, symbols, data':'4.4 and 2.7 (`rdtsc`)'}
g=lambda e,s: E.get(e,{}).get(s,0.0)
print('@@STAGES'); print('| Stage | M user cycles | Share | Insns/token | Mispredicts/token | IPC | L1I misses, K | Op-cache misses, K | L2 misses, K | Earlier records |\n| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
done=set()
for s in rows+['everything else']:
    if s=='everything else': c,i,b,l,o,q=[sum(v for t,v in E[e].items() if t not in done) for e in('cycles_u','insns_u','misp_u','l1i_u','opc_u','l2_u')]
    else: done.add(s); c,i,b,l,o,q=[g(e,s) for e in('cycles_u','insns_u','misp_u','l1i_u','opc_u','l2_u')]
    c*=k; print('| %s | %.1f | %.1f%% | %.0f | %.2f | %.2f | %.0f | %s | %.0f | %s |'%(s[0].upper()+s[1:] if s[0]!='-' else '`-O0`'+s[3:],c/1e6,100*c/real,i/T,b/T,i/c if c else 0,l/1e3,'{:,.0f}'.format(o/1e3),q/1e3,old.get(s,'')))
tot=[sum(E[e].values()) for e in('cycles_u','insns_u','misp_u','l1i_u','opc_u','l2_u')]
print('| **Total** | **%.1f** | | **%.0f** | **%.2f** | **%.2f** | **%s** | **%s** | **%.0f** | |'%(real/1e6,tot[1]/T,tot[2]/T,tot[1]/real,'{:,.0f}'.format(tot[3]/1e3),'{:,.0f}'.format(tot[4]/1e3),tot[5]/1e3))
fo,lo=O['cycles_u']['front end and ELF']*ko/1e6,O['cycles_u']['-O0 lowering, for its checks']*ko/1e6
print('\nThe same split of the `-O0` driver: front end and ELF %.1f M, lowering and encoding %.1f M, and %.0f K L1I misses in all.'%(fo,lo,sum(O['l1i_u'].values())/1e3))
F=E['faults']; t=sum(F.values()); print('\nPage faults, %.0f a compile, by the code that touches the page first: %s.'%(t,', '.join('%s %.0f%%'%(s,100*n/t) for s,n in sorted(F.items(),key=lambda x:-x[1])[:5])))
