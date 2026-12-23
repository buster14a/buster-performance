# kernels.py DIR: the loop kernels, the head's time over main's: for each of the four 16-byte positions in a cache line the median over its four placements, then their mean
import sys,glob,statistics as st,collections as C
from math import exp,log
R=C.defaultdict(lambda:C.defaultdict(list)); H=C.defaultdict(set)
for f in glob.glob(sys.argv[1]+'/*.txt'):
    if '/al.' not in f and '/t2.' not in f: continue
    for l in open(f):
        w=l.split()
        if l[0]=='#' or w[0] in('c2','o0'): continue
        k,t=(w[3],float(w[8])) if len(w)==10 else (w[3],float(w[7])/float(w[6])*1e9); R[k,w[0][0]][int(w[1])%64].append(t); H[k].add(w[-1])
rows=[]
for k in sorted({k for k,_ in R}):
    m,h=[[st.median(R[k,a][p]) for p in sorted(R[k,a])] for a in 'mh']; rows.append((sum(h)/sum(m),k,m,h))
print('kernels whose result differs between any two runs:',[k for k in H if len(H[k])>1])
print('| Kernel | Ratio | main, at byte 0, 16, 32, 48 | Head |\n| --- | ---: | --- | --- |')
for r in sorted(rows): print('| `%s` | %.3f | %s | %s |'%(r[1],r[0],', '.join('%.4g'%x for x in r[2]),', '.join('%.4g'%x for x in r[3])))
print('| Geometric mean of %d | **%.3f** | | |'%(len(rows),exp(sum(log(r[0]) for r in rows)/len(rows))))
