#!/usr/bin/env bash
# benchpress side: the dispatch skeleton's arms, three fresh processes each.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh
"$CLANG" -O3 -march=znver5 -o proto/skel proto/src/skel.c || exit 1
size proto/skel | tail -1
for c in ${CORPORA:-sqlite raddbg lua}; do for sem in ${SEMS:-0 1 2}; do for a in ${ARMS:-a b c d}; do
  for i in 1 2 3; do taskset -c 2 proto/skel trace/$c.wfr $a $sem ${CHUNK:-4096} ${PASSES:-1} ${FRESH:-0}; done | sort -t: -k2 | sed -n 2p
done; done; done
