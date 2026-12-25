# step1-cycles.py FILE: medians of stat.sh's rounds (without the first) for main and step 1, by placement, in M cycles
import collections,statistics as st,sys
D=collections.defaultdict(list); O=collections.defaultdict(set)
for l in open(sys.argv[1]):
    p=l.split()
    if p[0] in ('base','head') and int(p[2])>0:
        assert p[3]=='0',l
        D[(p[0],int(p[1]))].append([int(x)/1e6 for x in p[4:9]]); O[int(p[1])].add(p[10])
pads=sorted(O); assert all(len(O[p])==1 for p in pads),'the objects differ'
m=lambda a,p,f:st.median(f(r) for r in D[(a,p)])
F=[('user',lambda r:r[0]),('kernel',lambda r:r[1]),('together',lambda r:r[0]+r[1]),('instructions',lambda r:r[2]),('mispredicts',lambda r:r[4])]
print('| placement | main user | here | main kernel | here | together | here | |\n| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
for p in pads:
    v=[m(a,p,f) for _,f in F[:3] for a in ('base','head')]
    print('| p%d | %s | %+.2f%% |'%(p,' | '.join('%.2f'%x for x in v),100*(v[5]/v[4]-1)))
v=[st.mean(m(a,p,f) for p in pads) for _,f in F for a in ('base','head')]
print('| **mean** | %s | **%+.2f%%** |'%(' | '.join('%.2f'%x for x in v[:6]),100*(v[5]/v[4]-1)))
print('\nInstructions %.1f M to %.1f M, mispredicts %.0f k to %.0f k, %d runs of each arm at each placement, one object for both.'%(v[6],v[7],v[8]*1e3,v[9]*1e3,len(D[('base',pads[0])])))
