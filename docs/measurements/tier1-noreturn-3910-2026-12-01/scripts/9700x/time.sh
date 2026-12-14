#!/usr/bin/env bash
# Step 2: per program, one untimed round, then ROUNDS (Lua) or ST_ROUNDS (speedtest1) timed rounds; each round's
# layouts run in CHUNKS holds of the lock, so that no hold lasts much more than two minutes.
set -u
. $(dirname $0)/common.sh
ROUNDS=${ROUNDS:-5}
ST_ROUNDS=${ST_ROUNDS:-15}
CHUNKS=${CHUNKS:-1}
O=$W/runs
mkdir -p $O && cd $W || exit 1
: > $O/runs.txt
: > $O/busy.txt
echo "$(date -u +%FT%TZ) start: lua rounds $ROUNDS over $(wc -l < orders.txt) orders, st rounds $ST_ROUNDS over $(wc -l < paddings.txt) paddings, revisions $REVS" > $O/log.txt
for program in ${PROGRAMS:-lua st}; do
    n=$(wc -l < orders.txt); rounds=$ROUNDS
    [ $program = st ] && { n=$(wc -l < paddings.txt); rounds=$ST_ROUNDS; }
    for r in $(seq 0 $rounds); do
        mode=time; [ $r = 0 ] && mode=warm
        for c in $(seq 0 $((CHUNKS - 1))); do $L timeout -k 5 900 ./round.sh $mode $program $r $((c * n / CHUNKS)) $(((c + 1) * n / CHUNKS - 1)) 2>> $O/lock.txt; done
        echo "$(date -u +%FT%TZ) $program round $r ($mode) done" >> $O/log.txt
    done
done
echo "$(date -u +%FT%TZ) done, $(grep -vc ' status=0 ' $O/runs.txt) failed runs of $(wc -l < $O/runs.txt)" >> $O/log.txt
