#!/usr/bin/env bash
# Step 4: one untimed round, then ROUNDS timed ones, a hold of the lock per round (about 16 runs, 10 s).
set -u
. $(dirname $0)/common.sh
ROUNDS=${ROUNDS:-12}
O=$W/runs
mkdir -p $O && cd $W || exit 1
: > $O/runs.txt
: > $O/busy.txt
$L timeout -k 5 300 ./round.sh warm 0 2>> $O/lock.txt
for r in $(seq 1 $ROUNDS); do
    $L timeout -k 5 300 ./round.sh time $r 2>> $O/lock.txt
    log "round $r exit $?"
done
