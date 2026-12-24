#!/bin/bash
# fzl.sh NAME: the mutation, the report and clang's words for each lost or too strict finding of fz.sh's run NAME
S=/tmp/claude-0/s/895168080754/scratchpad; W=$S/B2/tests/wavefront
for x in $(grep "^lost\|^too strict\|^crash" $S/fz/$1.verdict | sed 's/^too strict/too_strict/' | awk '{print $2}'); do b=$(echo $x | sed 's/-[0-9]*-[0-9]*\.c$//'); o=$(find $W /home/user/buster/build/one-reader -name $b.c 2>/dev/null | head -1); echo "== $x"; diff $o $S/fz/$1/$x | cut -c1-260 | head -8; $S/bin/${TREE:-B2}/wf-opt -O2 --opt-report -w -I$(dirname $o) -c $S/fz/$1/$x -o /dev/null 2>&1 | cut -c1-200 | head -4; clang -std=gnu17 -w -fsyntax-only -I$(dirname $o) $S/fz/$1/$x 2>&1 | grep error | head -1 | cut -c1-220; done
