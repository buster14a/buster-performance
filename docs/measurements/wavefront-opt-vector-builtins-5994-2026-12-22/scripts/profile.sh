#!/bin/bash
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; H=$PWD; D=/dev/shm/6087q; mkdir -p $D; source ./one.sh rad2
for a in base head; do cp opt-$a $D/; chmod +x $D/opt-$a; done; cd $W || exit 1
for i in $(seq 1 24); do for a in base head; do perf record -q -e instructions:u -c $((190027 + 2 * i)) -o $D/p taskset -c 2 $D/opt-$a "${J[@]}" -o $D/x.o 2> /dev/null; perf report -i $D/p --stdio --sort symbol -n 2> /dev/null | sed "s/^/$a /"; done; done > $H/prof2.raw
rm -r $D
