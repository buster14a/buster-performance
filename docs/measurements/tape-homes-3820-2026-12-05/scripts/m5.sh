#!/bin/bash
# m5.sh: #4200's final homes (homes6: a member or an element after `&(x)` leaves x its home, and a name past a census
# step is read by the step that sees its `&`, so that Lua's luaV_execute keeps ra in a register) at main fe606dc7,
# built, its programs' objects and outputs; 11 rounds of each program by direct, homes5 and homes6; then G1's compile
# (sqlite3.c, Lua's units, an empty unit 500 times: 11 rounds; musl's units: 5) by direct and homes6. Waits for m4's
# log to end first, and keeps m4's runtime and compile results in results/runtime-m4 and results/compile-m4.
set -uo pipefail
S=/tmp/3820-claude-g1/homes/scripts
W=/tmp/3820-claude-g1/homes
while ! grep -q '^done' $W/m4.log 2>/dev/null; do sleep 30; done
[ -d $W/results/runtime-m4 ] || cp -a $W/results/runtime $W/results/runtime-m4
[ -d $W/results/compile-m4 ] || cp -a $W/results/compile $W/results/compile-m4
grep -q '^homes6	' $W/configs.tsv || printf 'homes6\thomes6\t-\n' >> $W/configs.tsv
$S/tree.sh homes6 fe606dc70c9dcefaac26b3fd87522a5acd6368c0 $W/patches/homes6.patch || exit 1
$S/objects.sh homes6
echo "== quality"; cat $W/results/quality/check.homes6.log; grep -c FAILED $W/results/quality/build.homes6.log
for p in calls arithmetic musl closures strings tables speedtest1; do
    $S/run.sh $p 11 direct homes5 homes6
done
$S/summarize.sh direct,homes5,homes6 calls arithmetic musl closures strings tables speedtest1 | tee $W/results/runtime-m5.tsv
for corpus in sqlite lua empty; do $S/compile.sh $corpus 11 direct homes6; done
$S/compile.sh musl 5 direct homes6
echo done
