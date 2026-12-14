import sys
from collections import Counter
# fn.py DIR [N]: per-function edge traffic (e h x T t U u) for speedtest1 and Lua's five
d=sys.argv[1]; N=int(sys.argv[2]) if len(sys.argv)>2 else 20
def load(f):
    c=Counter()
    for ln in open(f):
        l=ln.rstrip('\n').split('\t')
        if len(l)==4 and not l[0].startswith('#'): c[l[0],l[1]]+=int(l[3])
    return c
for name,files in [('speedtest1',['st']),('lua5',['calls','tables','strings','arithmetic','closures'])]:
    c=Counter()
    for f in files: c+=load(f'{d}/{f}.tsv')
    fn=Counter(); per={}
    for (f,t),v in c.items():
        if t in ('e','h','x','T','t','U','u'):
            fn[f]+=v; per.setdefault(f,Counter())[t]+=v
    tags=Counter()
    for (f,t),v in c.items(): tags[t]+=v
    print(name,'edge %.3f M; all %.3f M;'%(sum(fn.values())/1e6,sum(c.values())/1e6),' '.join('%s=%.2f'%(k,tags[k]/1e6) for k in 'ehxTtUuSLCR'))
    for f,v in fn.most_common(N):
        p=per[f]; print('  %-30s %7.2f  '%(f,v/1e6)+' '.join('%s=%.2f'%(k,p[k]/1e6) for k in 'ehxTtUu'))
