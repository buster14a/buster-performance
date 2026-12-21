#!/bin/bash
# build.sh STEP: one build step inside one hold of the lock. base and head are `git archive`s of buster main
# (da64b940) and of the fix (b58eadf3); both drivers of each are built with the guide's lines and the 9700X job's clang.
set -u
cd "$(dirname "$0")"
clang="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
step=${1:?a step}
mkdir -p bin
case $step in
    base | head)
        cd "$step" && mkdir -p build || exit 1
        "$clang" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc tools/wavefront/wf_driver.c -o build/buster-wf -lm || exit 1
        "$clang" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o build/buster-wf-cc || exit 1
        cp build/buster-wf "../bin/wf-$step" && cp build/buster-wf-cc "../bin/cc-$step" || exit 1
        ;;
    tools)
        "$clang" -std=c17 -O2 -Wall -Wextra -Werror tools/allcore.c -o bin/allcore -lm || exit 1
        "$clang" -O2 -static -Wall -Wextra -Werror tools/thpoff.c -o bin/thpoff || exit 1
        cp bin/wf-base bin/wf-base2 && cp bin/cc-base bin/cc-base2 || exit 1
        (cd head && "$clang" -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o build/wf_gates && "$clang" -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o build/wf_bench -lm) || exit 1
        "$clang" --version | head -1 > toolchain.txt
        sha256sum bin/* > SHA256SUMS.bin
        ;;
    *) echo "unknown step $step" >&2; exit 1 ;;
esac
