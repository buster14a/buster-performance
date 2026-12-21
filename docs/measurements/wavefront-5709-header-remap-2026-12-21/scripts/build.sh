#!/bin/bash
# build.sh: inside one hold of the lock. main/ is a `git archive` of buster main (c177a7a); ab/ is a copy patched by
# ab.patch.py (measurement switches, no fix). Builds main's buster-wf and buster-wf-cc with the guide's lines and the
# 9700X job's clang, the patched buster-wf (one executable for every arm), and the cohort runner.
set -u
cd "$(dirname "$0")"
clang="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
mkdir -p bin host
rm -rf ab && cp -r main ab && python3 ab.patch.py ab || exit 1
{ diff -u main/src/buster/compiler/c_wavefront.c ab/src/buster/compiler/c_wavefront.c; diff -u main/tools/wavefront/wf_driver.c ab/tools/wavefront/wf_driver.c; } > host/ab.diff
flags=(-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror)
"$clang" "${flags[@]}" -g -Imain/src main/tools/wavefront/wf_driver.c -o bin/wf-main -lm || exit 1
"$clang" "${flags[@]}" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Imain/src main/tools/wavefront/wf_cc.c -o bin/cc-main || exit 1
"$clang" "${flags[@]}" -g -Iab/src ab/tools/wavefront/wf_driver.c -o bin/wf-ab -lm || exit 1
"$clang" -std=c17 -O2 -Wall -Wextra -Werror tools/allcore.c -o bin/allcore -lm || exit 1
"$clang" --version | head -1 > host/toolchain.txt
sha256sum bin/* > host/SHA256SUMS.bin
date -u +%FT%TZ > host/build.done
