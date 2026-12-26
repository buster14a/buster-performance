import collections,statistics as st,math,sys
D=collections.defaultdict(list); O=collections.defaultdict(set); I=collections.defaultdict(list)
for l in open(sys.argv[1]):
    p=l.split()
    if len(p)==7 and p[0][0]!='#': D[(p[0],int(p[1]))].append(int(p[3])/1e6); O[p[0]].add(p[6]); I[p[0]].append(int(p[4])/1e6)
S=sorted({k[1] for k in D}); A=[a for a in sys.argv[2:]] or sorted({k[0] for k in D})
print('%-5s %s   mean M   to T0     instructions'%('arm',' '.join('%6d'%s for s in S)))
for a in A:
    m=[st.mean(D[(a,s)]) for s in S]; r=[100*(st.mean(D[(a,s)])/st.mean(D[('T0',s)])-1) for s in S]
    print('%-5s %s  %6.1f  %+5.1f ±%.1f  %.2f %s'%(a,' '.join('%6.1f'%x for x in m),st.mean(m),st.mean(r),st.stdev(r)/math.sqrt(len(r)),st.mean(I[a]),','.join(O[a])))
