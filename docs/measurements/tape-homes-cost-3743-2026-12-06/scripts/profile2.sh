#!/bin/bash
# profile2.sh OUT TREE FUNCTION: COMPILES compiles of sqlite3.c by TREE placement 0 on CPU 2 under perf record of
# cycles:u, instructions:u and branch-misses:u at once (one lock hold); FUNCTION's annotation for each event into
# results/profile/OUT.EVENT.FUNCTION.txt and the symbols into OUT.EVENT.txt.
set -uo pipefail
. "$(dirname "$0")/common.sh"
name=$1 tree=$2 f=$3
out=$W/results/profile
mkdir -p $out
cc=$SHIFTS/$tree/compiler-0
data=/dev/shm/3743-claude-homes-cost.$name.data
obj=/dev/shm/3743-claude-homes-cost.profile.o
loop="for i in \$(seq 1 ${COMPILES:-300}); do $cc $sqlite_flags -c $SQLITE/sqlite3.c -o $obj || exit 1; done"
$LOCK timeout -k 15 900 perf record -q -e cycles:u -c 100003 -e instructions:u -c 200003 -e branch-misses:u -c 1009 -o $data -- taskset -c 2 bash -c "$loop" > $out/$name.wall 2> $out/$name.stderr
echo "exit $?" >> $out/$name.wall
rm -f $obj
for e in cycles:u instructions:u branch-misses:u; do
    perf report -i $data --stdio --comm compiler-0 --sort symbol -n --percent-limit 0.05 2> /dev/null | awk -v e="$e" '/^# Samples/ { on = index($0, e) > 0 } on && !/^#/ && NF' > $out/$name.${e%:u}.txt
    perf annotate -i $data --stdio -s $f 2> /dev/null | awk -v e="$e" '/^ Percent/ { on = index($0, e) > 0 } on' > $out/$name.${e%:u}.$f.txt
done
rm -f $data
wc -l $out/$name.*.txt
