#!/usr/bin/env bash
# build.sh ARM: builds one tree with its own guide's build lines: buster-wf-cc at placements 0, 48 and 1040 (the placement
# recipe), and buster-wf and buster-wf-opt. Into bin-ARM/.
set -euo pipefail
. "$HOME/buster-fast-bench/5819-claude/scripts/corp.sh"
export PATH="$CLANG_DIR/bin:$PATH"
cd "$ROOT/$1"; O="$ROOT/bin-$1"; rm -rf "$O" build; mkdir -p "$O" build
g=docs/commands/wavefront.md
wf=$(grep -m1 '^clang .*wf_driver\.c -o build/buster-wf ' $g); cc=$(grep -m1 '^clang .*wf_cc\.c -o build/buster-wf-cc$' $g); opt=$(grep -m1 '^clang .*wf_opt_cc\.c -o build/buster-wf-opt$' $g)
compile=$(grep -m1 'BUSTER_WF_HOT_PAD_BYTES=$n -Isrc' $g); link=$(grep -m1 'build/wf_cc_p${n}.o -o build/buster-wf-cc-p${n}' $g)
{ clang --version | head -1; echo "$wf"; echo "$cc"; echo "$opt"; echo "$compile"; } | tee "$O/lines.txt"
pids=()
eval "$wf" & pids+=($!)
eval "$cc" & pids+=($!)
eval "$opt" & pids+=($!)
for n in 0 48 1040; do ( eval "$compile"; eval "$link" ) & pids+=($!); done
for p in "${pids[@]}"; do wait "$p"; done
cp build/buster-wf build/buster-wf-cc build/buster-wf-opt build/buster-wf-cc-p* "$O/"
"$CLANG" -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o "$O/wf_bench" -lm
"$O/wf_bench" --check-placements "$O/buster-wf-cc-p0" "$O/buster-wf-cc-p48" "$O/buster-wf-cc-p1040"
sha256sum "$O"/buster-wf* | sed "s,$ROOT/,,"
