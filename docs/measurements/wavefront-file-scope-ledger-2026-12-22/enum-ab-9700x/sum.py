# head over base, after-itself samples of wf_bench --pair --copies: ratio of the arms' means of copy medians, base's copy
# spread, and a 95% bootstrap interval of the median round ratio (each round's mean over copies).
import re,statistics as st,collections,random
random.seed(1); allr=[]
for c in ('raddbg','radbin','lnk','sqlite','shell'):
    row=[]
    for p in (0,48,1040):
        d=collections.defaultdict(list); rd=collections.defaultdict(list)
        for l in open(f'out/{c}-{p}.raw'):
            m=re.match(r'sample round=(\d+) .*label=(\S+) .*state=self wall_ns=(\d+).*copy=(\d+) prev',l)
            if m and int(m[1])>0: d[m[2],int(m[4])].append(int(m[3])/1e6); rd[int(m[1]),m[2]].append(int(m[3])/1e6)
        med={a:[st.median(v) for k,v in sorted(d.items()) if k[0]==a] for a in('base','head')}
        b,h=st.mean(med['base']),st.mean(med['head'])
        q=[st.mean(rd[r,'head'])/st.mean(rd[r,'base']) for r in sorted({k[0] for k in rd})]
        bs=sorted(st.median(random.choices(q,k=len(q))) for _ in range(2500))
        row.append((b,h,h/b,100*(max(med['base'])/min(med['base'])-1),bs[62],bs[2437],len(q)))
    print(c,' | '.join(f'{x[2]:.4f} ({x[3]:.2f}%) [{100*(x[4]-1):+.2f},{100*(x[5]-1):+.2f}]' for x in row),f'mean {st.mean(x[2] for x in row):.4f}  base {row[0][0]:.3f} ms n={row[0][6]}')
