#!/bin/bash
# files-job.sh PROGRAM ROUNDS: one lock hold.
# Untimed first: which units the head's command leaves to the full pipeline (BUSTER_TEST_TAPE_BAILS), and the objects
# each build's command writes. Then a warm-up round 0 and ROUNDS timed rounds of these commands, their order rotating a
# round, each in an empty tmpfs directory made outside the time, through `runlist` (the wall time is the command's,
# from spawn to wait) with perf stat inside taskset:
#   base.N   compiler-base --lanes N FLAGS -c units.c...   before the switch: every unit the full pipeline's
#   head.N   compiler-head --lanes N FLAGS -c units.c...   after it: each C unit to the tape path on its lane
#   base.d, head.d   the same without --lanes (the default lanes), on CPUs 0-7
# N is 1 (on CPU 2), 2, 4 and 8 (on CPUs 0-7, eight cores).
# With speedtest1, G2's plain -c too: plain.base and plain.head, `compiler FLAGS -c sqlite3.c -o sqlite3.o` on CPU 2.
set -uo pipefail
. "$(dirname "$0")/common.sh"
p=$1 rounds=$2
r=$W/results/files/$p
mkdir -p $r $W/lists
sources=$(program_sources $p)
flags=$(program_flags $p)
configs=""
for n in 1 2 4 8 d; do
    lanes="--lanes $n"; [ $n = d ] && lanes=""
    for k in base head; do
        echo "$W/compiler-$k $lanes $flags -c $sources" > $W/lists/$p.$k.$n
        configs="$configs $k.$n"
    done
done
if [ $p = speedtest1 ]; then
    for k in base head; do
        echo "$W/compiler-$k $flags -c $SQLITE/sqlite3.c -o sqlite3.o" > $W/lists/$p.plain.$k
        configs="$configs plain.$k"
    done
fi
inner()
{
    snapshot before
    rm -rf "${T:?}/run/$p"
    mkdir -p $T/run/$p/census
    ( cd $T/run/$p/census && BUSTER_TEST_TAPE_BAILS=$r/tape.bails.new $W/compiler-head --lanes 8 $flags -c $sources > $r/census.stderr 2>&1; echo "head status $?" > $r/census.log
      mv -f $r/tape.bails.new $r/tape.bails 2>/dev/null || : > $r/tape.bails
      taped=0; for o in *.o; do readelf -p .comment $o 2>/dev/null | grep -q 'buster tape' && taped=$((taped + 1)); done
      echo "units $(echo $sources | wc -w), objects $(ls *.o | wc -l), the tape path's $taped, left $(wc -l < $r/tape.bails)" >> $r/census.log )
    count=$(echo $configs | wc -w)
    for i in $(seq 0 $rounds); do
        k=0
        while [ $k -lt $count ]; do
            c=$(echo $configs | cut -d' ' -f$(( (k + i) % count + 1 )))
            n=${c##*.}
            case $n in 1|base|head) cpus=2 ;; *) cpus=0-7 ;; esac
            o=$T/run/$p/$c.$i
            mkdir -p $o
            taskset -c $cpus perf stat -x, -o $r/$c.perf.$i -e task-clock,cycles:u,instructions:u,cycles:k -- $W/runlist -C $o -s $r/$c.status.$i $W/lists/$p.$c > $r/$c.wall.$i 2> $r/$c.stderr.$i
            rm -rf $o
            k=$((k + 1))
        done
    done
    snapshot after
}
export -f inner snapshot cpus_of
export W T r p rounds sources flags configs
$LOCK timeout -k 15 560 bash -c inner > $r/hold.log 2>&1
rm -rf "${T:?}/run/$p"
touch $r/done
