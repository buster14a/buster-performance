#!/bin/bash
D=~/buster-fast-bench/claude-6626-linker-f99378f7dab600b2; cd ~/buster-fast-bench/linker-inputs/f5cf1c344517031c || exit 1
O=/dev/shm/claude-6626p; mkdir -p $O; clang++ -### $(ls synthcpp_o/*.o | sort -V) -o $O/out 2>&1 | tail -1 | tr -d '"' > $O/line; set -- $(cat $O/line); shift; A=("$@")
for w in base head; do cp $D/$w/p0/buster-ld $O/ld3-$w; perf record -q -e context-switches -c 1 -g -o $O/cs-$w -- bash -c 'l=$1; shift; for i in $(seq 1 60); do "$l" "$@"; done' _ $O/ld3-$w "${A[@]}" 2>&1 | tail -2; done
