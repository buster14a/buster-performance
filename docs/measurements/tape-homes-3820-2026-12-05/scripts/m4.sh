#!/bin/bash
# m4.sh: #4200's homes at main fe606dc7 (the branch's base): main (tape2) and main + homes5.patch (homes5: the census
# follows `&((x))` and interns setjmp's family at a unit's first function) built, their programs' objects and outputs;
# 11 rounds of each program by direct, tape2 and homes5; then G1's compile (sqlite3.c, Lua's units, an empty unit 500
# times: 11 rounds; musl's units: 5) by the same three. m1's runtime and m2's compile results are kept first, in
# results/runtime-m1 and results/compile-m2. Waits for cprof.sh's log to end first.
set -uo pipefail
S=/tmp/3820-claude-g1/homes/scripts
W=/tmp/3820-claude-g1/homes
while ! grep -q '^done' $W/cprof.log 2>/dev/null; do sleep 30; done
[ -d $W/results/runtime-m1 ] || cp -a $W/results/runtime $W/results/runtime-m1
[ -d $W/results/compile-m2 ] || cp -a $W/results/compile $W/results/compile-m2
grep -q '^tape2	' $W/configs.tsv || printf 'tape2\tmain2\t-\n' >> $W/configs.tsv
grep -q '^homes5	' $W/configs.tsv || printf 'homes5\thomes5\t-\n' >> $W/configs.tsv
$S/tree.sh main2 fe606dc70c9dcefaac26b3fd87522a5acd6368c0 || exit 1
$S/tree.sh homes5 fe606dc70c9dcefaac26b3fd87522a5acd6368c0 $W/patches/homes5.patch || exit 1
$S/objects.sh tape2 homes5
echo "== quality"; cat $W/results/quality/check.tape2.log $W/results/quality/check.homes5.log; grep -c FAILED $W/results/quality/build.homes5.log
for p in calls arithmetic musl closures strings tables speedtest1; do
    $S/run.sh $p 11 direct tape2 homes5
done
$S/summarize.sh direct,tape2,homes5 calls arithmetic musl closures strings tables speedtest1 | tee $W/results/runtime-m4.tsv
for corpus in sqlite lua empty; do $S/compile.sh $corpus 11 direct tape2 homes5; done
$S/compile.sh musl 5 direct tape2 homes5
echo done
