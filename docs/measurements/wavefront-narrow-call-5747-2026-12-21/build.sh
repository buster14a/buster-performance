#!/usr/bin/env bash
# Build the measured binaries of one worktree ($1: base or head) with CI's clang, at the hot-section pads given
# after it (run under the lock).
set -euo pipefail
W=$HOME/buster-fast-bench/5669-claude
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
T=$1; shift
cd "$W/$T"
mkdir -p "$W/bin/$T"
F="-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror"
for n in "$@"; do
  ( $CLANG $F -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c tools/wavefront/wf_cc.c -o "$W/bin/$T/wf_cc_p$n.o" &&
    $CLANG -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "$W/bin/$T/wf_cc_p$n.o" -o "$W/bin/$T/buster-wf-cc-p$n" ) &
done
$CLANG -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc tools/wavefront/wf_driver.c -o "$W/bin/$T/buster-wf" -lm &
$CLANG -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o "$W/bin/$T/wf_bench" -lm &
$CLANG -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o "$W/bin/$T/wf_gates" &
wait
ls -la "$W/bin/$T" | grep -v '\.o$'
