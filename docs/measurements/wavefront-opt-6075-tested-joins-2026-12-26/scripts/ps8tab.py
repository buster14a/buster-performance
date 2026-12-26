# ps8tab.py FILE BASE ARM...: each event against BASE, median over rounds of each copy, mean over copies, by placement
import sys,collections,statistics as st
D=collections.defaultdict(list); C=[]; P=[]; E=[]; K=set()
for l in open(sys.argv[1]):
    p=l.split()
    if len(p)==6 and p[0][0]!='#':
        D[(p[0],p[1],p[2],p[3],p[5])].append(float(p[4])); K.add(p[5])
        for L,x in ((C,p[0]),(E,p[1]),(P,p[3])): L+=[x] if x not in L else []
B=sys.argv[2]; f=lambda c,e,a,p: st.mean(st.median(D[(c,e,a,p,k)]) for k in K)
for c in C:
    for e in E:
        b=[f(c,e,B,p) for p in P]; print('%-9s %-34s %s %12.1f k at %s'%(c,e,B,st.mean(b)/1e3,' '.join(P)))
        for a in sys.argv[3:]:
            r=[100*(f(c,e,a,p)/x-1) if x else 0 for p,x in zip(P,b)]; print('%44s %s %+6.2f%%   %s'%('',a,st.mean(r),' '.join('%+6.2f%%'%x for x in r)))
