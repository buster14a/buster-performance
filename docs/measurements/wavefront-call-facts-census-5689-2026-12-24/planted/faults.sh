#!/bin/bash
# run.sh W BUSTER: the counter with one planted fault at a time; the planted cases have to find each
W=$1; B=$2; cd $W
one() { # NAME PYTHON-REPLACEMENT
    python3 -I - "$1" "$2" "$3" <<'PY'
import sys
n,a,b=sys.argv[1:4]; s=open('census/wf_call_facts.c').read(); assert s.count(a)>=1,(n,s.count(a)); open(f'mut/{n}.c','w').write(s.replace(a,b,1))
PY
    clang -march=native -std=c17 -O1 -fno-strict-aliasing -w -I$B/src -I$B/tools/wavefront mut/$1.c -o mut/$1 -lm && timeout 10 ./mut/$1 --list planted=planted/planted.wfir > mut/$1.md 2> mut/$1.tsv
    [ $? = 124 ] && { echo "found $1: it never ends"; return; }
    r=$(python3 -I planted/check.py planted/expected.txt mut/$1.tsv mut/$1.md 2>&1 | tail -1); case "$r" in *" 0 wrong") echo "MISSED $1";; *) echo "found $1: $r";; esac
}
one taken 'F[c].live && !F[c].taken && !F[c].kept' 'F[c].live && !F[c].kept' &
one variadic '(BUSTER_WF_IR_FN_STATIC | BUSTER_WF_IR_FN_VARIADIC)) == BUSTER_WF_IR_FN_STATIC' 'BUSTER_WF_IR_FN_STATIC) == BUSTER_WF_IR_FN_STATIC' &
one global '(F[c].s.flags & (BUSTER_WF_IR_FN_STATIC | BUSTER_WF_IR_FN_VARIADIC)) == BUSTER_WF_IR_FN_STATIC' '(F[c].s.flags & BUSTER_WF_IR_FN_VARIADIC) == 0u' &
wait
one lastcall 'const Fact r = meet(was, &now, ty);' 'const Fact r = now;' &
one nullable 'r = is_nonnull(a) && is_nonnull(b) ? nonnull : any;' 'r = is_nonnull(a) || is_nonnull(b) ? nonnull : any;' &
one weights 'fn->weight[b] = wf_b2_loop_weight(' 'fn->weight[b] = 1u + 0u * wf_b2_loop_weight(' &
wait
one returns 'ret = meet(&ret, &now, f->ret_ty);' 'ret = now;' &
one edges 'goes = (c.v[0] != 0u) == (s == 0u);' 'goes = true;' &
one relocs 'F[g].taken = true;' '' &
wait
one signs 'case WF_IR_ICMP_SLT: r = sa < sb; break;' 'case WF_IR_ICMP_SLT: r = a < b; break;' &
one own 'F[g].reached = true;' 'F[g].reached = true; if (g == c) { continue; }' &
wait
