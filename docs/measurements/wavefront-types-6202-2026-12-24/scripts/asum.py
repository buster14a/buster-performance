import sys,collections
D=collections.defaultdict(dict); U=[]; A=[]; P=[]
for l in open(sys.argv[1]):
    p=l.split(); u=p[0]; a,q=p[1].rsplit('-p',1)
    for l_,x in ((U,u),(A,a),(P,q)):
        if x not in l_: l_.append(x)
    for x in p[2:]:
        k,v=x.rsplit('=',1); D[(u,a,q)][k]=float(v)
A.sort(); A=[sys.argv[2]]+[x for x in A if x!=sys.argv[2]] if len(sys.argv)>2 else A
ks=list(next(iter(D.values())))
for u in U:
    print(u)
    for a in A[1:]:
        o=[]
        for k in ['total']+ks:
            g=lambda a,q:(D[(u,a,q)]['cycles:u']+D[(u,a,q)]['cycles:k']) if k=='total' else D[(u,a,q)][k]
            b=[g(A[0],q) for q in P]; h=[g(a,q) for q in P]
            o.append(f'{k.split(".")[-1][:14]} {100*(sum(h)/sum(b)-1):+.2f}%'+(f' ({" ".join("%+.2f"%(100*(y/x-1)) for x,y in zip(b,h))})' if k=='total' else ''))
        print('  ',a,' | '.join(o))
