#!/bin/bash
set -euo pipefail
W=$HOME/buster-fast-bench/5721-deepseek
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
F="-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start"
"$CLANG" -O2 -Wall -Wextra -Werror "$W/scripts/spawnn.c" -o "$W/bin/spawnn" &
( cd "$W/repo-base" && "$CLANG" $F -Isrc tools/wavefront/wf_cc.c -o "$W/bin/base/buster-wf-cc" ) &
( cd "$W/repo-head" && "$CLANG" $F -Isrc tools/wavefront/wf_cc.c -o "$W/bin/head/buster-wf-cc" ) &
( cd "$W/repo-head" && "$CLANG" -O2 -march=znver5 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o "$W/bin/wf_bench" -lm ) &
( cd "$W/repo-head" && "$CLANG" -O2 -march=znver5 -Wall -Wextra -Werror -static tools/wavefront/wf_gates.c -o "$W/bin/wf_gates" ) &
wait
"$CLANG" --version | head -1
sha256sum "$W/bin/base/buster-wf-cc" "$W/bin/head/buster-wf-cc" "$W/bin/wf_bench" "$W/bin/wf_gates" "$W/bin/spawnn"
printf 'int x;\n' > "$W/measure/tiny.c"
"$W/bin/base/buster-wf-cc" -c "$W/measure/tiny.c" -o "$W/measure/tiny-base.o"
"$W/bin/head/buster-wf-cc" -c "$W/measure/tiny.c" -o "$W/measure/tiny-head.o"
cmp "$W/measure/tiny-base.o" "$W/measure/tiny-head.o" && echo TINY-IDENTICAL
echo "SIB $(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)"
echo "THP $(cat /sys/kernel/mm/transparent_hugepage/enabled)"
echo "BUDDY $(cat /proc/buddyinfo)"
