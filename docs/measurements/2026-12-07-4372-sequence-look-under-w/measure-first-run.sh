#!/bin/sh
# Runs on benchpress; each measured command goes through exclusive.sh on its own.
export EXCLUSIVE_OWNER=claude-4372
export EXCLUSIVE_TITLE='#4372 -Wunsequenced look under -w'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4372
X=$HOME/buster-fast-bench/exclusive.sh
W=$HOME/buster-fast-bench/4372-work
D=$HOME/buster-fast-bench/4372-claude
B=$HOME/buster-fast-bench/4372-claude-base
mkdir -p $W && cd $W
python3 -c 'print("void f(char* p, const char* q, int* a, int n)\n{\n    int i = 0;\n" + "    *p = *q++;\n    a[i] = n--;\n"*40000 + "}")' > seq.c
printf 'void f(char* p, const char* q)\n{\n    *p = *q++;\n}\n' > one.c
for who in base fixed; do
  if [ $who = base ]; then C=$B/build/compiler; else C=$D/build/compiler; fi
  echo "== $who warning check (no -w)"; $C -c one.c -o one.o; echo "exit $?"
  echo "== $who warning check (-w)"; $C -c -w one.c -o one.o; echo "exit $?"
  for opt in "" "-w"; do
    echo "== $who seq.c $opt: perf stat x5"
    $X perf stat -r 5 -e cycles:u,instructions:u -o perf-stat-$who-${opt:-now}.txt -- $C -c $opt seq.c -o seq-$who.o
    cat perf-stat-$who-${opt:-now}.txt | grep -E "cycles|instructions|elapsed"
    echo "== $who seq.c $opt: perf record"
    $X perf record -q -e cycles:u -o rec-$who-${opt:-now}.data -- $C -c $opt seq.c -o seq-$who.o
    perf report -i rec-$who-${opt:-now}.data --stdio --no-children 2>/dev/null | grep -v "^#" | grep -v "^$" | head -12
  done
done
echo MEASURED
