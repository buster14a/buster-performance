#!/bin/bash
# units6.sh: the instructions of each command of a clean Release build, base and head, one after the other, 8 commands at a time
T=/home/david/buster-fast-bench/claude-6269-times-cfc035b7e266e692; O=/dev/shm/claude-6269-units; rm -rf $O; mkdir -p $O
one() { x=$1 n=$2; cd "$(cat $O/$x.$n.dir)" || exit 1; perf stat -x, -o $O/$x.$n.stat -e instructions:u,cycles:u,task-clock -- sh $O/$x.$n.cmd > $O/$x.$n.log 2>&1 || echo "FAILED $x $n"; }
export -f one; export O
for x in base head; do
    cd $T/src-$x || exit 1; n=0
    ninja -f build/drivers.ninja -t commands | grep -- " -c " > $O/d; b=$(dirname $(ls build/cmake/znver5/build-Release.ninja)); (cd $b && ninja -f build-Release.ninja -t commands) | grep -v "cmake -E true$" > $O/m
    while IFS= read -r l; do n=$((n + 1)); printf '%s\n' "$l" | sed -E "s# -o ([^ ]+)# -o $O/$x.$n.out#; s# -MF [^ ]+# -MF $O/$x.$n.d#" > $O/$x.$n.cmd; pwd > $O/$x.$n.dir; done < $O/d
    while IFS= read -r l; do n=$((n + 1)); printf '%s\n' "$l" | sed -E "s# -o ([^ ]+)# -o $O/$x.$n.out#; s# -MF [^ ]+# -MF $O/$x.$n.d#" > $O/$x.$n.cmd; (cd $b && pwd) > $O/$x.$n.dir; done < $O/m
    echo $n > $O/$x.count
done
[ "$1" = list ] && { cat $O/base.count $O/head.count; cut -c1-220 $O/head.*.cmd | grep -o "[^ ]*\.c -o\|[^ ]*\.c \|build_step.*" | head -40; exit; }
for x in base head; do { seq 13; seq 18 26; } | xargs -P 16 -I{} bash -c "one $x {}"; done
for x in base head; do for n in $(seq 13) $(seq 18 26); do printf '%s %s %s %s\n' $x $n "$(grep -oE '[^ /]+\.c( |$)' $O/$x.$n.cmd | tail -1)" "$(grep '^[0-9]' $O/$x.$n.stat | cut -d, -f1 | tr '\n' ' ')"; done; done
grep -l . $O/*.log | head
