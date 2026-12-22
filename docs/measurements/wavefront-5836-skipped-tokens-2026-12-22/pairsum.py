# pairsum.py DIR: per workload and pad, head's after-itself mean of copy medians over base's, in ms, with base's copy spread
import sys,re,glob,collections,statistics as st,os
out=collections.defaultdict(dict)
for f in glob.glob(sys.argv[1]+'/*.raw'):
    l,p=os.path.basename(f)[:-4].split('-p')
    d=collections.defaultdict(list)
    for x in open(f):
        k=dict(re.findall(r'(\w+)=(\S+)',x))
        if k.get('state')=='self' and not x.startswith(('first','warmup')): d[k['label'],k['copy']].append(int(k['wall_ns'])/1e6)
    m={a:[st.median(v) for (b,c),v in d.items() if b==a] for a in('base','head')}
    n=min(len(v) for v in d.values())
    out[l][int(p)]=(st.mean(m['base']),st.mean(m['head'])/st.mean(m['base']),max(m['base'])/min(m['base'])-1,n)
for l in('sqlite','shell','lua','musl'):
    for p,(b,r,s,n) in sorted(out[l].items()): print(f"{l:7} p{p:<5} base {b:.3f} ms  head/base {r:.4f}  base copies' spread {100*s:.2f}%  n={n}")
