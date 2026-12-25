#!/bin/bash
# filled.sh PAD BYTES: the head of the last -O2 sweep at PAD, with BYTES more behind its cold code
S=/tmp/claude-0/s/784911910304/scratchpad; D=$S/fixes/build/sweep-6318c-opt; pad=$1; fill=$2
cd $D/src-head || exit 1
export PATH="$(cat ../head.path):$PATH"
o=$D/filled/p$pad; mkdir -p $o
FLAGS=$(cat $S/t/perf/flags.txt)
LINK=$(cat $S/t/perf/link.txt)
clang $(cat ../head.host) $FLAGS -DBUSTER_WF_HOT_PAD_BYTES=$pad -Isrc -c tools/wavefront/wf_opt_cc.c -o $o/driver.o && \
clang -DWF_PAD_BYTES=$pad -c tools/wavefront/wf_pad.c -o $o/pad.o && \
printf '.section .text.unlikely.,"ax",@progbits\n.space %d, 0xcc\n.section .note.GNU-stack,"",@progbits\n' $fill > $o/fill.s && clang -c $o/fill.s -o $o/fill.o && \
clang $o/pad.o $o/driver.o $o/fill.o -o $o/buster-wf-cc $LINK && clang $o/pad.o $o/driver.o -o $o/plain $LINK && rm $o/driver.o $o/pad.o $o/fill.o $o/fill.s
cmp $o/plain $D/head/p$pad/buster-wf-cc && echo "p$pad: without the filler it is the sweep's own build"; rm -f $o/plain
