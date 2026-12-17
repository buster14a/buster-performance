#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5230-5250-agy"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
RES="$DIR/results"

# Build disposable wf_gates_forced that compiles buster-wf / buster-wf-cc / buster-wf-san with -DBUSTER_WF_FORCE_STACK_LOCALS=1
python3 - <<PY
src = open("$DIR/src_base/tools/wavefront/wf_gates.c").read()
src = src.replace('"-march=znver5", "-fno-strict-aliasing",', '"-march=znver5", "-fno-strict-aliasing", "-DBUSTER_WF_FORCE_STACK_LOCALS=1",')
open("$DIR/bin/wf_gates_forced.c", "w").write(src)
PY
"$CLANG" -O2 -Wall -Wextra -Werror "$DIR/bin/wf_gates_forced.c" -o "$DIR/bin/wf_gates_forced"

OUT="$RES/partA_wf_gates_stack_locals.txt"
{
  echo "=== PRE-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
  echo ""
} > "$OUT"

"$DIR/bin/wf_gates_forced" \
  --repo "$DIR/src_patch" \
  --corpus /var/lib/buster-9700x/corpora/preprocessor-391e729af658 \
  --ctest "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/ctest/tests/single-exec" \
  --lua "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua/lua-5.4.8/src" \
  --lua-scripts "$HOME/buster-fast-bench/4961-fable52/corpora/lua" \
  --rad "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad" \
  --clang "$CLANG" >> "$OUT" 2>&1

{
  echo ""
  echo "=== POST-RUN LOAD ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$OUT"
echo "DONE wf_gates_forced"
