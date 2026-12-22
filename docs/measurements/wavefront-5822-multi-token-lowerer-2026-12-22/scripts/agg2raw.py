# agg2raw.py FILE...: summed branch records (lbr.sh) in llvm-profgen's unsymbolized form, on stdout.
import sys,collections
B=collections.Counter(); F=collections.Counter()
for f in sys.argv[1:]:
    for l in open(f):
        t=l.split()
        if t[0]=='B': B[int(t[1],16),int(t[2],16)]+=int(t[3])
        elif int(t[1],16)<=int(t[2],16) and int(t[2],16)-int(t[1],16)<65536: F[int(t[1],16),int(t[2],16)]+=int(t[3])
print(len(F)); [print('%x-%x:%d'%(a,b,n)) for (a,b),n in sorted(F.items())]
print(len(B)); [print('%x->%x:%d'%(a,b,n)) for (a,b),n in sorted(B.items())]
