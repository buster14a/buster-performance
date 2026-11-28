import sys, collections
sys.path.insert(0, '/home/user/work/census')
from rec import *
r = Rec(sys.argv[1]); g = r.g
print('records', len(g))
tagname = {v:k for k,v in DG.items()}
for t,c in sorted(collections.Counter(g['tag'].tolist()).items()): print('  %-12s %8d' % (tagname[t], c))
bb = g[g['tag']==DG['BODY_BEGIN']]; be = g[g['tag']==DG['BODY_END']]
print('bodies', len(bb), 'modes', collections.Counter(bb['a'].tolist()), 'tokens', int((be['pos']-bb['pos']).sum()), 'bailed', int(be['a'].sum()))
eb = g[g['tag']==DG['EXPR_BEGIN']]; ee = g[g['tag']==DG['EXPR_END']]
assert len(eb)==len(ee)
tok = (ee['pos']-eb['pos'])
print('expressions', len(eb), 'tokens', int(tok.sum()), 'bailed', int(ee['a'].sum()), 'dead', int(eb['b'].sum()), 'dead tokens', int(tok[eb['b']!=0].sum()))
print('  by flags (stop_at_comma|discard<<1|branch<<2|true<<3):', sorted(collections.Counter(eb['a'].tolist()).items()))
import numpy as np
print('  length percentiles', [int(np.percentile(tok, p)) for p in (10,25,50,75,90,99,100)], 'mean %.2f' % tok.mean())
n = g[g['tag']==DG['NODE']]
print('nodes', len(n), 'postfix-kind', int(n['y'].sum()))
c = collections.Counter((int(o),int(p)) for o,p in zip(n['a'].tolist(), n['y'].tolist()))
for (o,p),k in sorted(c.items(), key=lambda kv:-kv[1]): print('  %-14s %7d %5.2f%%' % (opname(o,p), k, 100.0*k/len(n)))
l = g[g['tag']==DG['LEAF']]
print('leaves', len(l), 'by kind', sorted(collections.Counter(l['a'].tolist()).items()))
print('  use_flags', sorted(collections.Counter(l['b'].tolist()).items()))
v = g[g['tag']==DG['VALUE']]
print('values', len(v), 'by kind (1 sizeof(type), 2 offsetof, 3 string)', sorted(collections.Counter(v['a'].tolist()).items()))
asked = collections.Counter()
for rr in (n, g[g['tag']==DG['EXPR_RESULT']], ee, g[(g['tag']==DG['CTX'])&(g['a']==9)]):
    for m in rr['x'][rr['x']!=0].tolist():
        for b in range(32):
            if m>>b&1: asked[b]+=1
names = {0:'binary_operands_quiet',1:'binary_questioned',2:'comparison_reported',3:'check_implicit_conv_full',4:'constant_conversion_quiet',5:'cast_size_questioned',6:'array_index_questioned',7:'stack_address_returned',8:'divisor_may_fold_zero',9:'string_plus',10:'sizeof_decays',11:'library_call_clean',12:'format_quiet',13:'nonnull_arguments_clean',14:'bitfield_constant_quiet',15:'compound_element_quiet',16:'sequenced_lazy',17:'parentheses_equality',18:'pointer_pair_valid',19:'push_flagged_symbol',20:'sizeof_array_param',21:'generic_shape_ok',22:'library_pure_query',23:'fval_convert_full',24:'same_paths',25:'sum_bounds',26:'stack_object_tokens',28:'constant_p_effects',29:'assert_rewrite',30:'switch_boolean',31:'checked_long_double'}
print('cold checks asked (records with the bit):')
for b,k in sorted(asked.items(), key=lambda kv:-kv[1]): print('  %-28s %7d' % (names.get(b,b), k))
ctx = g[g['tag']==DG['CTX']]
print('contexts', sorted(collections.Counter(ctx['a'].tolist()).items()))
print('args', int((g['tag']==DG['ARG']).sum()))
