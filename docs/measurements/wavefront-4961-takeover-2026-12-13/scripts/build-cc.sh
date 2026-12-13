#!/usr/bin/env bash
# usage: build-cc.sh TREE OUT PAD [extra clang flags...]  production driver with a padding object linked first
set -euo pipefail
tree="$1"; out="$2"; pad="$3"; shift 3
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
mkdir -p "$out"
PADSRC=$HOME/buster-fast-bench/wf-4961-claude/wf_pad.c
cd "$tree"
$CC -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc "$@" -c tools/wavefront/wf_cc.c -o "$out/wf_cc.o"
$CC -O2 -c -DWF_PAD_BYTES="$pad" "$PADSRC" -o "$out/pad.o"
$CC -static "$out/pad.o" "$out/wf_cc.o" "$@" -o "$out/buster-wf-cc"
nm "$out/buster-wf-cc" | grep -E " (wf_text_pad|main|wf_lower_function_body_fast|wf_lower_expr_complex|wf_lex_tile|wf_pp_expand_tile_phase2_cold|wf_encode_flush|wf_intern_batch_t1s_4w)$" | sort > "$out/nm-hot.txt"
sha256sum "$out/buster-wf-cc" | cut -c1-16
