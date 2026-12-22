# cftab.py A B "CORPORA" [N]: user cycles by function, B against A, K a run.
import sys
for c in sys.argv[3].split():
    A,B=[dict((l.split()[1],float(l.split()[0])) for l in open('out/cf/%s_%s.txt'%(b,c)) if len(l.split())>=2) for b in sys.argv[1:3]]
    d=sorted(((B.get(f,0)-A.get(f,0),f) for f in set(A)|set(B)),key=lambda z:-abs(z[0]))
    print('== %s: %s %.0f K, %s %+.0f K'%(c,sys.argv[1],sum(A.values()),sys.argv[2],sum(B.values())-sum(A.values())))
    for x,f in d[:int(sys.argv[4]) if len(sys.argv)>4 else 14]: print('  %+8.0f K  %8.0f -> %8.0f  %s'%(x,A.get(f,0),B.get(f,0),f))
