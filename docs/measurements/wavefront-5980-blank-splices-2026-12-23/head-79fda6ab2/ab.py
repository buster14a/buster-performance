import re,math,sys,glob
for f in sorted(glob.glob(sys.argv[1]+'/ab-*.log')):
    d={};r=[]
    for l in open(f):
        if l.startswith('== '):p=l.split()[-1];d={}
        m=re.match(r'\s+(\S+)\s+after itself mean=\s*([\d.]+)',l)
        if m:
            d[m[1]]=float(m[2])
            if len(d)==4:r.append((p,(d['head']+d['head-2'])/(d['main']+d['main-2'])))
    if r:print(f.split('/')[-1],' '.join(f'{p}:{x:.4f}' for p,x in r),f"mean {math.exp(sum(math.log(x) for _,x in r)/len(r)):.4f}")
