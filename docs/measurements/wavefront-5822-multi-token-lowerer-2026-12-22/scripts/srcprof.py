# srcprof.py BIN BUILD "CORPORA" FILE START:NAME[,...] : M instructions, K mispredicts and M cycles an iteration by source region (outermost line inside FILE's evaluator, inlined callees counted at their call).
import sys,subprocess,collections,bisect
binf,b,cs,src=sys.argv[1:5]; reg=[(int(x.split(':')[0]),x.split(':')[1]) for x in sys.argv[5].split(',')]; st=[r[0] for r in reg]
EV=('instructions','branch','cycles'); D={}
for c in cs.split():
    for e in EV:
        L=open('out/sp/%s_%s_%s.txt'%(b,c,e)).read().split('\n'); per,reps=map(int,L[0].split()); d=collections.Counter()
        for l in L[1:]:
            t=l.split()
            if len(t)==2: d[int(t[1],16)]+=int(t[0])
        D[c,e]=(d,per/reps)
ad=sorted({a for d,_ in D.values() for a in d if a<1<<40})
out=subprocess.run(['llvm-symbolizer','--obj='+binf,'--output-style=LLVM'],input='\n'.join(hex(a) for a in ad)+'\n',capture_output=True,text=True).stdout
fr=out.strip('\n').split('\n\n'); assert len(fr)==len(ad),(len(fr),len(ad))
R={}
SCALE=dict(x.split('=') for x in sys.argv[6].split(',')) if len(sys.argv)>6 else {}  # CORPUS=M instructions of one iteration, to undo the passes of --perf-stages
for a,f in zip(ad,fr):
    L=f.split('\n'); r=None
    for i in range(1,len(L),2):
        p=L[i].rsplit(':',2)
        if p[0].endswith(src) and p[1].isdigit():
            n=int(p[1])
            if st[0]<=n<=st[-1]: r=reg[bisect.bisect_right(st,n)-1][1]
    R[a]=r
for c in cs.split():
    if c in SCALE:
        k=float(SCALE[c])*1e6/(sum(D[c,'instructions'][0].values())*D[c,'instructions'][1])
        for e in EV: D[c,e]=(D[c,e][0],D[c,e][1]*k)
    print('%s: region  M insn  K miss  M cyc'%c); T=collections.OrderedDict()
    for n in dict.fromkeys(r[1] for r in reg):
        v=[sum(x for a,x in D[c,e][0].items() if R.get(a)==n)*D[c,e][1] for e in EV]
        T[n]=v
        if v[0]: print('  %-16s %6.2f %6.1f %6.2f'%(n,v[0]/1e6,v[1]/1e3,v[2]/1e6))
    s=[sum(v[i] for v in T.values()) for i in range(3)]; t=[sum(D[c,e][0].values())*D[c,e][1] for e in EV]
    print('  %-16s %6.2f %6.1f %6.2f   of all %.2f %.1f %.2f'%('sum',s[0]/1e6,s[1]/1e3,s[2]/1e6,t[0]/1e6,t[1]/1e3,t[2]/1e6))
