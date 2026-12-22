import glob,re,statistics as st,collections,sys
D='/tmp/claude-0/s/634105549498/scratchpad/'+sys.argv[1]+'/'; b=sys.argv[2]
R=collections.defaultdict(lambda:collections.defaultdict(list))
for f in sorted(glob.glob(D+'*.raw')):
    c,n=re.match(r'.*/(\w+)-(\d+)\.raw',f).groups(); s=collections.defaultdict(list)
    for l in open(f):
        if 'state=self' not in l or 'warmup' in l: continue
        s[re.search(r'label=(\S+)',l).group(1),re.search(r'\bcopy=(\d+)',l).group(1)].append(float(re.search(r'wall_ns=(\d+)',l).group(1)))
    m=collections.defaultdict(list)
    for (a,cp),v in s.items(): m[a].append(st.median(v))
    for a in m: R[c][a].append(st.mean(m[a])/st.mean(m[b]))
for c in R:
    for a in R[c]: print('%-7s %-10s mean %.4f  %s'%(c,a,st.mean(R[c][a]),' '.join('%.4f'%x for x in R[c][a])))
