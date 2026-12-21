#!/usr/bin/env bash
# build.sh TREE OUT: build the lean driver (OUT/wf-cc) and the same driver with the stage hook on (OUT/wf-cc-trace)
# from a buster tree. The traced driver's objects must equal the lean one's; trace.sh checks each run.
set -euo pipefail
tree=$(cd -- "$1" && pwd); out=$2
mkdir -p "$out"
out=$(cd -- "$out" && pwd)
src=$tree/tools/wavefront/wf_cc_trace_tmp.c
awk '
/^#define BUSTER_WF_ENABLE_TRACE 0/ { print "#define BUSTER_WF_ENABLE_TRACE 1"; next }
/^#include "wf_cc_start.c"/ { print; print "static WfPerfStages wf_tr_ps;"; next }
/eng\.pre_pool_off = !preamble_pool;/ { print; print "                wf_tr_ps.fds[0] = open(\"/dev/zero\", O_RDONLY); wf_tr_ps.active = true; wf_tr_ps.cur_stage = WF_STG_COUNT; eng.perf_stages = &wf_tr_ps;"; n += 1; next }
{ print }
END { if (n == 0) { print "no hook point" > "/dev/stderr"; exit 1 } }' "$tree/tools/wavefront/wf_cc.c" > "$src"
FLAGS="-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc"
cd "$tree"
clang $FLAGS tools/wavefront/wf_cc.c -o "$out/wf-cc"
clang $FLAGS -Wno-unused-function tools/wavefront/wf_cc_trace_tmp.c -o "$out/wf-cc-trace"
rm -f "$src"
nm -n "$out/wf-cc-trace" > "$out/nm.txt"
