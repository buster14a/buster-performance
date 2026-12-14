#!/bin/bash
# bp-builds.sh: the earlier builds of the prototype again, each run under the lock, for the record's "what did not pay".
cd ~/buster-fast-bench/3703-claude-step2
mkdir -p results
while [ ! -f results/DONE ]; do sleep 5; done
for b in v1 v2 v3 v4 v5; do
    ./bp-run.sh "build $b again" ./machine-$b time dumps/sqlite 31 > results/time-build-$b.txt 2>&1
done
./bp-run.sh "final: the check on the 9700X" ./machine-final check dumps/sqlite > results/check-sqlite3-9700x.txt 2>&1
{ date -u +%FT%TZ; uptime; } >> results/host.txt
echo done > results/DONE2
