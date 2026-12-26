# Kernel samples: each arm's median cycles per call at each placement, against the base build's at that placement.
import csv,glob,lzma,os,statistics as st,sys,collections
d=sys.argv[1]; v=collections.defaultdict(list); info={}; bad=0; out={}
for f in glob.glob(os.path.join(d,'pad*.tsv.xz')):
    for r in csv.DictReader(lzma.open(f,'rt'),delimiter='\t'):
        k=(r['case'],r['n']); v[k,r['layout'],r['arm']].append(int(r['cycles'])/int(r['calls'])); info[k]=(r['mu'],r['lambda'])
        o=(r['out0'],r['out1'],r['out2']); bad+= out.setdefault((k,r['round']),o)!=o
        bad+= r['enabled']!=r['running']
arms=sorted({a for _,_,a in v}); lay=sorted({l for _,l,_ in v},key=int)
print('placements',' '.join(lay),'| arms',' '.join(arms),'| samples per cell',sorted({len(x) for x in v.values()}),'| disagreements',bad)
print('case\tn\tmu\tlambda\tbase cycles\t'+'\t'.join(a+'/base (min..max over placements)' for a in arms if a!='base'))
for k in info:
    row=[]
    m={(l,a):st.median(v[k,l,a]) for l in lay for a in arms if (k,l,a) in v}
    for a in arms:
        if a=='base': continue
        q=[m[l,a]/m[l,'base'] for l in lay if (l,a) in m]
        row.append('%.5g..%.5g'%(min(q),max(q)))
    print(k[0],k[1],*info[k],'%.5g'%st.median(m[l,'base'] for l in lay),*row,sep='\t')
