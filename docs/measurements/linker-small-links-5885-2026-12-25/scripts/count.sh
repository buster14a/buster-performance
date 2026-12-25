#!/bin/bash
# count.sh BINARY TAG: user instructions of the small link by function
L=$1; T=$2; nm $L | sort > nm.$T; ./step c.$T $L --lanes=1 $(cat line | sed "s/@OUT@/out.$T/; s/-o out /-o out.$T /") 2>&1 | tail -1
python3 - $T <<'E2'
import bisect,collections,sys
t=sys.argv[1]
sy=sorted((int(l.split()[0],16),l.split()[-1]) for l in open("nm."+t) if len(l.split())==3 and l.split()[1] in "tTwWi"); ad=[s[0] for s in sy]
C=collections.Counter()
for l in open("c."+t):
    a,n=l.split(); a=int(a,16); i=bisect.bisect_right(ad,a)-1; C[sy[i][1] if i>=0 else "?"]+=int(n)
print(sum(C.values()), "without rep stos and the environment's scan:", sum(C.values())-C["__memset_avx512_unaligned_erms"]-C["__tunables_init"])
for n,k in C.most_common(16): print("%8d  %s"%(k,n))
E2
