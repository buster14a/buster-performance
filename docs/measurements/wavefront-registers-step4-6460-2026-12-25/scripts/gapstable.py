# gapstable.py FILE ARM=NAME...: a Markdown table of user cycles against T, mean over the seeds with its standard error, for some arms of a gaps file
import collections,statistics as st,sys,math
D=collections.defaultdict(list)
for l in open(sys.argv[1]):
    p=l.split()
    if p and p[0][0]!='#':
        assert p[3]=='0',l
        D[(p[0],p[1],p[9])].append(int(p[4]))
arms=[x.split('=',1) for x in sys.argv[2:]]; seeds=sorted({k[2] for k in D},key=int)
L=['lua.arithmetic','lua.calls','lua.closures','lua.strings','lua.tables']
R=[(x[4:],[x]) for x in L]+[('**Lua, all five**',L),('**speedtest1**',['st']),('`radbin`',['rad']),('`radlink`',['link'])]
need=[p for _,q in R for p in q]; seeds=[s for s in seeds if all(D[(p,a,s)] for p in need for a in ['T']+[a for a,_ in arms])]
f=lambda q,a,s:sum(st.mean(D[(p,a,s)]) for p in q)
print('| User cycles, %d seeds | Today, M | %s |'%(len(seeds),' | '.join(n for _,n in arms))); print('| --- | ---: |'+' ---: |'*len(arms))
for n,q in R:
    c=[]
    for a,_ in arms:
        r=[100*(f(q,a,s)/f(q,'T',s)-1) for s in seeds]; c.append('%+.1f ±%.1f'%(st.mean(r),st.stdev(r)/math.sqrt(len(r))))
    print('| %s | %.0f | %s |'%(n,st.mean(f(q,'T',s) for s in seeds)/1e6,' | '.join(c)))
