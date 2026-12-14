#!/usr/bin/env bash
# Step 2: one untimed round, then ROUNDS timed rounds; each round's orders run in CHUNKS holds of the lock, so that no
# hold lasts much more than two minutes.
set -u
. $(dirname $0)/common.sh
ROUNDS=${ROUNDS:-5}
CHUNKS=${CHUNKS:-1}
ORDERS=$(wc -l < $W/orders.txt)
O=$W/runs
mkdir -p $O && cd $W || exit 1
: > $O/runs.txt
: > $O/busy.txt
echo "$(date -u +%FT%TZ) start: rounds $ROUNDS, orders $(wc -l < orders.txt), revisions $REVS" > $O/log.txt
for c in $(seq 0 $((CHUNKS - 1))); do $L timeout -k 5 900 ./round.sh warm 0 $((c * ORDERS / CHUNKS)) $(((c + 1) * ORDERS / CHUNKS - 1)) 2>> $O/lock.txt; done
echo "$(date -u +%FT%TZ) warm-up done" >> $O/log.txt
for r in $(seq 1 $ROUNDS); do
    for c in $(seq 0 $((CHUNKS - 1))); do $L timeout -k 5 900 ./round.sh time $r $((c * ORDERS / CHUNKS)) $(((c + 1) * ORDERS / CHUNKS - 1)) 2>> $O/lock.txt; done
    echo "$(date -u +%FT%TZ) round $r done" >> $O/log.txt
done
echo "$(date -u +%FT%TZ) done, $(grep -vc ' status=0 ' $O/runs.txt) failed runs of $(wc -l < $O/runs.txt)" >> $O/log.txt
