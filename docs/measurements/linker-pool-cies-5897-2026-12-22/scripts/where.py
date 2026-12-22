import collections, statistics as st, sys
P=('16','32','48','64'); R='/home/user/buster/build/5897/gate/results/'
for spec in sys.argv[1:]:
    inp,hold,lanes=spec.split(':'); d=collections.defaultdict(lambda: collections.defaultdict(list))
    for l in open(R+inp+'-'+hold+'/'+lanes+'.raw.tsv'):
        c,r,k,v=l.rstrip('\n').split('\t'); d[k][c].append(float(v))
    ks=[k for k in d if k!='minflt' and all(d[k][a+'-'+p] for a in('base','head') for p in P)]
    m=lambda k,a,p: st.median(d[k][a+'-'+p]); f=lambda k:1000*st.mean(m(k,'head',p)-m(k,'base',p) for p in P)
    print(spec,'wall base %.2f'%st.mean(m('wall','base',p) for p in P))
    for k in sorted(ks,key=lambda k:-abs(f(k)))[:9]: print('   %-20s %+6.0f us | base %s | head %s'%(k,f(k),' '.join('%.2f'%m(k,'base',p) for p in P),' '.join('%.2f'%m(k,'head',p) for p in P)))
