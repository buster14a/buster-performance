#!/bin/bash
# bp-missing.sh: after bp-final.sh and bp-builds.sh, the runs whose five-minute wait for the lock ran out behind other
# sessions' jobs, again, each under the lock by itself with a wait of up to 25 minutes.
cd ~/buster-fast-bench/3703-claude-step2
until [ -f results/DONE2 ]; do sleep 5; done
run() { title=$1; shift; env EXCLUSIVE_OWNER=claude-ptolemy-3a1u5w EXCLUSIVE_TITLE="Prototype the body machine's reading (step 2): $title" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3703 timeout -k 5 1500 ~/buster-fast-bench/exclusive.sh taskset -c 2 "$@"; }
if ! grep -q "sweep_records" results/profile-instructions.txt 2>/dev/null; then
    run "final profile, instructions" perf record -q -e instructions:u -c 50021 -o final-in.perf ./machine-final-prof time dumps/sqlite 201 > /dev/null 2> results/profile-lock-instructions.txt
    perf report -i final-in.perf --stdio --no-children --sort symbol --percent-limit 0.3 2>/dev/null | grep -v "^#" | sed '/^$/d' > results/profile-instructions.txt
fi
for b in v1 v2 v3 v4 v5; do
    if ! grep -q "a taken expression token" results/time-build-$b.txt 2>/dev/null; then
        run "build $b again" ./machine-$b time dumps/sqlite 31 > results/time-build-$b.txt 2>&1
    fi
done
if ! grep -q "the recording in every taken expression" results/check-sqlite3-9700x.txt 2>/dev/null; then
    run "final: the check on the 9700X" ./machine-final check dumps/sqlite > results/check-sqlite3-9700x.txt 2>&1
fi
{ date -u +%FT%TZ; uptime; } >> results/host.txt
echo done > results/DONE3
