# debugstep.py RESULTS...: convert.debug of head's default links against base's, 95% by resampling the rounds
import collections, statistics as st, random, sys, os
P=('16','32','48','64')
for R in sys.argv[1:]:
    random.seed(1)
    for i in ('synth_g','buster_self','synthcpp_g'):
        for l in ('1t','mt'):
            D=collections.defaultdict(dict)
            for h in 'abcd':
                f='%s/%s-%s/%s.raw.tsv'%(R,i,h,l)
                for x in open(f) if os.path.exists(f) else []:
                    c,r,k,v=x.rstrip('\n').split('\t')
                    if k=='convert.debug': D[c][h,int(r)]=float(v)
            K=sorted(D['base-16']); n=len(K)
            each=[100*(st.median(D['head-'+p].values())/st.median(D['base-'+p].values())-1) for p in P]
            f=lambda s:100*(st.mean(st.median(D['head-'+p][K[j]] for j in s)/st.median(D['base-'+p][K[j]] for j in s) for p in P)-1)
            b=sorted(f([random.randrange(n) for _ in range(n)]) for _ in range(1000))
            m=lambda a:st.mean(st.median(D[a+'-'+p].values()) for p in P)
            print('%-12s %-11s %s %6.2f %6.2f ms %+.2f%% [%+.2f, %+.2f] (%s) n=%d'%(os.path.basename(R),i,l,m('base'),m('head'),f(range(n)),b[25],b[975],' '.join('%+.1f'%e for e in each),n))
