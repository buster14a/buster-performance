# tot.py FILE BASE: per round, the ratio of an arm's geometric mean over the places to the base's; trimmed mean and its interval.
import sys,re,math,collections,statistics as st
t=collections.defaultdict(dict)
for f in sys.argv[2:]:
    for l in open(f):
        if '| link-foreign: ' not in l: continue
        k,x=l.split('|',1); r,i,b,p=k.split(); t[i,b][f,int(r),p]=math.log(float(re.search(r'([\d.]+) ms',x)[1]))
B=sys.argv[1]
for i in dict.fromkeys(k[0] for k in t):
    for b in dict.fromkeys(k[1] for k in t if k[0]==i):
        if b==B: continue
        R=sorted({(f,r) for f,r,p in t[i,b]}); v=[]
        for f,r in R:
            try: v.append(st.mean(t[i,b][f,r,p]-t[i,B][f,r,p] for p in('p0','p1','p2','p3')))
            except KeyError: pass
        v.sort(); c=len(v)//5; w=v[c:len(v)-c]; wv=[w[0]]*c+w+[w[-1]]*c
        se=st.stdev(wv)/(0.6*len(v)**.5)
        print(f'{i:12s} {b:6s} {100*st.mean(w):+.2f}% ±{196*se:.2f} ({len(v)} rounds)')
