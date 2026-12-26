import sys,collections
D=collections.defaultdict(list); C=[]; P=[]
for l in open('compile.txt'):
    p=l.split()
    if len(p)==5 and p[0][0]!='#':
        D[(p[0],p[2],p[3],p[1])].append(float(p[4])); C+=[p[0]] if p[0] not in C else []; P+=[p[3]] if p[3] not in P else []
m=lambda c,a,p,e: sum(D[(c,a,p,e)])/max(1,len(D[(c,a,p,e)]))
B=sys.argv[1]; print('%-9s %-5s %8s %8s %8s %8s %7s   both, at each of %s'%('corpus','','user M','kernel M','both','instr.','faults',' '.join(P)))
for c in C:
    u,k,i,f=[[m(c,B,p,e)/1e6 for p in P] for e in ('cycles:u','cycles:k','instructions:u','page-faults')]; n=len(P)
    print('%-9s %-5s %8.2f %8.2f %8.2f %8.2f %7.0f'%(c,B,sum(u)/n,sum(k)/n,(sum(u)+sum(k))/n,sum(i)/n,sum(f)/n*1e6))
    for a in sys.argv[2:]:
        U,K,I,F=[[m(c,a,p,e)/1e6 for p in P] for e in ('cycles:u','cycles:k','instructions:u','page-faults')]; T=(sum(u)+sum(k))/n
        print('%-9s %-5s %+8.2f %+8.2f %+7.2f%% %+7.2f%% %+7.1f  '%('',a,(sum(U)-sum(u))/n,(sum(K)-sum(k))/n,100*((sum(U)+sum(K))/n/T-1),100*(sum(I)/sum(i)-1),(sum(F)-sum(f))/n*1e6),' '.join('%+.2f%%'%(100*((x+y)/(v+w)-1)) for x,y,v,w in zip(U,K,u,k)))
