#!/bin/bash
# usage: build.sh SRCDIR NAME   -> builds bin/NAME-wf, bin/NAME-cc-p{0,1040,2096}
set -euo pipefail
D=~/buster-fast-bench/4961-session
SRC="$1"; NAME="$2"
CL=~/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
EXTRA="${EXTRA:-}"
LEXTRA="${LEXTRA:-}"
mkdir -p $D/bin $D/obj
cd "$SRC"
$CL -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror $EXTRA -Isrc tools/wavefront/wf_driver.c -o $D/bin/$NAME-wf -lm &
$CL -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror $EXTRA -Isrc -c tools/wavefront/wf_cc.c -o $D/obj/$NAME-cc.o &
wait
for p in 0 1040 2096; do
  $CL -O2 -c -DWF_PAD_BYTES=$p tools/wavefront/wf_pad.c -o $D/obj/pad$p.o
  $CL -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info $LEXTRA $D/obj/pad$p.o $D/obj/$NAME-cc.o -o $D/bin/$NAME-cc-p$p
done
[ -x $D/bin/wf_bench ] || $CL -O2 -Wall -Wextra tools/wavefront/wf_bench.c -o $D/bin/wf_bench
[ -x $D/bin/wf_gates ] || $CL -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o $D/bin/wf_gates
ls -la $D/bin/$NAME-*
