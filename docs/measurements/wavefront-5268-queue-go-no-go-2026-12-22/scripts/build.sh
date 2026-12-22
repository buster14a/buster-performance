#!/bin/bash
set -eu
cd "$(dirname "$0")"; . ./common.sh
mkdir -p bin
"$CLANG" -O2 -Wall -Wextra -Werror qrun.c -o bin/qrun &
for t in base probe; do
  (cd $t && "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o ../bin/cc-$t) &
done
wait
"$CLANG" -O2 -Wall -Wextra -Werror base/tools/wavefront/wf_bench.c -o bin/wf_bench -lm
"$CLANG" --version | head -1; sha256sum bin/*; echo "build ok"
