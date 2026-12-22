#!/usr/bin/env python3
# summary.py DIR [PREFIX]: ratio head/base (mean of the copies' after-itself medians) by corpus and placement, from wf_bench --pair --copies raw files.
import sys,re,statistics as st,collections,os
D=sys.argv[1]; pre=sys.argv[2] if len(sys.argv)>2 else 'pair'
names=['sqlite','shell','lua','raddbg','radbin','lnk','musl']; allc=[]; P=[0,48,1040]
print('%-8s'%'corpus'+''.join('%22s'%p for p in P)+'     mean   (ratio, base spread / head spread)')
for c in names:
    row=[]; out='%-8s'%c
    for p in P:
        f='%s/%s_%s_%s.raw'%(D,pre,p,c)
        if not os.path.exists(f): continue
        d=collections.defaultdict(list)
        for l in open(f):
            m=re.match(r'sample round=(\d+) .*label=(\S+) .*state=self wall_ns=(\d+).*copy=(\d+) prev',l)
            if m and int(m.group(1))>0: d[(m.group(2),int(m.group(4)))].append(int(m.group(3)))
        med={a:[st.median(v)/1e6 for k,v in sorted(d.items()) if k[0]==a] for a in ('base','head')}
        r=st.mean(med['head'])/st.mean(med['base']); row.append(r); s=[100*(max(med[a])/min(med[a])-1) for a in ('base','head')]
        out+='%22s'%('%.4f (%.2f%%/%.2f%%)'%(r,*s))
    if row: print(out+'   %.4f'%st.mean(row)); allc+=row
print('mean of %d cells: %.4f'%(len(allc),st.mean(allc)))
