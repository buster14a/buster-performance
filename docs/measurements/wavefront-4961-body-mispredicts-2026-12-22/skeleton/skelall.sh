#!/usr/bin/env bash
# benchpress side: skelall.sh: every arm of the dispatch skeleton, median of three fresh processes. chained: the first version's work.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh
"$CLANG" -O3 -march=znver5 -DCHAIN=0 -o proto/s0 proto/src/skel.c & "$CLANG" -O3 -march=znver5 -DCHAIN=0 -DSHARED=1 -o proto/s1 proto/src/skel.c & "$CLANG" -O3 -march=znver5 -DCHAIN=1 -o proto/sc proto/src/skel.c & wait
med() { sort -t: -k2 | sed -n 2p | sed 's/.wfr arm//; s/sem 0 chunk//; s/fresh [01] pass 0//; s/  end.*//'; }
run() { tag=$1 bin=$2 c=$3; shift 3; for i in 1 2 3; do MERGES=merges/${c}_r${R:-2}.txt taskset -c 2 proto/$bin trace/$c.wfr "$@"; done | med | sed "s/^/$tag  /"; }
for c in sqlite raddbg lua; do
  run "tests in order       " s0 $c a 0 4096 1; run "threaded             " s0 $c c 0 4096 1; run "call script          " s0 $c d 0 4096 1; run "call script, fresh   " s0 $c d 0 1000000 1 1
  for m in 32 64 128 256; do run "fused, operand first " s0 $c f 0 $m 1; done
  R=0 run "fused, any           " s0 $c f 0 64 1; R=1 run "fused, in a statement" s0 $c f 0 64 1; R=3 run "fused, across        " s0 $c f 0 64 1
  run "tests, primed        " s0 $c h 0 64 1
  for a in g G; do run "inlined $a            " s0 $c $a 0 4096 1; done; for a in a g G r R; do run "shared $a             " s1 $c $a 0 4096 1; done
  run "chained tests        " sc $c a 0 4096 1; run "chained threaded     " sc $c c 0 4096 1; run "chained call script  " sc $c d 0 4096 1; run "chained fused        " sc $c f 0 64 1
done
echo "prediction paid (2,000 tokens, last of 60 passes)"; for b in s0 sc; do for a in a c; do LIMIT=2000 FROM=20000 taskset -c 2 proto/$b trace/sqlite.wfr $a 0 4096 60 | tail -1 | sed 's/fresh.*pass 59//; s/  end.*//' | sed "s/^/$b /"; done; done
