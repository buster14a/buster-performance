import collections,statistics as st,sys
D=collections.defaultdict(list); f=sys.argv[1]; A=[]; P=[]; S=[]
for l in open(f):
    p=l.split()
    if p[0]!='#' and p[3]=='0' and int(p[2])>0:
        D[(p[0],p[1],p[9])].append((int(p[4]),int(p[6])))
        for x,y in ((p[1],A),(p[9],P),(p[0],S)):
            if x not in y: y.append(x)
for s in S:
    print(s)
    for a in ['T']+[a for a in A if a!='T' and D[(s,a,P[0])]]:
        v=[st.median(x[0] for x in D[(s,a,p)])/1e6 for p in P]; t=[st.median(x[0] for x in D[(s,'T',p)])/1e6 for p in P]; i=st.median(x[1] for x in D[(s,a,P[0])])/st.median(x[1] for x in D[(s,'T',P[0])])-1
        print('   %-7s'%a,*['%6.1f'%x for x in v],'  ',*['%+5.1f%%'%(100*(x/y-1)) for x,y in zip(v,t)],'   mean %+5.1f%%  instructions %+.2f%%'%(100*(sum(v)/sum(t)-1),100*i))
