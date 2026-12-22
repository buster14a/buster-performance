#!/usr/bin/env bash
# build1.sh COMMIT: traced driver (stage hook on), one fixed flag set for every commit
set -euo pipefail
B=$(cd "$(dirname "$0")" && pwd); c=$1; t=$B/trees/$c; o=$B/bin/$c
[ -f $o.ok ] && exit 0
rm -rf $t; mkdir -p $t; git -C /home/user/buster archive $c src/buster tools/wavefront | tar xm -C $t
awk '/^#define BUSTER_WF_ENABLE_TRACE 0/ { print "#define BUSTER_WF_ENABLE_TRACE 1"; next }
/^#include "wf_cc_start.c"/ { print; print "static WfPerfStages wf_tr_ps;"; next }
/eng\.pre_pool_off = !preamble_pool;/ { print; print "wf_tr_ps.fds[0] = open(\"/dev/zero\", O_RDONLY); wf_tr_ps.active = true; wf_tr_ps.cur_stage = WF_STG_COUNT; eng.perf_stages = &wf_tr_ps;"; n += 1; next }
{ print } END { if (n == 0) { print "no hook point" > "/dev/stderr"; exit 1 } }' $t/tools/wavefront/wf_cc.c > $t/tools/wavefront/wf_cc_tr.c
F="-O3 -march=znver5 -fno-strict-aliasing -w -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc"
cd $t; clang $F tools/wavefront/wf_cc_tr.c -o $o; cd $B; rm -rf $t; touch $o.ok
