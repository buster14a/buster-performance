#!/bin/bash
# profile5.sh OUT TREE FUNCTION EVENT...: COMPILES compiles of sqlite3.c by TREE placement 0 on CPU 2 under perf record
# of each EVENT every 1009 (one lock hold): FUNCTION's annotation for each into results/profile/OUT.N.FUNCTION.txt.
set -uo pipefail
. "$(dirname "$0")/common.sh"
name=$1 tree=$2 f=$3
shift 3
out=$W/results/profile
mkdir -p $out
cc=$SHIFTS/$tree/compiler-0
data=/dev/shm/3743-claude-homes-cost.$name.data
obj=/dev/shm/3743-claude-homes-cost.profile.o
loop="for i in \$(seq 1 ${COMPILES:-300}); do $cc $sqlite_flags -c $SQLITE/sqlite3.c -o $obj || exit 1; done"
events=""
for e in "$@"; do events="$events -e $e"; done
$LOCK timeout -k 15 900 perf record -q -c 1009 $events -o $data -- taskset -c 2 bash -c "$loop" > $out/$name.wall 2> $out/$name.stderr
echo "exit $?" >> $out/$name.wall
rm -f $obj
n=0
for e in "$@"; do
    perf annotate -i $data --stdio -s $f 2> /dev/null | awk -v e="$e" '/^ Percent/ { on = index($0, e) > 0 } on' > $out/$name.$n.$f.txt
    head -1 $out/$name.$n.$f.txt
    n=$((n + 1))
done
rm -f $data
