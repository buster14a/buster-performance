#!/usr/bin/env bash
# Step 2 (#3761's time2.sh, by its round.sh): one untimed round of each program, then ROUNDS rounds, each round's Lua
# (ROUNDS_LUA of them) and speedtest1 runs one hold of the lock.
set -u
. $(dirname $0)/common.sh
ROUNDS_LUA=${ROUNDS_LUA:-5}
ROUNDS_ST=${ROUNDS_ST:-15}
O=$W/runs
mkdir -p $O && cd $W || exit 1
: > $O/runs.txt
: > $O/busy.txt
echo "$(date -u +%FT%TZ) start: rounds lua $ROUNDS_LUA st $ROUNDS_ST, orders $(wc -l < orders.txt)" > $O/log.txt
$L timeout -k 5 900 bash -c "./round.sh warm lua 0 && ./round.sh warm st 0" 2>> $O/lock.txt
echo "$(date -u +%FT%TZ) warm-ups done" >> $O/log.txt
rounds=$(( ROUNDS_LUA > ROUNDS_ST ? ROUNDS_LUA : ROUNDS_ST ))
for r in $(seq 1 $rounds); do
    cmd=""
    [ $r -le $ROUNDS_LUA ] && cmd="./round.sh time lua $r"
    [ $r -le $ROUNDS_ST ] && cmd="${cmd:+$cmd && }./round.sh time st $r"
    $L timeout -k 5 900 bash -c "$cmd" 2>> $O/lock.txt
    echo "$(date -u +%FT%TZ) round $r done" >> $O/log.txt
done
echo "$(date -u +%FT%TZ) done, $(grep -vc ' status=0 ' $O/runs.txt) failed runs of $(wc -l < $O/runs.txt)" >> $O/log.txt
