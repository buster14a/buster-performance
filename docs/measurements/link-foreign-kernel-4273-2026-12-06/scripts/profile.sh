#!/bin/bash
# One hold: perf record of LABEL's link of INPUT's list line NAME (from lists/b), 5 links after a warm-up; the reports
# by symbol and by shared object go to results/profile/.
D=$HOME/buster-fast-bench/4273-opencode
cd $D
label=$1; input=$2; mode=$3; name=$4
mkdir -p results/profile /dev/shm/4273-opencode/$input
line=$(grep -P "^$name\t" lists/b/$input.$mode.list)
IFS=$'\t' read -r -a f <<< "$line"
args=("${f[@]:3}")
args[0]=$D/bin/compiler-$label
pin=(); [ "${f[1]}" != all ] && pin=(taskset -c "${f[1]}")
"${pin[@]}" "${args[@]}" > /dev/null 2>&1
data=/dev/shm/4273-opencode/$input/perf.data
perf record -q -o $data -F 15000 -g -- bash -c 'for i in 1 2 3 4 5; do "$@"; done' x "${pin[@]}" "${args[@]}" > results/profile/$label.$input.$mode.record.txt 2>&1
perf report -i $data --stdio --no-children --sort symbol 2> /dev/null | grep -v '^$' | grep -E '^ +[0-9.]+%' | head -70 > results/profile/$label.$input.$mode.symbols.txt
perf report -i $data --stdio --no-children --sort dso 2> /dev/null | grep -E '^ +[0-9.]+%' | head -12 > results/profile/$label.$input.$mode.dso.txt
perf report -i $data --stdio --no-children --sort symbol -g caller,0.5,callee --max-stack 12 2> /dev/null | head -400 > results/profile/$label.$input.$mode.callers.txt
rm -rf /dev/shm/4273-opencode/$input
