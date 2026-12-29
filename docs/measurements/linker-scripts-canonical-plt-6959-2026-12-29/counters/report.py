import collections,statistics as st
N=['instr:u','cycles:u','instr:k','cycles:k','task-clock','ctx','migr','faults']
R=[l.split() for l in open('/tmp/perf6626b') if l.split()[:1] and l.split()[0] in('base','head','base2','head2')]; print(len(R),'runs')
for i,n in enumerate(N):
    pr=collections.defaultdict(list)
    for k in range(0,len(R)-11,12):
        g={a:st.mean(float(r[2+i]) for r in R[k:k+12] if r[0]==a) for a in('base','head','base2','head2')}
        z=lambda a:max(a,1e-9)
        pr['head/base'].append(z((g['head']*g['head2'])**.5)/z((g['base']*g['base2'])**.5)); pr['base2/base'].append(z(g['base2'])/z(g['base'])); pr['head2/head'].append(z(g['head2'])/z(g['head']))
    def f(v): s=sorted(v); c=len(s)//5; return f'{st.mean(s[c:len(s)-c]):.4f} +- {2*st.stdev(s[c//2:len(s)-c//2])/len(s)**.5:.4f}'
    print(f'{n:10}','  '.join(f'{k} {f(v)}' for k,v in pr.items()))
