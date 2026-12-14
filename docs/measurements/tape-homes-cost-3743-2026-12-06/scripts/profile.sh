#!/bin/bash
# profile.sh OUT EVENT TREE [FUNCTION...]: COMPILES=100 compiles of sqlite3.c by TREE placement 0, a shell loop on CPU 2,
# under perf record (EVENT every 400,009; one lock hold); the compiler process own samples by symbol into
# $W/results/profile/OUT.txt, and each FUNCTION annotation into OUT.FUNCTION.txt. (The runner it used,
# compare-claude-hlhm2c/runlist, was removed on 2026-12-06.)
set -uo pipefail
. "$(dirname "$0")/common.sh"
name=$1 event=$2 tree=$3
shift 3
out=$W/results/profile
mkdir -p $out
cc=$SHIFTS/$tree/compiler-0
data=/dev/shm/3743-claude-homes-cost.$name.data
obj=/dev/shm/3743-claude-homes-cost.profile.o
loop="for i in \$(seq 1 ${COMPILES:-100}); do $cc $sqlite_flags -c $SQLITE/sqlite3.c -o $obj || exit 1; done"
$LOCK timeout -k 15 900 perf record -q -e $event -c 400009 -o $data -- taskset -c 2 bash -c "$loop" > $out/$name.wall 2> $out/$name.stderr
echo "exit $?" >> $out/$name.wall
rm -f $obj
perf report -i $data --stdio --comm compiler-0 --sort symbol -n --percent-limit 0.05 2> /dev/null | grep -v "^#" | grep -v "^$" > $out/$name.txt
for f in "$@"; do
    perf annotate -i $data --stdio -s $f 2> /dev/null > $out/$name.$f.txt
done
rm -f $data
head -25 $out/$name.txt
