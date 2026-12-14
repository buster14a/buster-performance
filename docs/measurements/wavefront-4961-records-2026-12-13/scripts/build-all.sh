#!/usr/bin/env bash
# usage: build-all.sh  (under the lock) every binary: per tree the production and instrumented drivers, wf_gates and
# wf_bench; for the timed trees the production driver at three code placements (tools/wavefront/wf_pad.c linked first)
set -euo pipefail
D=$HOME/buster-fast-bench/4961-records-claude
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
$CC --version | head -1
for t in old head head12; do
  out=$D/bin/$t; mkdir -p "$out"; cd "$D/$t"
  $CC -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Isrc tools/wavefront/wf_cc.c -o "$out/buster-wf-cc"
  $CC -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc tools/wavefront/wf_driver.c -o "$out/buster-wf" -lm
  $CC -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o "$out/wf_gates"
  $CC -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o "$out/wf_bench" -lm
  echo "$t $(cat SOURCE) $(sha256sum "$out/buster-wf-cc" | cut -c1-16) $(sha256sum "$out/buster-wf" | cut -c1-16)"
done
for t in old head; do
  for pad in 0 1040 2096; do
    out=$D/bin/$t-p$pad; mkdir -p "$out"; cd "$D/$t"
    $CC -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc -c tools/wavefront/wf_cc.c -o "$out/wf_cc.o"
    $CC -O2 -c -DWF_PAD_BYTES="$pad" tools/wavefront/wf_pad.c -o "$out/pad.o"
    $CC -static "$out/pad.o" "$out/wf_cc.o" -o "$out/buster-wf-cc"
    nm "$out/buster-wf-cc" | grep -E " (wf_text_pad|main|wf_lower_function_body_fast|wf_lex_tile|wf_pre_restore_cold|wf_pre_capture_cold|wf_encode_flush)$" | sort > "$out/nm-hot.txt"
    echo "$t-p$pad $(sha256sum "$out/buster-wf-cc" | cut -c1-16)"
  done
done
