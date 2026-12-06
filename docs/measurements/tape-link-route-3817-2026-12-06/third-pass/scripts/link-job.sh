#!/bin/bash
# link-job.sh PROGRAM ROUNDS: one lock hold.
# Untimed first: what the head's command leaves to the full pipeline (BUSTER_TEST_TAPE_BAILS: the units the path
# leaves, and a link of its objects that failed), and both commands' status. Then a warm-up round 0 and ROUNDS timed
# rounds of these commands, their order rotating a round, each in an empty tmpfs directory made outside the time,
# through `runlist` (the wall time is the command's, from spawn to wait) with perf stat inside taskset:
#   base.N   compiler-base --lanes N FLAGS units.c... LIBS -o program   before: the full pipeline's units and link
#   head.N   compiler-head --lanes N FLAGS units.c... LIBS -o program   after: the tape path's units, then one link
#   base.d, head.d   the same without --lanes (the default lanes), on CPUs 0-7
# N is 1 (on CPU 2), 2, 4 and 8 (on CPUs 0-7, eight cores).
# With speedtest1, G2's plain -c too: plain.base and plain.head, `compiler FLAGS -c sqlite3.c -o sqlite3.o` on CPU 2.
# Each build has a cache directory of its own (XDG_CACHE_HOME): the full pipeline's link keeps the C runtime's snapshot
# there, and a build that finds the other build's snapshot imports the runtime again and writes its own (4.3 M
# instructions and 4 ms of a one-file link), which no user of one compiler pays. The round before the timed ones warms it.
set -uo pipefail
. "$(dirname "$0")/common.sh"
p=$1 rounds=$2
r=$W/results/link/$p
mkdir -p $r $W/lists
sources=$(program_sources $p)
flags=$(program_flags $p)
libs=$(program_libs $p)
configs=""
for n in 1 2 4 8 d; do
    lanes="--lanes $n"; [ $n = d ] && lanes=""
    for k in base head; do
        echo "$W/compiler-$k $lanes $flags $sources $libs -o program" > $W/lists/$p.$k.$n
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
    mkdir -p $T/run/$p/census-head $T/run/$p/census-base $T/cache/base $T/cache/head
    ( cd $T/run/$p/census-head && XDG_CACHE_HOME=$T/cache/head BUSTER_TEST_TAPE_BAILS=$r/tape.bails.new $W/compiler-head $flags $sources $libs -o program > $r/census.head.stderr 2>&1; echo "head status $?, output $(ls program 2>/dev/null | wc -l)" > $r/census.log
      mv -f $r/tape.bails.new $r/tape.bails 2>/dev/null || : > $r/tape.bails
      echo "units $(echo $sources | wc -w), left $(grep -vc 'a link of the path' $r/tape.bails), links again $(grep -c 'a link of the path' $r/tape.bails)" >> $r/census.log )
    ( cd $T/run/$p/census-base && XDG_CACHE_HOME=$T/cache/base $W/compiler-base $flags $sources $libs -o program > $r/census.base.stderr 2>&1; echo "base status $?, output $(ls program 2>/dev/null | wc -l)" >> $r/census.log )
    count=$(echo $configs | wc -w)
    for i in $(seq 0 $rounds); do
        k=0
        while [ $k -lt $count ]; do
            c=$(echo $configs | cut -d' ' -f$(( (k + i) % count + 1 )))
            n=${c##*.}
            case $n in 1|base|head) cpus=2 ;; *) cpus=0-7 ;; esac
            case $c in *base*) build=base ;; *) build=head ;; esac
            o=$T/run/$p/$c.$i
            mkdir -p $o
            XDG_CACHE_HOME=$T/cache/$build taskset -c $cpus perf stat -x, -o $r/$c.perf.$i -e task-clock,cycles:u,instructions:u,cycles:k -- $W/runlist -C $o -s $r/$c.status.$i $W/lists/$p.$c > $r/$c.wall.$i 2> $r/$c.stderr.$i
            rm -rf $o
            k=$((k + 1))
        done
    done
    snapshot after
}
export -f inner snapshot
export W T r p rounds sources flags libs configs
$LOCK timeout -k 15 560 bash -c inner > $r/hold.log 2>&1
rm -rf "${T:?}/run/$p"
touch $r/done
