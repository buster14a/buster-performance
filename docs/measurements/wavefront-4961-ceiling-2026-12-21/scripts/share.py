import re,sys,collections
tot={'sqlite':46.0,'shell':16.4,'lua':39.8,'raddbg':158.0,'radbin':46.0,'lnk':59.5,'musl':117.0}
d=collections.defaultdict(lambda: collections.defaultdict(dict)); cur=None
for f in sys.argv[2:]:
    for l in open(f):
        m=re.match(r'== (\S+) (\S+) (\d+) (\d+)',l)
        if m: cur=(m.group(1),m.group(2).split(':')[0]); per=int(m.group(3))/int(m.group(4)); continue
        m=re.match(r'\s+(\d+)\s+\[.\]\s+(\S+)',l)
        if m: d[cur[0]][cur[1]][m.group(2)]=d[cur[0]][cur[1]].get(m.group(2),0)+int(m.group(1))*per
corp=[c for c in tot if c in d]
share=collections.Counter()
for c in corp:
    s=sum(d[c]['cycles'].values())
    for n,v in d[c]['cycles'].items(): share[n]+=v/s/len(corp)
print('%-38s %6s '%('function','mean%')+' '.join('%7s'%c for c in corp)+'   (share of user cycles %, then IPC, cyc/miss-share on last two)')
for n,s in share.most_common(int(sys.argv[1])):
    row=[]
    for c in corp:
        t=sum(d[c]['cycles'].values()); row.append('%7.2f'%(100*d[c]['cycles'].get(n,0)/t))
    cy=sum(d[c]['cycles'].get(n,0) for c in corp); ins=sum(d[c]['instructions'].get(n,0) for c in corp); mi=sum(d[c]['branch-misses'].get(n,0) for c in corp)
    print('%-38s %6.2f '%(n,100*s)+' '.join(row)+'   ipc %.2f miss*30/cyc %.2f'%(ins/max(cy,1),mi*30/max(cy,1)))
