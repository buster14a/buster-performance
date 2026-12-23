#!/usr/bin/env python3
# needs.py [-v]: what brings each lost error back: the switch, the shared walk, or a check in one of B1's own readers
import re,sys,collections
S=__import__('os').environ['WORK']+'/checks/'
ref=lambda x: x.startswith('1/no')
main={r[0]:r for r in (l.rstrip('\n').split('\t') for l in open(S+'main4.tsv'))}
rows=[l.rstrip('\n').split('\t') for l in open(S+'sites.tsv')]
helpers=re.compile(r'^(wf_fail|wf_expect|wf_check_unknown_builtin|wf_cast_invalid|wf_binop_operands_invalid)')
decl=re.compile(r'^wf_(lower_local_decl|stmt_local_decl|stmt_local_struct|local_fn_def)')
walk=re.compile(r'^wf_(eval_expr|lower_function_body_impl|eval_stmt_expr|stmt_expr_warm)$')
out=collections.defaultdict(list)
for r in rows:
    fr=[x.split('@')[0] for x in r[3:]]; i=next(k for k,n in enumerate(fr) if not helpers.match(n)); fr=fr[i:]
    d=next((k for k,n in enumerate(fr) if decl.match(n)),None); w=next((k for k,n in enumerate(fr) if walk.match(n)),None)
    if ref(main[r[0]][5]): g='1 the switch'
    elif fr[0] in ('wf_check_fn_aligns_cold','wf_lower_pragma_weak_cold','wf_lower_inline_asm_cold'): g='4 other'
    elif d is not None and (w is None or d<w): g='3 a declaration in the body'
    else: g='2 the shared walk'
    out[g].append((r[0],fr,r[1]))
for g in sorted(out):
    c=collections.Counter(fr[0][3:] for _,fr,_ in out[g]); print(f"{g}: {len(out[g])}   "+', '.join(f"{a} {b}" for a,b in c.most_common()))
    if '-v' in sys.argv and g[0] in '34':
        for n,fr,m in out[g]: print('     ',n,'|',re.sub(r'^line \d+: ','',m)[:58],'|',' < '.join(x[3:] for x in fr[:4]))
