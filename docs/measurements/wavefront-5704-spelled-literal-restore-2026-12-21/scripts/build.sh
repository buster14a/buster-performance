#!/usr/bin/env bash
# build.sh NAME TREE [DEFINES...]: static buster-wf-cc from TREE as cc-NAME, CI's clang 23.1.4, the guide's build line with -g.
set -euo pipefail
DIR=~/buster-fast-bench/5704-claude
CLANG=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
NAME="$1"; SRC="$DIR/$2"; shift 2
cd "$DIR"
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I"$SRC/src" "$@" -c "$SRC/tools/wavefront/wf_cc.c" -o "$NAME.o"
"$CLANG" -O3 -g -march=znver5 -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "$NAME.o" -o "cc-$NAME"
sha256sum "cc-$NAME"
echo "build $NAME exit 0"
