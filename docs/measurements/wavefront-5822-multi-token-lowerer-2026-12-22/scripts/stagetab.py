# stagetab.py "CORPORA" "BUILD=LABEL ...": FUNC_BODY and all stages of each build, mean of three rounds at placements 0, 48 and 1040, from fbstage.sh's raw files.
import glob,sys,statistics as st
def load(b,c):
    r=[]
    for f in glob.glob('out/fbs/%s_%s_[123].txt'%(c,b)):
        n=0; d={}
        for l in open(f):
            if l.startswith('Pass'): n=int(l.split()[1])
            t=l.split()
            if t and t[0] in('FUNC_BODY','SUM_STAGES') and len(t)>4: d[t[0],n]=[float(x) for x in t[1:]]
        if d: r.append(d)
    return r
print('%-7s %-24s %9s %8s %8s %9s %9s %11s | %9s %8s %8s'%('corpus','build','cycles M','insns M','misses K','L1I miss K','op-c miss M','stall slots M','all stages','insns M','misses K'))
for c in sys.argv[1].split():
    z=None
    for x in sys.argv[2].split():
        b,l=x.split('='); R=[d for p in('','48','1040') for d in load(b+p,c)]
        if not R: continue
        m=lambda k,n,i: st.mean(d[k,n][i] for d in R if (k,n) in d)
        v=[m('FUNC_BODY',1,0),m('FUNC_BODY',1,1),m('FUNC_BODY',1,4),m('FUNC_BODY',2,2),m('FUNC_BODY',3,0),m('FUNC_BODY',3,2),m('SUM_STAGES',1,0),m('SUM_STAGES',1,1),m('SUM_STAGES',1,4)]
        z=z or v
        print('%-7s %-24s %9.2f %8.2f %8.1f %9.0f %11.2f %11.2f | %9.2f %8.2f %8.1f   FUNC_BODY %+.1f%%, all %+.1f%%'%((c,l.replace('_',' '))+tuple(v)+(100*(v[0]/z[0]-1),100*(v[6]/z[6]-1))))
