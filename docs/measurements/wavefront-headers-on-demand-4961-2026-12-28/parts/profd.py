import sys,re,collections
D=collections.defaultdict(lambda:collections.Counter()); cur=None
for l in open(sys.argv[1]):
    m=re.match(r'== (\w+)\.(\w+)\.data',l)
    if m: cur=(m[1],m[2]); continue
    m=re.match(r'\s*([\d.]+)%\s+(\d+)\s+\[.\]\s+(\S+)',l)
    if m: D[cur][m[3]]+=int(m[2])
c=sys.argv[2]; a,b=D[(c,'main')],D[(c,'label')]; T=sum(a.values()); print(c,'main',T,'label',sum(b.values()))
for n in sorted(set(a)|set(b),key=lambda n:-abs(b[n]-a[n]))[:int(sys.argv[3])]: print('%-46s %6d %6d %+6d  %+.2f%%'%(n[:46],a[n],b[n],b[n]-a[n],100*(b[n]-a[n])/T))
