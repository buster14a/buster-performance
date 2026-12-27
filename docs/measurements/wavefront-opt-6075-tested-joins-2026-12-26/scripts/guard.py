# guard.py PLAIN.txt: #5520's rule, medians of the interleaved pairs of user cycles at placements 1, 2 and 3; then the mean over all twelve builds with its standard error
import collections,statistics as st,sys,math
D=collections.defaultdict(list)
for l in open(sys.argv[1]):
    p=l.split()
    if l[0]!='#': assert p[3]=='0'; D[(p[0],p[1],p[9])].append(int(p[4]))
print('| | Limit | Placement 1 | 2 | 3 | Geometric mean of the three | Twelve builds |\n| --- | ---: | ---: | ---: | ---: | ---: | ---: |')
for p,n,lim in [('st','speedtest1',1.01),('rad','`radbin`',1.01),('lua.arithmetic','`arithmetic`',1.02),('lua.calls','`calls`',1.02),('lua.closures','`closures`',1.02),('lua.strings','`strings`',1.02),('lua.tables','`tables`',1.02),('link','`radlink`',1.01)]:
    r=[st.median(y/x for x,y in zip(D[(p,'T',s)],D[(p,'Q',s)])) for s in '123']; k=len(D[(p,'T','1')])
    b=[st.mean(D[(p,'Q',str(s))])/st.mean(D[(p,'T',str(s))]) for s in range(1,13)]
    print('| %s | %.2f | %s | %.4f | %.4f ±%.4f |'%(n,lim,' | '.join(('**%.4f**' if x>lim else '%.4f')%x for x in r),math.prod(r)**(1/3),st.mean(b),st.stdev(b)/math.sqrt(12)))
print('pairs a placement:',k)
