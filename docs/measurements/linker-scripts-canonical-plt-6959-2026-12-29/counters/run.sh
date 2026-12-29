#!/bin/bash
D=~/buster-fast-bench/claude-6626-linker-f99378f7dab600b2; cd ~/buster-fast-bench/linker-inputs/f5cf1c344517031c || exit 1
N=$1; O=/dev/shm/claude-6626p; rm -rf $O; mkdir -p $O; : > $O/log
clang++ -### $(ls synthcpp_o/*.o | sort -V) -o $O/out 2>&1 | tail -1 | tr -d '"' > $O/line; set -- $(cat $O/line); shift; A=("$@")
one(){ local o=$O/out-$1; local B=("${A[@]}"); for i in "${!B[@]}"; do [ "${B[$i]}" = "$O/out" ] && B[$i]=$o; done; perf stat -x, -o $O/p -e instructions:u,cycles:u,instructions:k,cycles:k,task-clock,context-switches,cpu-migrations,page-faults $O/ld-$1 "${B[@]}" 2>$O/err || { echo "LINK FAILED"; head -3 $O/err; exit 1; }; [ $2 = 1 ] && echo "$1 $3 $(grep -v '^#' $O/p | grep . | cut -d, -f1 | tr '\n' ' ')" >> $O/log; }
arms=(base head base2 head2)
for r in $(seq 1 $N); do p=p$((r%4)); perm=($(printf '%s\n' "${arms[@]}" | shuf)); for a in "${perm[@]}"; do rm -f $O/ld-$a $O/out-$a; cp $D/${a%2}/$p/buster-ld $O/ld-$a; done; for a in "${perm[@]}"; do one $a 0 $p; done; for k in 1 2 3; do perm=($(printf '%s\n' "${arms[@]}" | shuf)); for a in "${perm[@]}"; do one $a 1 $p; done; done; done
wc -l < $O/log
