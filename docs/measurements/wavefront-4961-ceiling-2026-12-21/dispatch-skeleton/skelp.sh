#!/usr/bin/env bash
# benchpress side: arms a and c at two more code placements.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh
for al in 32 128; do
  "$CLANG" -O3 -march=znver5 -falign-functions=$al -o proto/skel$al proto/src/skel.c || exit 1
  for c in sqlite raddbg lua; do for a in a b c; do
    for i in 1 2 3; do taskset -c 2 proto/skel$al trace/$c.wfr $a 0 4096 1 0; done | sort -t: -k2 | sed -n 2p | sed "s/^/align $al /"
  done; done
done
