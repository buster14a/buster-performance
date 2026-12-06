#!/bin/bash
# run-cmp.sh NAME HEAD [THR]: main, HEAD (the change) and THR (threshold.patch's binary) in the same rounds, detached,
# each step its own lock hold: the bakes, the lists, the census (objects and reasons), each corpus by one thread on
# CPU 3 and piped on one core's two threads (3,11) and two cores (3,4), THR piped at two thresholds; then musl's
# whole build at 15 jobs (every CPU the host has online) and 8, by each binary one thread and piped.
# lazy2 (the change with the pipe's tables also made when its thread starts), where it was sent to T/bin before the
# run began, is measured beside HEAD in the same rounds: it was written while this run waited for the lock.
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
name=$1 head=$2 thr=${3:-}
more=""
if [ -e $T/bin/lazy2.link ] || [ -x $T/bin/lazy2 ]; then more=lazy2; fi
for b in $head $thr $more; do [ -x $T/bin/$b ] || ./bake.sh $b; done
./setup.sh main $head $thr $more
echo setup-done $(date -Is) more=$more
./census.sh $name main $head $more
echo census-done $(date -Is)
configs=(main:one:3 main:pipe:3,11 main:pipe:3,4 $head:one:3 $head:pipe:3,11 $head:pipe:3,4)
[ -n "$more" ] && configs+=($more:one:3 $more:pipe:3,11 $more:pipe:3,4)
[ -n "$thr" ] && configs+=($thr:pipe:3,11:32768 $thr:pipe:3,11:262144)
for corpus in empty lua sqlite; do ./compile-job.sh $name $corpus 11 "${configs[@]}"; done
./compile-job.sh $name musl 5 "${configs[@]}"
echo compiles-done $(date -Is)
parallel=(main:one main:pipe $head:one $head:pipe)
[ -n "$more" ] && parallel+=($more:pipe)
for jobs in 15 8; do ./parallel-job.sh $name musl $jobs 10 "${parallel[@]}"; done
./summarize.sh $name > $W/results/$name/summary.tsv
echo all-done $(date -Is)
