#!/bin/sh
# Usage: sh wide.sh BUSTER_WF_CC
# BUSTER_WF_CC is the production static driver built from buster main 972214c8:
#   clang -O3 -g -march=znver5 -fno-strict-aliasing -static -Wl,--wrap=__register_frame_info \
#     -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o buster-wf-cc
# Each harness is built with clang and linked against both objects. No array element is read or written.
set -u
WF=$1
echo "# driver sha256 $(sha256sum "$WF" | cut -d' ' -f1)"
echo "# $(clang --version | head -1)"
for unit in w s b v g; do
    "$WF" -std=c17 -c $unit.c -o ${unit}_wf.o; echo "# buster-wf-cc $unit.c exit $?"
    clang -std=c17 -O0 -c $unit.c -o ${unit}_clang.o; echo "# clang -O0 $unit.c exit $?"
done
for pair in w:h s:hs b:hb v:hv; do
    unit=${pair%%:*}; harness=${pair#*:}
    clang -O0 -c $harness.c -o $harness.o
    for v in wf clang; do
        clang $harness.o ${unit}_$v.o -o run_${unit}_$v -Wl,--unresolved-symbols=ignore-all 2>/dev/null
        ./run_${unit}_$v > out_${unit}_$v.txt
    done
    echo; echo "## $unit.c: function, buster-wf-cc, clang"
    paste out_${unit}_wf.txt out_${unit}_clang.txt | awk '{ printf "%-18s %22s %22s%s\n", $1, $2, $4, ($2 == $4 ? "" : "   DIFFERS") }'
done
echo; echo "## g.c: file-scope arrays (symbol value, size) and .bss size"
for v in wf clang; do
    echo "# $v"
    readelf -sW g_$v.o | awk '$8 ~ /^(big|small)/ { print "  " $8, $2, $3 }'
    readelf -SW g_$v.o | awk '/\.bss/ { print "  .bss size " $7 }'
done
echo; echo "## disassembly of the loads and of sizeof"
for f in l14_wrap_load g15_global d16_minus; do
    objdump -dr --no-show-raw-insn w_wf.o | awk -v f="<$f>:" '$2 == f { on = 1 } on { print } on && /ret/ { exit }'
done
for f in sz2 sz3 sz4; do
    for v in wf clang; do
        printf '%s %s: ' "$v" "$f"; objdump -d --no-show-raw-insn g_$v.o | awk -v f="<$f>:" '$2 == f { on = 1 } on && /mov.*%[re]ax/ { print; exit }'
    done
done
