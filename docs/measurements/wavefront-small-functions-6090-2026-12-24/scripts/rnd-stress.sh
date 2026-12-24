#!/bin/bash
# Csmith's programs with small limits in the inliner: 40 for each build, half of the builds with every function always_inline too
O=/home/user/w/s2out; s=27001
for v in depth2 depth4 kept1 objects2 states room masks lists grow much; do D=/home/user/w/rnd/st-$v; rm -rf $D; mkdir -p $D
    for m in "" --inline; do nice -n 5 $O/wf_opt_diff csmith $m --allow-refusals --seeds $s..$((s + 29)) --wf-cc $O/buster-wf-cc --wf-opt $O/st-$v --objcheck $O/wf_objcheck --known /home/user/w/small/tests/wavefront/opt_exec/csmith_known.tsv --jobs 4 --dir $D/cs$m > $D/cs$m.txt 2>&1; echo "$v $m exit $? $(grep '^  O2:' $D/cs$m.txt) $(grep '^  O1:' $D/cs$m.txt)"; s=$((s + 30)); done; done
echo done
