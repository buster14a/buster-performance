import sys,collections,statistics as st
d=collections.defaultdict(list)
for l in open(sys.argv[1]):
    r,a,p,t,c,f=l.split(); d[a,p].append((float(t),int(c)))
def tm(x):
    x=sorted(x); k=len(x)//5; return st.mean(x[k:len(x)-k])
for k in sorted(d): print(k, round(tm([t for t,_ in d[k]])/1000,3), round(tm([c for _,c in d[k]]),1))
