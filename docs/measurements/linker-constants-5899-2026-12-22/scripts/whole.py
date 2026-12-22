# whole.py RESULTS: whole links by this branch against main's, with the default options and with --merge-strings: medians
# over the rounds at each of four code offsets, the ratios averaged in the logarithm over the offsets, and 95% intervals from
# resampling the rounds. The limit for the default options is +1% at the interval's upper end.
import sys,os,random,math,collections,statistics as st
root=sys.argv[1]; random.seed(5899); P=('16','32','48','64'); D=collections.defaultdict(lambda: collections.defaultdict(dict))
for d in sorted(x for x in os.listdir(root) if os.path.isdir(os.path.join(root,x)) and x[-2:] in ('-a','-b','-c','-d') and not x.startswith('edits')):
    i,h=d.rsplit('-',1)
    if open(os.path.join(root,d,'check.txt')).read().count('exit 0')!=2 if os.path.exists(os.path.join(root,d,'check.txt')) else True: print('left out:',d); continue
    for l in ('1t','mt'):
        f=os.path.join(root,d,l+'.raw.tsv')
        for x in open(f) if os.path.exists(f) else []:
            c,r,k,v=x.rstrip('\n').split('\t')
            if k=='wall': D[i,l][c][h,int(r)]=float(v)
over=[]; print('| Input | Lanes | main | here | Default, 95% (limit +1%) | main, both | here, both | Both, 95% |\n| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |')
for (i,l),C in sorted(D.items()):
    k=sorted(set.intersection(*(set(v) for v in C.values()))); n=len(k); V={c:[C[c][q] for q in k] for c in C}
    med=lambda c,s:st.median([V[c][j] for j in s])
    def ci(a,b):
        f=lambda s:100*(math.exp(sum(math.log(med(a+p,s)/med(b+p,s)) for p in P)/4)-1); v=sorted(f([random.randrange(n) for _ in range(n)]) for _ in range(2000)); return f(range(n)),v[50],v[1949]
    m=lambda a:st.mean(med(a+p,range(n)) for p in P); d,e=ci('head-','base-'),ci('mhead-','mbase-')
    if d[2]>1: over.append((i,l,'%.2f'%d[2]))
    print('| %s | %s | %.2f | %.2f | %+.2f%% [%+.2f, %+.2f] | %.2f | %.2f | %+.2f%% [%+.2f, %+.2f] | n=%d'%(i,l,m('base-'),m('head-'),*d,m('mbase-'),m('mhead-'),*e,n))
print('over the limit:',over)
