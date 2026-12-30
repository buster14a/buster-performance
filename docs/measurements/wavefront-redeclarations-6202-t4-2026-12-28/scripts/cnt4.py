import sys,collections,statistics as st
d=collections.defaultdict(list); arms=[]
for l in open(sys.argv[1]):
    u,p,a,c,e,v=l.split(); d[(u,int(p),a,e.split(':')[0])].append(float(v)); arms+= [a] if a not in arms else []
ev=['instructions','cycles','branch-misses','L1-icache-load-misses','L1-dcache-load-misses']; P=sorted({k[1] for k in d})
for u in sorted({k[0] for k in d}):
    for a in arms[1:]:
        print(u,a,'cycles by place',' '.join('%+.2f'%((st.median(d[(u,p,a,'cycles')])/st.median(d[(u,p,arms[0],'cycles')])-1)*100) for p in P))
        print('   mean',' '.join('%s %+.2f%%'%(e,(st.mean(st.median(d[(u,p,a,e)])/st.median(d[(u,p,arms[0],e)]) for p in P)-1)*100) for e in ev))
