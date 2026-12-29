#!/bin/bash
# rt.sh ARM: builds gpucc's five run-time workloads (scripts/bench_runtime.py) with ARM's objects. The small mains are gcc -O2, as there.
S=/tmp/claude-0/s/222835166050/scratchpad; R=$S/rt/root; mkdir -p $R; ln -sfn $S/corpora $R/in; . $S/scripts/proj.sh; a=$1
for P in zlib lua zstd mbedtls sqlite; do proj $P; o=$S/rt/obj/$a/$P; mkdir -p $o
  case $a in gcc-*|clang-*) c=${a%-*}; l=${a#*-}; (cd $D; echo $FILES | tr ' ' '\n' | xargs -P 4 -I{} sh -c "$c -$l -w -std=gnu11 -c $FLAGS {} -o $o/\$(echo {} | tr / _).o");; esac
  x=$S/rt/bin/$P.$a; mkdir -p $S/rt/bin; L="gcc -no-pie"
  case $P in zlib) $L -O2 -I$D $S/rt/zlib.c $o/*.o -o $x;; zstd) $L -O2 -I$D $S/rt/zstd.c $o/*.o -lpthread -o $x;; mbedtls) $L -O2 -I$D/include $S/rt/mbed.c $o/*.o -o $x;; lua) $L $o/*.o -lm -o $x;; sqlite) $L $o/*.o -lm -lpthread -ldl -o $x;; esac && echo "$a $P built $(size -t $o/*.o | tail -1 | awk '{print $1}')"; done
