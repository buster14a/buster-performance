#!/bin/bash
# count.sh build|units: one hold each. `build` makes both trees' clean Release build, counted; `units` counts each command of it.
T=/home/david/buster-fast-bench/claude-6269-count-6997; O=/dev/shm/claude-6269-count; export BUSTER_TOOLCHAIN=path BUSTER_HOST_ARCH=znver5; mkdir -p $O; cd $T || exit 1
case $1 in
build) for x in base head; do
        [ -d src-$x ] || { mkdir src-$x && tar -xf $x.tar -C src-$x; } || exit 1
        sed "s#/SRC'#/src-$x'#" $T/command.sh > $O/command-$x.sh
        perf stat -x, -o $O/p -e instructions:u,instructions:k,cycles:u,cycles:k,task-clock -- sh $O/command-$x.sh || echo "FAILED $x"
        echo "$x whole $(grep '^[0-9]' $O/p | cut -d, -f1 | tr '\n' ' ')"
    done;;
units) one() { x=$1 n=$2; cd "$(cat $O/$x.$n.dir)" || exit 1; perf stat -x, -o $O/$x.$n.stat -e instructions:u,cycles:u,task-clock -- sh $O/$x.$n.cmd > $O/$x.$n.log 2>&1 || echo "FAILED $x $n"; }
    export -f one; export O
    for x in base head; do
        cd $T/src-$x || exit 1; n=0; ninja -f build/drivers.ninja -t commands | grep -- " -c " > $O/d; b=$(dirname $(ls build/cmake/znver5/build-Release.ninja)); (cd $b && ninja -f build-Release.ninja -t commands) | grep -v "cmake -E true$" > $O/m
        while IFS= read -r l; do n=$((n + 1)); printf '%s\n' "$l" | sed -E "s# -o ([^ ]+)# -o $O/$x.$n.out#; s# -MF [^ ]+# -MF $O/$x.$n.d#" > $O/$x.$n.cmd; pwd > $O/$x.$n.dir; done < $O/d
        while IFS= read -r l; do n=$((n + 1)); printf '%s\n' "$l" | sed -E "s# -o ([^ ]+)# -o $O/$x.$n.out#; s# -MF [^ ]+# -MF $O/$x.$n.d#" > $O/$x.$n.cmd; (cd $b && pwd) > $O/$x.$n.dir; done < $O/m
        echo $n > $O/$x.count
    done
    k="$(seq 13) $(seq 18 26)"
    for x in base head; do echo "$k" | xargs -n 1 -P 16 | xargs -P 16 -I{} bash -c "one $x {}"; done
    for x in base head; do for n in $k; do printf '%s %s %s %s\n' $x $n "$(grep -oE '[^ /]+\.c( |$)' $O/$x.$n.cmd | tail -1)" "$(grep '^[0-9]' $O/$x.$n.stat | cut -d, -f1 | tr '\n' ' ')"; done; done
    for n in $(seq $(cat $O/head.count)); do echo " $k " | tr '\n' ' ' | grep -q " $n " || echo "left out $n: $(tr ' ' '\n' < $O/head.$n.cmd | grep -E '\.(c|o|bc)$|build_step|clang$|ar$' | tail -n 3 | tr '\n' ' ' | cut -c1-160)"; done
    echo "commands $(cat $O/base.count) $(cat $O/head.count)"; grep -l . $O/*.log | head;;
esac
