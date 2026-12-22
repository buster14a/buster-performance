#!/usr/bin/env bash
# benchpress side: buildg.sh TREE [flags]: stage driver, shipped driver, and the shipped driver with line tables (same .text), into bin-TREE.
set -euo pipefail
. "$HOME/buster-fast-bench/4961-ceiling-claude/scripts/corp.sh"
S="$ROOT/$1"; O="$ROOT/bin-$1"; shift; mkdir -p "$O"
F=(-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -mllvm -enable-ipra -I"$S/src" "$@")
L=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)
"$CLANG" "${F[@]}" -g "$S/tools/wavefront/wf_driver.c" -o "$O/buster-wf" -lm &
"$CLANG" "${F[@]}" "${L[@]}" "$S/tools/wavefront/wf_cc.c" -o "$O/buster-wf-cc" &
"$CLANG" "${F[@]}" -gline-tables-only "${L[@]}" "$S/tools/wavefront/wf_cc.c" -o "$O/buster-wf-ccg" &
wait
for b in buster-wf-cc buster-wf-ccg; do objcopy -O binary -j .text "$O/$b" /dev/stdout | sha256sum | cut -c1-16; done
