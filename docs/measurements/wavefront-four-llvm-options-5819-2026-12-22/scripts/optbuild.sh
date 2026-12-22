#!/usr/bin/env bash
# optbuild.sh: buster-wf-opt of both trees at placements 0, 48 and 1040, from each guide's own build line plus the placement define.
set -euo pipefail
. "$HOME/buster-fast-bench/5819-claude/scripts/corp.sh"; export PATH="$CLANG_DIR/bin:$PATH"; pids=()
for a in base head; do l=$(grep -m1 '^clang .*wf_opt_cc\.c -o build/buster-wf-opt$' "$ROOT/$a/docs/commands/wavefront.md")
  for p in 0 48 1040; do ( cd "$ROOT/$a"; eval "${l% -o build/buster-wf-opt} -DBUSTER_WF_HOT_PAD_BYTES=$p -o $ROOT/bin-$a/buster-wf-opt-p$p" ) & pids+=($!); done; done
for p in "${pids[@]}"; do wait "$p"; done; sha256sum "$ROOT"/bin-*/buster-wf-opt*
