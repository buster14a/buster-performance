#!/usr/bin/env bash
# usage: build-cc3.sh TREE OUT PAD [extra compile flags...] : build-cc2.sh's production driver (padding object linked
# first, start-up frame registration wrapped) with extra compile flags, e.g. -g, or -D_exit=exit for a census copy
set -euo pipefail
tree="$1"; out="$2"; pad="$3"; shift 3
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
mkdir -p "$out"
PADSRC=$HOME/buster-fast-bench/wf-4961-claude/wf_pad.c
cd "$tree"
$CC -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc "$@" -c tools/wavefront/wf_cc.c -o "$out/wf_cc.o"
$CC -O2 -c -DWF_PAD_BYTES="$pad" "$PADSRC" -o "$out/pad.o"
$CC -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info "$out/pad.o" "$out/wf_cc.o" -o "$out/buster-wf-cc"
sha256sum "$out/buster-wf-cc" | cut -c1-16
