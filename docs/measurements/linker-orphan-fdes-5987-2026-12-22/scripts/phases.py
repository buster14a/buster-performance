#!/usr/bin/env python3
# phases.py COUNT_DIR: buster_self's --time phases on one lane, ms: the median over the offsets' links, main then this PR.
import glob,re,statistics as st,sys
def load(b):
    t={}
    for f in glob.glob("%s/buster_self.%s*.time"%(sys.argv[1],b)):
        for l in open(f):
            m=re.match(r"  (\w[\w-]*)\s+([\d.]+) ms(.*)",l)
            if m and m[1] in("resolve","convert","write"):
                t.setdefault(m[1],[]).append(float(m[2]))
                for n,x in re.findall(r"(\S+) ([\d.]+)",m[3]): t.setdefault(m[1]+"."+n,[]).append(float(x))
    return {k:st.median(v) for k,v in t.items()}
a,b=load("fmain"),load("fhead")
for k in a:
    if a[k]>0.5: print("| %s | %.3f | %.3f |"%(k,a[k],b[k]))
