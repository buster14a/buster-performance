#!/bin/bash
# nkbuild.sh TREE OUT [FLAG]: TREE's work tree with the comparison of names, as a driver
S=/tmp/claude-0/s/895168080754/scratchpad; T=$S/nkt-$(basename $2); rm -rf $T; mkdir $T; (cd $1 && git ls-files -z src tools/wavefront | xargs -0 tar -cf -) | tar -xf - -C $T
python3 $S/tools/namecheck.py $T || exit 1
$S/tools/build1.sh $T $2 tools/wavefront/wf_opt_cc.c ${3:+$3} 2>&1 | grep -E "error" -A5 | head -20
