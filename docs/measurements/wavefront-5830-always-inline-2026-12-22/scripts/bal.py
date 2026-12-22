import glob,re,statistics as st,collections
R=collections.defaultdict(dict)
for f in glob.glob('/tmp/claude-0/s/634105549498/scratchpad/raw7/*.raw'):
    c,n=re.match(r'.*/(\w+)-(\d+)\.raw',f).groups(); s=collections.defaultdict(list)
    for l in open(f):
        if 'state=self' not in l or 'warmup' in l: continue
        s[re.search(r'label=(\S+)',l).group(1),re.search(r'\bcopy=(\d+)',l).group(1)].append(float(re.search(r'wall_ns=(\d+)',l).group(1)))
    m=collections.defaultdict(list)
    for (a,cp),v in s.items(): m[a].append(st.median(v))
    if len(m)==4: R[c][int(n)]={a:st.mean(v) for a,v in m.items()}
for c in ['sqlite','shell','lua','musl','radbin','lnk','raddbg']:
    if c in R:
        h=[(x['h1']+x['h2'])/(x['m1']+x['m2']) for _,x in sorted(R[c].items())]; k=[x['m2']/x['m1'] for x in R[c].values()]
        print('%-7s %d mean %.4f slowest %.4f  m2/m1 %.4f  %s'%(c,len(h),st.mean(h),max(h),st.mean(k),' '.join('%.4f'%x for x in h)))
