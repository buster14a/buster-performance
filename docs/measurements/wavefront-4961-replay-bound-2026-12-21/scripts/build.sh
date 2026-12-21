#!/usr/bin/env bash
# Stock and census drivers from one tree, one flag apart.
set -euo pipefail
ROOT="$HOME/buster-fast-bench/replay-main-claude"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
S="$ROOT/src"
mkdir -p "$ROOT/bin"
F=(-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$S/src")
"$CLANG" "${F[@]}" "$S/tools/wavefront/wf_driver.c" -o "$ROOT/bin/buster-wf" -lm &
"$CLANG" "${F[@]}" -DBUSTER_WF_REPLAY_CENSUS=1 "$S/tools/wavefront/wf_driver.c" -o "$ROOT/bin/buster-wf-replay" -lm &
wait
"$ROOT/bin/buster-wf" --version >/dev/null 2>&1 || true
sha256sum "$ROOT/bin/buster-wf" "$ROOT/bin/buster-wf-replay"
echo built
