import sys,collections,numpy as np,math
D=collections.defaultdict(list)
for l in open(sys.argv[1]):
    p=l.split()
    if len(p)==9: D[p[0],int(p[1])].append((int(p[2]),float(p[4]),*map(float,p[5:])))
name=['sleeps 4/8 ms, now','no pause','sleeps 1 ms','busy 1 ms']
for (r,m),v in sorted(D.items()):
    a=np.array(v); h=.5*(a[:,3]+a[:,5])-.5*(a[:,2]+a[:,4]); med=np.median(h); s=np.sort(h); n=len(s); c=n//5; w=np.clip(h,s[c],s[n-1-c]); sd=w.std(ddof=1)/(1-2*c/n)
    t=a[:,1].mean(); ms=np.exp(np.median(a[:,2:6]))/1e6
    b=collections.defaultdict(list)
    for x,y in zip(a[:,0],h): b[x].append(y)
    bs=np.array([np.mean(x) for x in b.values()]).std(ddof=1)*math.sqrt(np.mean([len(x) for x in b.values()]))
    print('%-20s %-20s rounds %4d  link %7.3f ms  round %6.1f ms  scatter of a round %.2f%% (from blocks %.2f%%)  error after 20 s %.3f%%'%(r,name[m],n,ms,1e3*t,100*sd,100*bs,100*sd*math.sqrt(t/20)))
