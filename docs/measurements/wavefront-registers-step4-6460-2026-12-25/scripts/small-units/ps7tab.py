import sys,collections,statistics as st
D=collections.defaultdict(list); C=[]; P=[]
for l in open(sys.argv[1]):
    p=l.split()
    if len(p)==5 and p[0][0]!='#':
        D[(p[0],p[2],p[3],p[1])].append(float(p[4])); C+=[p[0]] if p[0] not in C else []; P+=[p[3]] if p[3] not in P else []
A=sys.argv[2:]; B=A[0]; m=lambda c,a,p,e: st.median(D[(c,a,p,e)])
print('medians of the rounds; %-9s %-4s %8s %8s %8s %8s %7s   user and kernel cycles together, at each of %s'%('corpus','','user M','kernel M','both','instr.','faults',' '.join(P)))
for c in C:
    n=len(P); q=lambda a,e: [m(c,a,p,e)/1e6 for p in P]; t=lambda a: [st.median([x+y for x,y in zip(D[(c,a,p,'cycles:u')],D[(c,a,p,'cycles:k')])])/1e6 for p in P]
    u,k,i,f,b=q(B,'cycles:u'),q(B,'cycles:k'),q(B,'instructions:u'),q(B,'page-faults'),t(B)
    print('%-9s %-5s %8.2f %8.2f %8.2f %8.2f %7.0f   rounds %d'%(c,B,sum(u)/n,sum(k)/n,sum(b)/n,sum(i)/n,sum(f)/n*1e6,len(D[(c,B,P[0],'cycles:u')])))
    for a in A[1:]:
        U,K,I,F,T=q(a,'cycles:u'),q(a,'cycles:k'),q(a,'instructions:u'),q(a,'page-faults'),t(a)
        print('%-9s %-5s %+8.2f %+8.2f %+7.2f%% %+7.2f%% %+7.1f   %s'%('',a,(sum(U)-sum(u))/n,(sum(K)-sum(k))/n,100*(sum(T)/sum(b)-1),100*(sum(I)/sum(i)-1),(sum(F)-sum(f))/n*1e6,' '.join('%+.2f%%'%(100*(x/y-1)) for x,y in zip(T,b))))
