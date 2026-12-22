# lines.py CORPUS BUILD...: 64-byte code lines that hold 50/80/90/95/99% of the sampled ops, all user code and the evaluator with the statement loop.
import sys,bisect,collections
c=sys.argv[1]
fam=lambda f:f.startswith('wfs_') or f in('wf_eval_expr','wf_eval_expr_scan','wf_lower_function_body_fast','wf_emit_cond','wf_shape_make','wf_shape_body')
def cov(d):
    t=sum(d.values()); s=0; o=[]; q=[.5,.8,.9,.95,.99]
    for i,v in enumerate(sorted(d.values(),reverse=True),1):
        s+=v
        while q and s>=q[0]*t: o.append(i); q.pop(0)
    return o,len(d)
for b in sys.argv[2:]:
    nm=[l.split() for l in open('out/iw/%s_%s.nm'%(b,c))]; ad=[int(x[0],16) for x in nm]
    a=collections.Counter(); e=collections.Counter()
    for l in open('out/iw/%s_%s.txt'%(b,c)):
        t=l.split(); x=int(t[0],16); f=nm[bisect.bisect_right(ad,x)-1][2]; a[x>>6]+=int(t[1])
        if fam(f): e[x>>6]+=int(t[1])
    print('%-6s %-8s all code: lines %s of %d; evaluator and loop: %s of %d'%(b,c,*cov(a),*cov(e)))
