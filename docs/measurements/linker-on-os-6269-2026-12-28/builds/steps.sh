#!/bin/bash
# steps9.sh ROUNDS: cycles and instructions of the steps that an edit of import.c waits for, base and head in turns
T=/home/david/buster-fast-bench/claude-6269-times-368a1db8f5798e58; U=main_unit_executable; O=/dev/shm/claude-6269-steps; mkdir -p $O
for x in base head; do
    cd $T/src-$x/build/cmake/znver5
    ninja -f build-Develop.ninja -t commands Develop/parts/$U/part0.o | grep $U > $O/$x.all
    sed -n 1p $O/$x.all | sed -E "s# -MF [^ ]+# -MF $O/x.d#; s# -o [^ ]+# -o $O/x.o#" > $O/$x.front
    grep "build_step split" $O/$x.all | head -1 > $O/$x.split
    grep -- "-x ir" $O/$x.all | grep "part0.bc" | sed -E "s# -o [^ ]+# -o $O/x.o#" > $O/$x.part0
done
for step in front split part0; do for r in $(seq $1); do
    [ $((r % 2)) = 1 ] && order="base head head base" || order="head base base head"
    for x in $order; do cd $T/src-$x/build/cmake/znver5; perf stat -x, -o $O/p -e instructions:u,cycles:u,task-clock -- taskset -c 4 sh $O/$x.$step > /dev/null 2>&1 || echo "FAILED $x $step"
        echo "$step $x $(cut -d, -f1 $O/p | grep '^[0-9]' | tr '\n' ' ')"; done
done; done
rm -rf $O
