#!/usr/bin/env bash
# build.sh: stock and census static drivers from tree/, CI's clang 23.1.4, the flags of the ceiling review's build_one.sh.
set -euo pipefail
DIR=~/buster-fast-bench/m0-census-claude
CLANG=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
SRC="$DIR/tree"
CFLAGS="-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I$SRC/src"
LD="-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start"
cd "$DIR"
"$CLANG" $CFLAGS -c "$SRC/tools/wavefront/wf_cc.c" -o stock.o &
"$CLANG" $CFLAGS -DBUSTER_WF_M0_CENSUS -c "$SRC/tools/wavefront/wf_cc.c" -o census.o &
wait
"$CLANG" $CFLAGS $LD stock.o -o cc-stock
"$CLANG" $CFLAGS $LD census.o -o cc-census
"$CLANG" -O2 -Wall -Wextra -Werror thpoff.c -o thpoff
sha256sum cc-stock cc-census thpoff
"$CLANG" --version | head -1
echo "build exit 0"
