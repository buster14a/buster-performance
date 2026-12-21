#!/usr/bin/env bash
# usage: build.sh TREE OUTDIR [extra -D flags]   the stage driver and the shipped driver of one source tree.
set -euo pipefail
. "$HOME/buster-fast-bench/4961-ceiling-claude/scripts/corp.sh"
S="$1"; O="$2"; shift 2; mkdir -p "$O"
F=(-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -mllvm -enable-ipra -I"$S/src" "$@")
"$CLANG" "${F[@]}" -g "$S/tools/wavefront/wf_driver.c" -o "$O/buster-wf" -lm &
"$CLANG" "${F[@]}" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "$S/tools/wavefront/wf_cc.c" -o "$O/buster-wf-cc" &
wait
sha256sum "$O/buster-wf" "$O/buster-wf-cc"
