#!/bin/bash
# fz.sh SEED COUNT BIN: one round for both of BIN's drivers against clang -O0
S=/tmp/claude-0/s/400203244481/scratchpad; d=$S/fz/$1; mkdir -p $d; B=$3
python3 $S/fuzz.py $1 $2 $d && cd $d || exit 1
clang -w -std=gnu11 -O0 -c m.c -o m.o & clang -w -std=gnu11 -O0 -c t.c -o tc.o & 
$B/buster-wf-cc -c t.c -o t0.o || echo "seed $1: wf-cc refuses"; $B/buster-wf-opt -O2 -c t.c -o t2.o || echo "seed $1: wf-opt refuses"
wait
for v in c 0 2; do clang m.o t$v.o -o x$v 2>&1 | head -5 && timeout 60 ./x$v > o$v.txt || echo "seed $1 $v: exit $?"; done
grep -E "fault |outside" oc.txt | head -3
for v in 0 2; do cmp -s oc.txt o$v.txt && echo "seed $1 $v ok: $(tail -1 o$v.txt), $(grep -c '^s' o$v.txt) records" || { echo "seed $1 $v DIFFERS: $(tail -1 o$v.txt) (clang $(tail -1 oc.txt))"; diff oc.txt o$v.txt | head -${4:-6}; }; done
