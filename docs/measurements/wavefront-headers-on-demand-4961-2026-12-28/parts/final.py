# final.py NEW BASE FILE...: cycles and wall of NEW against BASE: the mean over placements of the median ratio of runs in one round, its lowest and highest placement
import sys,collections,statistics as st
new,base=sys.argv[1:3]; G=collections.OrderedDict()
for fi,f in enumerate(sys.argv[3:]):
    for l in open(f):
        p=l.split()
        if len(p)==11: G.setdefault((p[0],fi,p[1]),{})[p[2]]=(int(p[3]),[float(x) for x in p[4:]])
corp=list(dict.fromkeys(k[0] for k in G)); W={'cycles':lambda v:v[1]+v[2],'wall':lambda v:v[0],'user':lambda v:v[1],'ins':lambda v:v[3]}
print('| corpus | main, ms | this, ms | time | cycles | lowest to highest placement | instructions |'); print('|---|---:|---:|---:|---:|---:|---:|')
for c in corp:
    R={k:{} for k in W}; A=collections.defaultdict(list)
    M={a:{k:collections.defaultdict(list) for k in W} for a in (new,base)}
    for (cc,fi,r),v in G.items():
        if cc!=c or new not in v or base not in v: continue
        for a in (new,base):
            for k,g in W.items(): M[a][k][v[a][0]%int(8)].append(g(v[a][1]))
    med={a:{k:{p:st.median(x) for p,x in d.items()} for k,d in M[a].items()} for a in M}
    q=lambda k:[med[new][k][p]/med[base][k][p] for p in sorted(med[new][k])]
    cy=q('cycles'); print('| %s | %.3f | %.3f | %.4f | %.4f | %.4f to %.4f | %.4f |'%(c,st.mean(med[base]['wall'].values())/1e6,st.mean(med[new]['wall'].values())/1e6,st.mean(q('wall')),st.mean(cy),min(cy),max(cy),st.mean(q('ins'))))
