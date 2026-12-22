# missfn.py BUILD CORPUS TOTALK PATTERN: mispredicts by function (precise IBS samples), K a run, functions matching PATTERN.
import sys,bisect,collections,re
b,c,tot,pat=sys.argv[1:5]; nm=[l.split() for l in open('out/iw/%s_%s.nm'%(b,c))]; nm=[x for x in nm if len(x)==3]; ad=[int(x[0],16) for x in nm]; F=collections.Counter(); W=collections.Counter(); n=0
for l in open('out/iw/%s_%s.miss'%(b,c)):
    a,x,r=l.split(); f=nm[bisect.bisect_right(ad,int(a,16))-1][2]; F[f]+=1; W[f]+=int(x); n+=1
k=float(tot)/n; print('%s %s: %d samples, %.2f K each'%(b,c,n,k))
for f,v in F.most_common():
    if re.search(pat,f): print('%7.1f K  wait %3.0f  %s'%(v*k,W[f]/v,f))
