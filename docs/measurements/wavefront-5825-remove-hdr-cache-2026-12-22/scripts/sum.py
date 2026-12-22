import re,glob,sys,statistics as st
R=sys.argv[1]
for f in sorted(glob.glob(R+'/out/*pads*.txt')):
    m={x[0]:(float(x[1]),float(x[2])) for x in re.findall(r'^  (\S+) +after itself mean= *([\d.]+) ms.*?after other mean= *([\d.]+)',open(f).read(),re.M)}
    q=[m['head-p%d'%p][0]/m['base-p%d'%p][0] for p in (0,1040,2096,3136)]
    b=[m['base-p%d'%p][0] for p in (0,1040,2096,3136)]
    print(f.split('/')[-1][:-4].ljust(16),' '.join('%.4f'%x for x in q),'mean %.4f'%st.mean(q),'main placement spread %.2f%%'%(100*(max(b)/min(b)-1)))
for f in sorted(glob.glob(R+'/out/*counts.csv')):
    d={}
    for l in open(f):
        a=l.split(None,2)
        if len(a)==3 and ',' in a[2]:
            c=a[2].split(','); d.setdefault((c[2],a[0]),[]).append(float(c[0]))
    print(f.split('/')[-1][:-11].ljust(10),' '.join('%s %.4f'%(e,st.median(d[e,'head'])/st.median(d[e,'base'])) for e in ('instructions:u','branches:u','branch-misses:u','cycles:u','page-faults')), 'insns/main %.0f'%st.median(d['instructions:u','base']))
