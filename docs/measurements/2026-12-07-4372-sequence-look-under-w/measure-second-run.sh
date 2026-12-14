#!/bin/sh
export EXCLUSIVE_OWNER=claude-4372
export EXCLUSIVE_TITLE='#4372 -Wunsequenced look under -w'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4372
X=$HOME/buster-fast-bench/exclusive.sh
W=$HOME/buster-fast-bench/4372-work
B=$HOME/buster-fast-bench/4372-claude-base/build/compiler
D=$HOME/buster-fast-bench/4372-claude/build/compiler
cd $W
printf 'void f(void)\n{\n    int i = 0;\n    i = i++ + i;\n}\n' > conflict.c
for who in base fixed; do
  if [ $who = base ]; then C=$B; else C=$D; fi
  echo "== $who conflict.c without -w"; $C -c conflict.c -o conflict-$who.o > warn-$who-now.txt 2>&1; echo "exit $?"; cat warn-$who-now.txt
  echo "== $who conflict.c with -w"; $C -c -w conflict.c -o conflict-$who.o > warn-$who-w.txt 2>&1; echo "exit $?"; cat warn-$who-w.txt
done
echo "== fixed seq.c -w: perf stat x5"
$X perf stat -r 5 -e cycles:u,instructions:u -o perf-stat-fixed--w.txt -- $D -c -w seq.c -o seq-fixed.o; grep -E "cycles|instructions|elapsed" perf-stat-fixed--w.txt
echo "== fixed seq.c no -w: perf record"
$X perf record -q -e cycles:u -o rec-fixed-now.data -- $D -c seq.c -o seq-fixed.o; perf report -i rec-fixed-now.data --stdio --no-children 2>/dev/null | grep -v "^#" | grep -v "^$" | head -12
echo "== fixed seq.c -w: perf record"
$X perf record -q -e cycles:u -o rec-fixed--w.data -- $D -c -w seq.c -o seq-fixed.o; perf report -i rec-fixed--w.data --stdio --no-children 2>/dev/null | grep -v "^#" | grep -v "^$" | head -12
echo MEASURED2
