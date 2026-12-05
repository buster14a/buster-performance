#!/bin/bash
# link-job.sh PROGRAM ROUNDS: one lock hold.
# Untimed first: the program's objects by the tape path (a plain -c a unit, its log of reasons kept) and by the full
# pipeline (--no-tape -c), and each object's .comment. Then a warm-up round 0 and ROUNDS timed rounds of these
# commands, their order rotating a round, each in an empty tmpfs directory made outside the time, through `runlist`
# (the wall time is the command's, from spawn to wait) with perf stat inside taskset:
#   today.N   compiler --lanes N FLAGS units.c... LIBS -o program     the full pipeline, then its own link
#   todayc.N  compiler --lanes N FLAGS -c units.c...                  the same units without the link
#   tapec     compiler FLAGS -c unit.c -o unit.o, a process a unit    the tape path
#   ltape.N   compiler --lanes N units.o... LIBS -o program           tape's objects through the foreign-object path
#   lfull.N   the same with the full pipeline's objects
# N is 1 (on CPU 2), 2, 4 and 8 (on CPUs 0-7, eight cores).
set -uo pipefail
. "$(dirname "$0")/common.sh"
. "$(dirname "$0")/programs.sh"
p=$1 rounds=$2
r=$W/results/link/$p
mkdir -p $r $W/lists
sources=$(program_sources $p | tr "\n" " ")
flags=$(program_flags $p)
libs=$(program_libs $p)
units=$(echo $sources | wc -w)
single=""; [ $units = 1 ] && single="--no-tape"
tape_objects=""; full_objects=""
: > $W/lists/$p.tapec
for s in $sources; do
    o=$(object_of $s).o
    tape_objects="$tape_objects $T/obj/$p/tape/$o"
    full_objects="$full_objects $T/obj/$p/full/$o"
    echo "$B $flags -c $s -o $o" >> $W/lists/$p.tapec
done
for n in 1 2 4 8; do
    echo "$B --lanes $n $flags $sources $libs -o program" > $W/lists/$p.today.$n
    echo "$B --lanes $n $single $flags -c $sources" > $W/lists/$p.todayc.$n
    echo "$B --lanes $n $tape_objects $libs -o program" > $W/lists/$p.ltape.$n
    echo "$B --lanes $n $full_objects $libs -o program" > $W/lists/$p.lfull.$n
done
inner()
{
    snapshot before
    rm -rf "${T:?}/obj/$p" "${T:?}/run/$p"
    mkdir -p $T/obj/$p/tape $T/obj/$p/full $T/run/$p
    : > $r/tape.bails; : > $r/objects.log
    for s in $sources; do
        o=$(object_of $s).o
        BUSTER_TEST_TAPE_BAILS=$r/tape.bails taskset -c 2 $B $flags -c $s -o $T/obj/$p/tape/$o >> $r/objects.log 2>&1 || echo "FAILED tape $s" >> $r/objects.log
        taskset -c 2 $B --no-tape $flags -c $s -o $T/obj/$p/full/$o >> $r/objects.log 2>&1 || echo "FAILED full $s" >> $r/objects.log
        for k in tape full; do
            echo "$k $o $(stat -c %s $T/obj/$p/$k/$o) bytes; .comment: $(readelf -p .comment $T/obj/$p/$k/$o 2>/dev/null | grep -o 'buster[a-z ]*' | head -1)" >> $r/objects.log
        done
    done
    configs="tapec"
    for n in 1 2 4 8; do configs="$configs today.$n todayc.$n ltape.$n lfull.$n"; done
    count=$(echo $configs | wc -w)
    for i in $(seq 0 $rounds); do
        k=0
        while [ $k -lt $count ]; do
            c=$(echo $configs | cut -d' ' -f$(( (k + i) % count + 1 )))
            n=${c##*.}; [ "$n" = "$c" ] && n=1
            o=$T/run/$p/$c.$i
            mkdir -p $o
            taskset -c $(cpus_of $n) perf stat -x, -o $r/$c.perf.$i -e task-clock,cycles:u,instructions:u,cycles:k -- $W/runlist -C $o -s $r/$c.status.$i $W/lists/$p.$c > $r/$c.wall.$i 2> $r/$c.stderr.$i
            k=$((k + 1))
        done
    done
    # Untimed: each command's own report of its stages, and the programs kept for the checks.
    for n in 1 8; do
        mkdir -p $T/run/$p/stages.$n && cd $T/run/$p/stages.$n
        taskset -c $(cpus_of $n) $B --time-stages --lanes $n $flags $sources $libs -o program > $r/today.$n.stages 2>&1
        taskset -c $(cpus_of $n) $B --time-stages --lanes $n $tape_objects $libs -o program > $r/ltape.$n.stages 2>&1
        taskset -c $(cpus_of $n) $B --time-stages --lanes $n $full_objects $libs -o program > $r/lfull.$n.stages 2>&1
    done
    mkdir -p $T/bin
    cp $T/run/$p/today.1.$rounds/program $T/bin/$p-today
    cp $T/run/$p/ltape.1.$rounds/program $T/bin/$p-ltape
    cp $T/run/$p/lfull.1.$rounds/program $T/bin/$p-lfull
    ls -l $T/bin/$p-* >> $r/objects.log
    snapshot after
}
export -f inner snapshot object_of cpus_of
export W T B r p rounds sources flags libs tape_objects full_objects
$LOCK timeout -k 15 540 bash -c inner > $r/hold.log 2>&1
rm -rf "${T:?}/run/$p"
touch $r/done
