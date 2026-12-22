#!/usr/bin/env bash
# benchpress side: the op stream through one replicated indirect jump an operation, the longest-context predictor's bound, and the parse kernel's timing.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh
"$CLANG" -O3 -march=znver5 -o proto/dispatch proto/src/dispatch.c && "$CLANG" -O3 -march=znver5 -o proto/entropy proto/src/entropy.c -lm && "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -w -o proto/e2 proto/src/e2.c || exit 1
for c in sqlite raddbg lua shell; do echo "$c: $(taskset -c 2 proto/dispatch trace/$c.ops 0 2>&1 | head -1)"; proto/entropy trace/$c.ops 2>&1 | tail -3 | sed "s/^/$c: /"; done
for c in sqlite lua; do echo "== parse kernel, $c"; taskset -c 2 proto/e2 trace/$c.wfr 2>&1 | tail -12; done
