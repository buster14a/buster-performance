#!/bin/bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5349-deepseek"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
mkdir -p "$ROOT/bin/base" "$ROOT/bin/head"
F="-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start"
( cd "$ROOT/repo-base" && "$CLANG" $F -Isrc tools/wavefront/wf_cc.c -o "$ROOT/bin/base/buster-wf-cc" ) &
( cd "$ROOT/repo-head" && "$CLANG" $F -Isrc tools/wavefront/wf_cc.c -o "$ROOT/bin/head/buster-wf-cc" ) &
( cd "$ROOT/repo-head" && "$CLANG" -O2 -march=znver5 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o "$ROOT/bin/wf_bench" -lm ) &
( cd "$ROOT/repo-head" && "$CLANG" -O2 -march=znver5 -Wall -Wextra -Werror -static tools/wavefront/wf_gates.c -o "$ROOT/bin/wf_gates" ) &
wait
"$CLANG" --version | head -1
sha256sum "$ROOT/bin/base/buster-wf-cc" "$ROOT/bin/head/buster-wf-cc" "$ROOT/bin/wf_bench" "$ROOT/bin/wf_gates"
printf 'int x;\n' > "$ROOT/tiny.c"
"$ROOT/bin/base/buster-wf-cc" -c "$ROOT/tiny.c" -o "$ROOT/tiny-base.o"
"$ROOT/bin/head/buster-wf-cc" -c "$ROOT/tiny.c" -o "$ROOT/tiny-head.o"
cmp "$ROOT/tiny-base.o" "$ROOT/tiny-head.o" && echo TINY-IDENTICAL
