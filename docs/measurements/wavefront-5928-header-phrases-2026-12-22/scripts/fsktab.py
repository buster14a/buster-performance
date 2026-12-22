# fsktab.py BIN "CORPORA": file-scope cost by declaration kind, means over the runs: count, instructions, cycles and mispredicts each, and the share of the run's cycles.
import sys,collections
for c in sys.argv[2].split():
    V=collections.defaultdict(lambda:[0,0,0,0]); runs=0; x=[]
    for l in open('out/fsk/%s_%s.txt'%(sys.argv[1],c)):
        p=l.rstrip('\n').split('\t')
        if p[0] in('FSK','FSP') and p[1]!='LAZY':
            v=V[(p[0],p[1])]; v[0]+=int(p[2]); v[1]+=int(p[4]); v[2]+=int(p[5]); v[3]+=int(p[6]); runs+=p[1]=='ALL'
        elif p[0]=='FSPX': x=p[1:]
    A=V.pop(('FSK','ALL')); T=A[2]/runs
    print('== %s: %.1f M cycles, %d runs %s; file scope %.2f%%'%(c,T/1e6,runs,x,100*sum(v[2] for k,v in V.items() if k[0]=='FSK')/A[2]))
    for k,v in sorted(V.items(),key=lambda z:(z[0][0],-z[1][2])):
        if v[2]/A[2]>.0004 and v[0]: print('  %-4s %-26s %7d  %6.0f insns %6.0f cycles %5.2f misses  %5.2f%%'%(k[0],k[1],v[0]/runs,v[1]/v[0],v[2]/v[0],v[3]/v[0],100*v[2]/A[2]))
