#!/bin/bash
# part9.sh ROUNDS: cycles and instructions of clang's work on part0 of three versions, in turns
cd /home/david/buster-fast-bench/claude-6269-steps; O=/dev/shm/claude-6269-part; mkdir -p $O
F="-x ir -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -ffunction-sections -gdwarf-4 -gline-tables-only -mllvm -experimental-debug-variable-locations=false -fno-stack-protector -O3 -Wno-unused-command-line-argument -c"
for r in $(seq $1); do case $((r % 3)) in 1) o="base head new2 new3";; 2) o="new3 new2 head base";; 0) o="new2 base new3 head";; esac
    for x in $o $(echo $o | tac -s' ' | tr '\n' ' '); do perf stat -x, -o $O/p -e instructions:u,cycles:u,task-clock -- taskset -c 4 clang $F part0-$x.bc -o $O/x.o > /dev/null 2>&1 || echo "FAILED $x"
        echo "part0 $x $(cut -d, -f1 $O/p | grep '^[0-9]' | tr '\n' ' ')"; done; done
rm -rf $O
