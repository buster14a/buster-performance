#!/bin/bash
# profile6.sh OUT TREE FUNCTION: COMPILES compiles of sqlite3.c by TREE placement 0 on CPU 2 under perf record of the
# data cache's demand fills by source (L2, the core complex's L3, memory) at once (one lock hold): each event's samples
# by symbol into results/profile/OUT.fills.txt and FUNCTION's annotation for each into OUT.N.FUNCTION.txt.
set -uo pipefail
. "$(dirname "$0")/common.sh"
name=$1 tree=$2 f=$3
out=$W/results/profile
mkdir -p $out
cc=$SHIFTS/$tree/compiler-0
data=/dev/shm/3743-claude-homes-cost.$name.data
obj=/dev/shm/3743-claude-homes-cost.profile.o
loop="for i in \$(seq 1 ${COMPILES:-300}); do $cc $sqlite_flags -c $SQLITE/sqlite3.c -o $obj || exit 1; done"
list="ls_dmnd_fills_from_sys.local_l2:u ls_dmnd_fills_from_sys.local_ccx:u ls_dmnd_fills_from_sys.dram_io_near:u"
events=""
for e in $list; do events="$events -e $e"; done
$LOCK timeout -k 15 900 perf record -q -c 211 $events -o $data -- taskset -c 2 bash -c "$loop" > $out/$name.wall 2> $out/$name.stderr
echo "exit $?" >> $out/$name.wall
rm -f $obj
perf report -i $data --stdio --comm compiler-0 --sort symbol -n --percent-limit 1 2> /dev/null | grep -v '^$' > $out/$name.fills.txt
n=0
for e in $list; do
    perf annotate -i $data --stdio -s $f 2> /dev/null | awk -v e="$e" '/^ Percent/ { on = index($0, e) > 0 } on' > $out/$name.$n.$f.txt
    n=$((n + 1))
done
rm -f $data
cat $out/$name.fills.txt
