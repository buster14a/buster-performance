import glob,re,statistics as st,collections,sys
D='/tmp/claude-0/s/634105549498/scratchpad/raw/'
R=collections.defaultdict(dict)
for f in glob.glob(D+'*.raw'):
    c,n=re.match(r'.*/(\w+)-(\d+)\.raw',f).groups()
    s=collections.defaultdict(list)
    for l in open(f):
        m=re.search(r'state=self',l)
        if not m or 'warmup' in l or 'first' in l: continue
        a=re.search(r'label=(\S+)',l).group(1)
        cp=re.search(r'\bcopy=(\d+)',l).group(1)
        s[a,cp].append(float(re.search(r'wall_ns=([\d.]+)',l).group(1)))
    m=collections.defaultdict(list)
    for (a,cp),v in s.items(): m[a].append(st.median(v))
    R[c][int(n)]={a:(st.mean(v),max(v)/min(v)-1) for a,v in m.items()}
rows=[]
for c in ['sqlite','shell','lua','musl','radbin','lnk','raddbg']:
    if c not in R: continue
    h=[];g=[]
    for n in sorted(R[c]):
        x=R[c][n]; b=x['main'][0]; h.append(x['head'][0]/b); g.append(x['main-again'][0]/b)
        if '-v' in sys.argv: print('%s p%d main %.3f head %.4f main-again %.4f spread %.2f%%'%(c,n,b/1e6,h[-1],g[-1],100*x['main'][1]))
    print('%-7s pads %d  p0 %.4f  mean %.4f  slowest %.4f | main again mean %.4f range %.4f-%.4f'%(c,len(h),h[0],st.mean(h),max(h),st.mean(g),min(g),max(g)))
