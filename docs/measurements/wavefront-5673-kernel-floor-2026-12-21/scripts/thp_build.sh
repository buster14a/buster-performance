#!/usr/bin/env bash
# The same compiler linked so that its text and read-only data are one segment of 2 MiB at a 2 MiB boundary (run under the lock).
set -euo pipefail
W=$HOME/buster-fast-bench/5673-claude
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
cd "$W/buster"
F="-O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror"
$CLANG $F -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Wl,-z,noseparate-code -Wl,-z,max-page-size=0x200000 -Isrc tools/wavefront/wf_cc.c "$W/v2/pad.s" -o "$W/bin/buster-wf-cc-thp"
$CLANG -O2 -Wall -Wextra -Werror "$W/v2/thpfile.c" -o "$W/bin/thpfile"
readelf -lW "$W/bin/buster-wf-cc-thp" | grep -E "LOAD|Type"
ls -la "$W/bin/buster-wf-cc-thp"
