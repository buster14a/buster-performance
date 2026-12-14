#!/bin/bash
# run-k.sh NAME K: the K-window start (alone-env.patch's binary, T/bin/K) against main, detached, each step its own
# lock hold: the lists, the census of its objects and reasons (at its default, one window), then each corpus by one
# thread and piped on the same CPUs: CPU 3 alone (one thread), one core's two threads (3,11), two cores (3,4) and
# every online CPU (0-9,11-15: the kernel's choice, as an unpinned compile runs); main piped as it is (the thread from
# the first window) and K piped with the generator filling 1, 2, 4 and 8 windows itself (1 and 2 on every CPU).
# The plain size threshold's binary (thr) is read beside them, on CPUs 3,4 and every CPU (cmp read it on 3,11).
# (cmp's empty units showed why one thread is read on each set too: a compile allowed CPUs 3 and 11 took 107 ms for
# 500 empty units where one held to CPU 3 took 90, with no pipe opened.)
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
name=$1 k=$2
[ -x $T/bin/$k ] || ./bake.sh $k
./setup.sh main $k thr
echo setup-done $(date -Is)
./census.sh $name main $k
echo census-done $(date -Is)
all=0-9,11-15
configs=(main:one:3 $k:one:3 main:one:3,11 main:one:3,4 main:one:$all main:pipe:3,11 main:pipe:3,4 main:pipe:$all)
for a in 1 2 4 8; do configs+=($k:pipe:3,11:BUSTER_TAPE_PIPE_ALONE=$a $k:pipe:3,4:BUSTER_TAPE_PIPE_ALONE=$a); done
configs+=($k:pipe:$all:BUSTER_TAPE_PIPE_ALONE=1 $k:pipe:$all:BUSTER_TAPE_PIPE_ALONE=2)
# The plain size threshold (threshold.patch's binary, T/bin/thr): the thread from the start where the main file has
# 32 KB or 256 KB, no pipe below, on the two-CPU sets and every CPU.
for m in 32768 262144; do configs+=(thr:pipe:3,4:BUSTER_TAPE_PIPE_MIN_BYTES=$m thr:pipe:$all:BUSTER_TAPE_PIPE_MIN_BYTES=$m); done
for corpus in empty lua; do ./compile-job2.sh $name $corpus 11 "${configs[@]}"; done
./compile-job2.sh $name sqlite 7 "${configs[@]}"
./compile-job2.sh $name musl 5 "${configs[@]}"
./summarize.sh $name > $W/results/$name/summary.tsv
echo all-done $(date -Is)
