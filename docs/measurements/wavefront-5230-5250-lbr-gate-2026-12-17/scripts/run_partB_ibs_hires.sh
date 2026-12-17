#!/usr/bin/env bash
set -euo pipefail
DIR="$HOME/buster-fast-bench/5230-5250-agy"
BIN="$DIR/base/buster-wf-nopie"
PROF="$DIR/prof_partB"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"

# ~5s each -> ~250K-300K IBS Op samples -> ~1,500-2,500 exact zero-skid BrnMisp (taken AND not-taken!)
taskset -c 2 perf record -q --raw-samples -e ibs_op/cnt_ctl=1/ -c 10007 -o "$PROF/sqlite3_ibs_op_hi.data" -- \
  "$BIN" --bench-warm 600 "$CORP/sqlite/sqlite3.c" /dev/shm/wf_pb_sq.o -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION >/dev/null

taskset -c 2 perf record -q --raw-samples -e ibs_op/cnt_ctl=1/ -c 10007 -o "$PROF/raddbg_ibs_op_hi.data" -- \
  "$BIN" --bench-warm 160 "$RAD/src/raddbg/raddbg_main.c" /dev/shm/wf_pb_rad.o -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"raddbg\" "-I$RAD/src" "-I$HDR/clang" "-I$HDR/gui" "-I$HDR/system" >/dev/null

rm -f /dev/shm/wf_pb_sq.o /dev/shm/wf_pb_rad.o
ls -lh "$PROF"/*_ibs_op_hi.data
echo "DONE IBS hi-res"
