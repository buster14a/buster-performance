# hotlines.py CORPUS BUILD [n]: lines a function needs among the lines that hold 95% of the evaluator's and loop's ops, and its share of those ops.
import sys,bisect,collections
c,b=sys.argv[1:3]; n=int(sys.argv[3]) if len(sys.argv)>3 else 60
fam=lambda f:f.startswith('wfs_') or f in('wf_eval_expr','wf_eval_expr_scan','wf_lower_function_body_fast','wf_emit_cond','wf_shape_make','wf_shape_body')
nm=[l.split() for l in open('out/iw/%s_%s.nm'%(b,c))]; ad=[int(x[0],16) for x in nm]
e=collections.Counter(); own=collections.defaultdict(collections.Counter)
for l in open('out/iw/%s_%s.txt'%(b,c)):
    t=l.split(); x=int(t[0],16); f=nm[bisect.bisect_right(ad,x)-1][2]
    if fam(f): e[x>>6]+=int(t[1]); own[x>>6][f]+=int(t[1])
tot=sum(e.values()); s=0; L=collections.Counter(); O=collections.Counter()
for ln,v in e.most_common():
    if s>=.95*tot: break
    s+=v; w=own[ln]
    for f,x in w.items(): L[f]+=x/v; O[f]+=x
print('%s %s: %.0f lines hold 95%%'%(b,c,sum(L.values())))
print('  '.join('%s %.1f(%.1f%%)'%(f.replace('wfs_',''),x,100*O[f]/tot) for f,x in L.most_common(n)))
