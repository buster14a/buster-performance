import sys,collections,math
d=collections.defaultdict(list)
for l in open(sys.argv[1]): n,x=l.split(); d[n].append(float(x))
for n in d:
    r=[a/b-1 for a,b in zip(d[n],d['main'])]; m=sum(r)/len(r); s=math.sqrt(sum((x-m)**2 for x in r)/max(1,len(r)-1)/len(r)); print('%7s mean %.2f s, against main %+.1f%% (+-%.1f standard error), %d rounds'%(n,sum(d[n])/len(d[n]),100*m,100*s,len(r)))
