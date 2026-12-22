#!/bin/bash
# radrep.sh DRIVER OUTDIR [EXTRA...]: RAD's five units with DRIVER's report; the reasons, counted
S=/tmp/claude-0/s/624688678718/scratchpad; drv=$1; out=$2; shift 2; mkdir -p $out
cd $S/wf-inputs/raddebugger/build || exit 1
rd=$(clang -print-resource-dir)
inc=(-nostdinc -I../src -I../local $(pkg-config --cflags-only-I freetype2) -isystem $rd/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
def=(-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103)
for u in metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk raddbg/raddbg_main; do
  n=$(basename $u); $drv -c -w -O2 --opt-report -mcx16 "${def[@]}" "${inc[@]}" "$@" ../src/$u.c -o $out/$n.o > $out/$n.report 2>&1 & done; wait
grep -L "takes -O0" $out/*.report; cat $out/*.report | sed -n "s/.*takes -O0's code: //p" | sort | uniq -c | sort -rn
