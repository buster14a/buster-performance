import json,collections,statistics as st
d={}
for f in ('cyc1.json','cyc2.json'): d.update(json.load(open(f)))
def agg(x):
    c=collections.Counter(); [c.update(v) for v in x]; return {k:v/len(x) for k,v in c.items()}
P=['p0','p528','p1056','p1584','p2112','p2640','p3168','p3696']
print('cycles, all functions:',' '.join('%s %+.2f%%'%(p,100*(sum(agg(d['head.'+p]).values())/sum(agg(d['base.'+p]).values())-1)) for p in P))
b,h=agg(d['base.p3168']),agg(d['head.p3168']); T=sum(b.values()); O=[p for p in P if p!='p3168']
print('files',len(d['base.p3168']),'samples a file %.0f'%T)
rest=lambda a,k: st.mean(agg(d[a+'.'+p]).get(k,0) for p in O)
print('%-42s %8s %8s %9s | the other seven places: base, head'%('p3168','base','head','% of all'))
for k in sorted(set(b)|set(h),key=lambda k:-(h.get(k,0)-b.get(k,0)))[:16]: print('%-42s %8.1f %8.1f %+8.2f%% | %.1f %.1f'%(k,b.get(k,0),h.get(k,0),100*(h.get(k,0)-b.get(k,0))/T,rest('base',k),rest('head',k)))
m=json.load(open('bm.json'))
def fn(x):
    c=collections.Counter()
    for k,v in x.items(): c[k.split('+')[0]]+=v
    return c
for p in ('p3168','p2112'):
    b,h=agg(m['base.'+p]),agg(m['head.'+p]); B,H=fn(b),fn(h); T=sum(b.values()); print('\nmispredictions',p,'%.0f -> %.0f a file, %+.2f%%'%(T,sum(h.values()),100*(sum(h.values())/T-1)))
    for k in sorted(set(B)|set(H),key=lambda k:-(H.get(k,0)-B.get(k,0)))[:9]: print('   %-42s %7.1f %7.1f %+.2f%%'%(k,B.get(k,0),H.get(k,0),100*(H.get(k,0)-B.get(k,0))/T))
b,h=agg(m['base.p3168']),agg(m['head.p3168'])
